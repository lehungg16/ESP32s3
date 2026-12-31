#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <Update.h>
#include "web_pages.h"
#include <FS.h>
#include <LittleFS.h>
#include "usbmode.h"
#include "telegram.h"
#include "audio.h"
#include "xiaozhi.h"
#include "ai.h"
#include "sdcard.h"
#include "rgb_config.h"

const char* AP_SSID = "ESP32S3-Setup";
const char* AP_PASS = "12345678";

WebServer server(80);
DNSServer dns;
Preferences prefs;

String ssid, pass, ip, gw, mask, dnsIp, adminPass;
bool dhcp = true;
bool apOn = false, connecting = false, wasUp = false, failed = false;
bool otaStarted = false, otaOk = false;
bool otaRunning = false;         // đang nạp firmware (cho LED)
static volatile uint32_t errorAt = 0;
void ledError() { errorAt = millis() | 1; }
uint32_t tSta = 0, tUp = 0, connectAt = 0, restartAt = 0, tButton = 0;
bool forceAP = false;            // AP được bật bằng nút BOOT
uint32_t tForce = 0, tOnline = 0;
uint8_t ledPin = 48, ledR = 0, ledG = 0, ledB = 0;
bool ledAuto = true;
bool ledGaming = false;

const char* TMP_FILE = "/_upload.tmp";
File upFile;
String upName;
bool upOk = false;

void startAP() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASS);
  dns.start(53, "*", WiFi.softAPIP());
  apOn = true;
}

void stopAP() {
  dns.stop();
  WiFi.softAPdisconnect(true);
  apOn = false;
}

void startSTA() {
  WiFi.disconnect();
  delay(300);
  IPAddress zero((uint32_t)0);
  if (dhcp) {
    WiFi.config(zero, zero, zero);
  } else {
    IPAddress a, g, m, d;
    a.fromString(ip); g.fromString(gw); m.fromString(mask); d.fromString(dnsIp);
    WiFi.config(a, g, m, d);
  }
  WiFi.begin(ssid.c_str(), pass.c_str());
  connecting = true;
  failed = false;
  wasUp = false;
  tSta = millis();
}

String esc(const String& s) {
  String o;
  for (char c : s) {
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c >= 32) o += c;
  }
  return o;
}

// Người vào qua WiFi của ESP đã có mật khẩu AP; vào qua mạng nhà phải đăng nhập
bool allowed() {
  if (apOn && server.client().localIP() == WiFi.softAPIP()) return true;
  return server.authenticate("admin", adminPass.c_str());
}

void route(const char* uri, HTTPMethod method, void (*fn)()) {
  server.on(uri, method, [fn]() {
    if (!allowed()) return server.requestAuthentication();
    fn();
  });
}

void json(const String& s) { server.send(200, "application/json", s); }
void reply(int code, const char* msg) { server.send(code, "text/plain; charset=utf-8", msg); }

void apiScan() {
  int n = WiFi.scanComplete();
  if (n < 0) {
    if (n == WIFI_SCAN_FAILED) WiFi.scanNetworks(true);
    return json("{\"scanning\":true}");
  }
  String s = "{\"list\":[";
  for (int i = 0; i < n; i++) {
    if (i) s += ',';
    s += "{\"s\":\"" + esc(WiFi.SSID(i)) + "\",\"r\":" + WiFi.RSSI(i) + "}";
  }
  WiFi.scanDelete();
  json(s + "]}");
}

void apiSave() {
  String s = server.arg("ssid");
  bool useDhcp = server.arg("mode") != "static";
  if (!s.length()) return reply(400, "Chưa chọn mạng WiFi");
  if (!useDhcp) {
    IPAddress t;
    for (const char* k : {"ip", "gw", "mask", "dns"})
      if (!t.fromString(server.arg(k))) return reply(400, "Địa chỉ IP tĩnh không hợp lệ");
  }
  ssid = s; pass = server.arg("pass"); dhcp = useDhcp;
  ip = server.arg("ip"); gw = server.arg("gw"); mask = server.arg("mask"); dnsIp = server.arg("dns");
  prefs.putString("ssid", ssid); prefs.putString("pass", pass); prefs.putBool("dhcp", dhcp);
  prefs.putString("ip", ip); prefs.putString("gw", gw); prefs.putString("mask", mask);
  prefs.putString("dns", dnsIp);
  forceAP = false;
  connecting = true;
  failed = false;
  connectAt = millis() + 500;
  reply(200, "Đã lưu, đang kết nối");
}

void apiInfo() {
  bool up = WiFi.status() == WL_CONNECTED;
  String state = connecting ? "Đang kết nối" : up ? "Đã kết nối" : failed ? "Kết nối thất bại" : "Chưa kết nối";
  String s = "{\"Trạng thái\":\"" + state + "\"";
  auto add = [&s](const char* k, const String& v) { s += ",\"" + String(k) + "\":\"" + esc(v) + "\""; };
  add("WiFi", up ? WiFi.SSID() : String("-"));
  add("IP", up ? WiFi.localIP().toString() : String("-"));
  add("Sóng (dBm)", up ? String(WiFi.RSSI()) : String("-"));
  add("MAC", WiFi.macAddress());
  add("Chip", String(ESP.getChipModel()) + " @ " + ESP.getCpuFreqMHz() + " MHz");
  add("RAM trống (KB)", String(ESP.getFreeHeap() / 1024) + " / " + String(ESP.getHeapSize() / 1024));
  add("Flash theo cấu hình (MB)", String(ESP.getFlashChipSize() / 1048576));
  add("Chạy được (giây)", String(millis() / 1000));
  add("Thẻ SD đã dùng (MB)", sdReady() ? String((uint32_t)(SD.usedBytes() / 1048576)) + " / " + String((uint32_t)(SD.totalBytes() / 1048576)) : sdError());
  json(s + "}");
}

// ?fs=flash chọn bộ nhớ Flash, mặc định là thẻ SD
static bool isFlash() { return server.arg("fs") == "flash"; }
static fs::FS& store() { return isFlash() ? (fs::FS&)LittleFS : (fs::FS&)SD; }
static fs::FS* upFS = &SD;

void apiList() {
  String path = server.hasArg("path") ? server.arg("path") : "/";
  if (!isFlash() && !sdReady()) sdBegin();          // cắm thẻ muộn thì thử nhận lại
  if (!isFlash() && !sdReady()) return reply(503, sdError().c_str());
  File dir = store().open(path);
  if (!dir || !dir.isDirectory()) return reply(404, "Không tìm thấy thư mục");
  String s = "[";
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    if (s.length() > 1) s += ',';
    s += "{\"n\":\"" + esc(f.name()) + "\",\"d\":" + (f.isDirectory() ? "true" : "false") + ",\"s\":" + String(f.size()) + "}";
  }
  json(s + "]");
}

void apiDownload() {
  String path = server.arg("path");
  File f = store().open(path);
  if (!f || f.isDirectory()) return reply(404, "Không tìm thấy file");
  server.sendHeader("Content-Disposition", "attachment; filename=\"" + esc(f.name()) + "\"");
  server.streamFile(f, "application/octet-stream");
  f.close();
}

String safeName(const String& in) {
  // Giữ tên tiếng Việt (UTF-8), cắt còn tối đa 58 byte và không cắt giữa một chữ
  int from = in.length() > 58 ? in.length() - 58 : 0;
  while (from < (int)in.length() && ((uint8_t)in[from] & 0xC0) == 0x80) from++;
  String n = in.substring(from);
  for (size_t i = 0; i < n.length(); i++) {
    char c = n[i];
    if ((uint8_t)c < 0x80 && !isalnum((unsigned char)c) && c != ' ' && c != '.' && c != '-' && c != '_') n.setCharAt(i, '_');
  }
  return "/" + n;
}

void fileUpload() {
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    upOk = false;
    if (!allowed()) return;
    upFS = &store();
    upName = safeName(u.filename);
    upFile = upFS->open(TMP_FILE, "w");
    upOk = (bool)upFile;
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (upOk && upFile.write(u.buf, u.currentSize) != u.currentSize) upOk = false;
  } else if (u.status == UPLOAD_FILE_END && upFile) {
    upFile.close();
    File check = upFS->open(TMP_FILE);
    if (!check || check.size() != u.totalSize) upOk = false;
    check.close();
    if (upOk) {
      upFS->remove(upName);
      upOk = upFS->rename(TMP_FILE, upName);
    }
    if (!upOk) upFS->remove(TMP_FILE);
  } else if (u.status == UPLOAD_FILE_ABORTED && upFile) {
    upFile.close();
    upFS->remove(TMP_FILE);
    upOk = false;
  }
}

// Trả video theo từng đoạn (Range) để trình duyệt phát và tua được
void apiVideo() {
  String path = server.arg("path");
  File f = store().open(path);
  if (!f || f.isDirectory()) return reply(404, "Không tìm thấy file");
  size_t size = f.size(), start = 0, end = size ? size - 1 : 0;
  String range = server.header("Range");
  int dash = range.indexOf('-');
  bool partial = size && range.startsWith("bytes=") && dash > 0;
  if (partial) {
    String a = range.substring(6, dash), b = range.substring(dash + 1);
    if (a.length()) {
      start = strtoul(a.c_str(), nullptr, 10);
      size_t want = b.length() ? strtoul(b.c_str(), nullptr, 10) : start + 524287;
      end = min(want, size - 1);
    } else {
      size_t n = strtoul(b.c_str(), nullptr, 10);
      start = n < size ? size - n : 0;
    }
    if (start >= size || start > end) {
      server.sendHeader("Content-Range", "bytes */" + String(size));
      return server.send(416);
    }
    server.sendHeader("Content-Range", "bytes " + String(start) + "-" + String(end) + "/" + String(size));
  }
  size_t left = size ? end - start + 1 : 0;
  server.sendHeader("Accept-Ranges", "bytes");
  server.setContentLength(left);
  server.send(partial ? 206 : 200, path.endsWith(".webm") ? "video/webm" : path.endsWith(".mp3") ? "audio/mpeg" : "video/mp4", "");
  f.seek(start);
  static uint8_t buf[2048];
  WiFiClient client = server.client();
  while (left && client.connected()) {
    size_t n = f.read(buf, left < sizeof(buf) ? left : sizeof(buf));
    if (!n || client.write(buf, n) != n) break;
    left -= n;
    delay(1);
  }
  f.close();
}

void apiRemove() {
  if (!isFlash() && audioNow() == server.arg("path")) { audioStop(); delay(100); }
  String path = server.arg("path");
  if (store().remove(path)) reply(200, "Đã xóa");
  else reply(400, "Không xóa được");
}

void apiLed() {
  int p = server.arg("pin").toInt();
  if (p == 38 || p == 48) {
    if (p != ledPin) neopixelWrite(ledPin, 0, 0, 0);
    ledPin = p;
    prefs.putUChar("ledpin", ledPin);
  }
  ledAuto = server.arg("auto") == "1";
  ledGaming = server.arg("auto") == "2";
  long c = strtol(server.arg("color").c_str(), nullptr, 16);
  ledR = c >> 16; ledG = c >> 8; ledB = c;
  reply(200, "Đã đổi LED");
}


// ---- Tab USB ----
void apiUsbState() { json("{\"mode\":" + String(usbMode()) + "}"); }

// Web: đang bật chế độ này thì phải tắt trước mới bật được chế độ khác
void apiUsb() {
  int m = server.arg("m").toInt();
  if (m && usbMode() && m != usbMode()) return reply(409, "Hãy tắt chế độ đang bật trước");
  String err = usbSet(m);
  if (err.length()) return reply(400, err.c_str());
  reply(200, m == 3 ? "Đang khởi động lại để bật USB Security" : "Đã đổi chế độ USB");
}

void apiKey() {
  if (!usbKey(server.arg("k"))) return reply(400, "Hãy bật chế độ Bàn phím");
  reply(200, "Đã gửi phím");
}

// path rỗng = dừng
void apiPlay() {
  String path = server.arg("path");
  if (!path.length()) { audioStop(); return reply(200, "Đã dừng"); }
  if (path.length() > 63 || !SD.exists(path)) return reply(404, "Không tìm thấy file");
  audioPlay(path);
  reply(200, "Đang phát trên loa");
}

void apiVolume() {
  audioVolume(server.arg("v").toInt());
  reply(200, "Đã chỉnh âm lượng");
}

// Bỏ dấu tiếng Việt, khoảng trắng và ký hiệu để tìm "noi nay" ra "Nơi Này" (xiaozhi.cpp dùng)
String fold(const String& s) {
  static const char* G[] = {
    "aàáảãạăằắẳẵặâầấẩẫậÀÁẢÃẠĂẰẮẲẴẶÂẦẤẨẪẬ", "eèéẻẽẹêềếểễệÈÉẺẼẸÊỀẾỂỄỆ", "iìíỉĩịÌÍỈĨỊ",
    "oòóỏõọôồốổỗộơờớởỡợÒÓỎÕỌÔỒỐỔỖỘƠỜỚỞỠỢ", "uùúủũụưừứửữựÙÚỦŨỤƯỪỨỬỮỰ", "yỳýỷỹỵỲÝỶỸỴ", "dđĐ"};
  String r;
  for (size_t i = 0; i < s.length();) {
    uint8_t c = s[i];
    if (c < 0x80) { if (isalnum(c)) r += (char)tolower(c); i++; continue; }
    size_t n = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
    String ch = s.substring(i, i + n);
    for (const char* g : G)
      if (strstr(g, ch.c_str())) { r += g[0]; break; }
    i += n;
  }
  return r;
}

// Địa chỉ MCP có token nên không trả lại cho trình duyệt
void apiMcp() { reply(200, xiaozhiStatus()); }

void apiMcpSave() {
  String url = server.arg("url");
  url.trim();
  if (!xiaozhiSet(url)) return reply(400, "Địa chỉ phải có dạng wss://.../mcp/?token=...");
  reply(200, url.length() ? "Đã lưu, đang kết nối Xiaozhi" : "Đã tắt Xiaozhi");
}

// ---- Tab AI ----
void apiAiState() { json(aiStateJson()); }
void apiAiSend() {
  if (!aiSend(server.arg("t"))) return reply(400, "Cần có WiFi và tin nhắn tối đa 200 byte");
  reply(200, "Đã gửi");
}

void apiPassword() {
  String p = server.arg("p");
  if (p.length() < 6) return reply(400, "Mật khẩu cần ít nhất 6 ký tự");
  adminPass = p;
  prefs.putString("admin", p);
  reply(200, "Đã đổi mật khẩu");
}

// Bật lại WiFi cấu hình, giống giữ nút BOOT 10 giây
void openSetupWifi() { forceAP = true; tForce = millis(); startAP(); }

void apiReset() { reply(200, "Đang khởi động lại"); restartAt = millis() + 1000; }
// Xóa cấu hình đã lưu rồi khởi động lại
void apiFactory() { prefs.clear(); reply(200, "Đã đặt lại, đang khởi động lại"); restartAt = millis() + 1000; }
void apiWifi() { openSetupWifi(); reply(200, "Đã bật WiFi ESP32S3-Setup (192.168.4.1)"); }

// Lưu token và Chat ID Telegram rồi khởi động lại
void apiTg() {
  String t = server.arg("token"), c = server.arg("chat");
  t.trim(); c.trim();
  tgSave(t, c);
  reply(200, "Đã lưu, đang khởi động lại");
  restartAt = millis() + 1000;
}

// Xử lý lệnh từ Telegram (chạy trong loop)
String tgCommand(const String& t) {
  if (t == "/info") {
    return "IP: " + WiFi.localIP().toString() + "\nWiFi: " + WiFi.SSID() + " (" + String(WiFi.RSSI()) + " dBm)"
      + "\nRAM trống: " + String(ESP.getFreeHeap() / 1024) + " KB"
      + "\nThẻ SD: " + String((uint32_t)(SD.usedBytes() / 1048576)) + " / " + String((uint32_t)(SD.totalBytes() / 1048576)) + " MB"
      + "\nChạy được: " + String(millis() / 1000) + " giây";
  }
  if (t == "/on" || t == "/off" || t.startsWith("/led ")) {
    long c = t == "/on" ? 0x202020 : t == "/off" ? 0 : strtol(t.c_str() + 5, nullptr, 16);
    ledAuto = false; ledGaming = false;
    ledR = c >> 16; ledG = c >> 8; ledB = c;
    return "Đã đổi LED";
  }
  if (t == "/auto") { ledAuto = true; ledGaming = false; return "LED theo trạng thái"; }
  if (t == "/reset") { restartAt = millis() + 3000; return "Đang khởi động lại"; }
  if (t == "/wifi") { openSetupWifi(); return "Đã bật WiFi ESP32S3-Setup (192.168.4.1)"; }
  if (t == "/game") { ledAuto = false; ledGaming = true; return "Đã bật Gaming"; }
  if (t.startsWith("/usb")) {
    int m;
    if (sscanf(t.c_str(), "/usb %d", &m) != 1) return "Dùng: /usb 1 (ổ cứng), /usb 2 (bàn phím), /usb 3 (security), /usb 0 (tắt)";
    String err = usbSet(m);       // tự tắt chế độ đang bật rồi mới bật chế độ mới
    if (err.length()) return err;
    const char* names[] = {"Đã tắt USB", "Đã bật Ổ cứng. Nhớ Eject trên máy tính trước khi tắt", "Đã bật Bàn phím", "Đang khởi động lại để bật USB Security"};
    return names[m];
  }
  if (usbKey(t)) return "Đã gửi " + t;
  return "Lệnh:\n/info\n/usb 0, 1, 2, 3 (tắt, ổ cứng, bàn phím, security)\n/on, /off, /auto, /game\n/led 002000 (mã màu)\nGửi file hoặc video để lưu vào ESP";
}

void updateLed();   // viết bên dưới

void otaUpload() {
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    otaOk = false;
    otaStarted = allowed() && Update.begin(UPDATE_SIZE_UNKNOWN);
    otaRunning = otaStarted;
  } else if (u.status == UPLOAD_FILE_WRITE && otaStarted) {
    Update.write(u.buf, u.currentSize);
    updateLed();          // loop() đang bận nhận file nên cập nhật LED tại đây
  } else if (u.status == UPLOAD_FILE_END && otaStarted) {
    otaOk = Update.end(true);
    if (!otaOk) { otaRunning = false; ledError(); }
  } else if (u.status == UPLOAD_FILE_ABORTED && otaStarted) {
    Update.abort();
    otaRunning = false;
    ledError();
  }
}

// Màu khai báo trong rgb_config.h
void updateLed() {
  static uint32_t last = 0;
  if (millis() - last < 20) return;
  last = millis();
  bool blink = (millis() / 500) % 2;
  bool up = WiFi.status() == WL_CONNECTED;
  // Nhớ trạng thái mất WiFi để không đổi màu mỗi lần tự thử kết nối lại
  static bool lost = false;
  if (up || connectAt) lost = false;
  else if (failed || (ssid.length() && !connecting)) lost = true;
  bool error = lost || (RGB_SD_ERROR && !sdReady()) || (errorAt && millis() - errorAt < RGB_ERROR_MS);
  bool off = !ledAuto && !ledGaming && !ledR && !ledG && !ledB;   // đã bấm Tắt đèn
  int usb = usbMode();

  Rgb c = RGB_OFF;
  // Giữ BOOT quá 1 giây mới nháy, để bấm xác nhận Security không đổi màu
  if (tButton && millis() - tButton > 1000) { if (blink) c = RGB_BUTTON; }
  else if (error) c = RGB_ERROR;
  else if (otaRunning) { if ((millis() / 200) % 2) c = RGB_OTA; }
  else if (usb == 3) c = RGB_SECURITY;
  else if (!off && aiMode() == 1) { if ((millis() / 200) % 2) c = RGB_AI_WAIT; }
  else if (!off && aiMode() == 2) c = RGB_AI_REPLY;
  else if (!off && audioNow().length() && !audioPaused()) {        // nhạc: nháy đổi màu
    static const Rgb C[] = {{50,0,0},{40,25,0},{0,45,0},{0,30,40},{0,0,55},{40,0,35}};
    uint32_t t = millis() / 150;
    if (t % 2 == 0) c = C[(t / 2) % 6];
  }
  else if (ledGaming) {          // cầu vồng, khoảng 2 giây một vòng
    int h = (millis() / 3) % 768;
    uint8_t x = (h % 256) / 4, y = 63 - x;   // độ sáng tối đa 63
    if (h < 256)      c = {y, x, 0};
    else if (h < 512) c = {0, y, x};
    else              c = {x, 0, y};
  }
  else if (!ledAuto) c = {ledR, ledG, ledB};
  else if (usb == 1) c = RGB_USB_DISK;
  else if (usb == 2) c = RGB_USB_KEYS;
  else if (forceAP) c = RGB_WIFI_AP;
  else if (up) c = RGB_WIFI_OK;
  else if (connecting) { if (blink) c = RGB_WIFI_OK; }
  else if (apOn) c = RGB_WIFI_AP;
  neopixelWrite(ledPin, c.r, c.g, c.b);
}

// Giữ nút BOOT 10 giây khi mạch đang chạy để bật lại WiFi cấu hình
void checkButton() {
  static bool done = false;
  if (digitalRead(0) == HIGH) { tButton = 0; done = false; return; }
  if (done) return;
  if (!tButton) { tButton = millis(); return; }
  if (millis() - tButton >= 10000) {
    done = true; tButton = 0;
    forceAP = true; tForce = millis();
    startAP();
  }
}

void manageWifi() {
  if (connectAt) {
    if ((int32_t)(millis() - connectAt) >= 0) { connectAt = 0; startSTA(); }
    return;
  }
  // AP bật bằng nút sẽ tự tắt sau 5 phút không ai kết nối
  if (forceAP && WiFi.softAPgetStationNum() > 0) tForce = millis();
  if (forceAP && millis() - tForce > 300000) forceAP = false;
  if (WiFi.status() == WL_CONNECTED) {
    tOnline = millis();
    if (!wasUp) {
      wasUp = true; connecting = false; failed = false; tUp = millis();
      MDNS.end();
      MDNS.begin("esp32");
      Serial.println("IP: " + WiFi.localIP().toString());
    }
    // Chờ 15 giây cho web kịp hiện IP rồi tắt AP
    if (apOn && !forceAP && millis() - tUp > 15000) stopAP();
    return;
  }
  wasUp = false;
  // Mất mạng quá 60 giây mới mở lại AP
  if (!apOn && millis() - tOnline > 60000) startAP();
  if (connecting && millis() - tSta > 20000) {
    connecting = false; failed = true; tSta = millis();
    WiFi.disconnect();
  } else if (!connecting && ssid.length() && millis() - tSta > 30000 && WiFi.softAPgetStationNum() == 0) {
    startSTA();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  sdBegin();
  if (!LittleFS.begin(true)) Serial.println("Loi LittleFS");
  usbBegin();
  audioBegin();
  xiaozhiBegin();
  aiBegin();
  prefs.begin("cfg", false);
  ssid = prefs.getString("ssid", "");
  pass = prefs.getString("pass", "");
  dhcp = prefs.getBool("dhcp", true);
  ip = prefs.getString("ip", "");
  gw = prefs.getString("gw", "");
  mask = prefs.getString("mask", "255.255.255.0");
  dnsIp = prefs.getString("dns", "8.8.8.8");
  adminPass = prefs.getString("admin", "admin123");
  ledPin = prefs.getUChar("ledpin", 48);

  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  if (ssid.length()) {
    WiFi.mode(WIFI_STA);   // đã có cấu hình: không phát AP
    startSTA();
  } else {
    startAP();
  }

  route("/", HTTP_GET, []() { server.send_P(200, "text/html; charset=utf-8", INDEX_HTML); });
  route("/api/scan", HTTP_GET, apiScan);
  route("/api/save", HTTP_POST, apiSave);
  route("/api/info", HTTP_GET, apiInfo);
  route("/api/ls", HTTP_GET, apiList);
  route("/api/dl", HTTP_GET, apiDownload);
  route("/api/led", HTTP_POST, apiLed);
  route("/api/reset", HTTP_POST, apiReset);
  route("/api/factory", HTTP_POST, apiFactory);
  route("/api/wifi", HTTP_POST, apiWifi);
  route("/api/pass", HTTP_POST, apiPassword);
  route("/api/tg", HTTP_POST, apiTg);
  route("/api/usb", HTTP_GET, apiUsbState);
  route("/api/usb", HTTP_POST, apiUsb);
  route("/api/key", HTTP_POST, apiKey);
  route("/api/video", HTTP_GET, apiVideo);
  route("/api/rm", HTTP_POST, apiRemove);
  route("/api/play", HTTP_POST, apiPlay);
  route("/api/vol", HTTP_POST, apiVolume);
  route("/api/mcp", HTTP_GET, apiMcp);
  route("/api/mcp", HTTP_POST, apiMcpSave);
  route("/api/ai", HTTP_GET, apiAiState);
  route("/api/ai", HTTP_POST, apiAiSend);
  server.on("/api/up", HTTP_POST, []() {
    if (!allowed()) return server.requestAuthentication();
    if (upOk) reply(200, "Tải lên xong");
    else { ledError(); reply(500, "Tải lên thất bại (có thể hết chỗ)"); }
  }, fileUpload);
  const char* headers[] = {"Range"};
  server.collectHeaders(headers, 1);
  server.on("/update", HTTP_POST, []() {
    if (!allowed()) return server.requestAuthentication();
    if (!otaOk) return reply(500, "Nạp thất bại");
    reply(200, "Nạp xong, đang khởi động lại");
    restartAt = millis() + 1000;
  }, otaUpload);
  server.onNotFound([]() {
    if (apOn && server.client().localIP() == WiFi.softAPIP()) {
      server.sendHeader("Location", "http://192.168.4.1/");
      server.send(302);
    } else {
      reply(404, "Không tìm thấy");
    }
  });
  server.begin();
  tgBegin(tgCommand);
}

void loop() {
  xiaozhiLoop();
  aiLoop();
  if (apOn) dns.processNextRequest();
  server.handleClient();
  manageWifi();
  checkButton();
  updateLed();
  usbLoop();
  tgLoop();
  if (restartAt && (int32_t)(millis() - restartAt) >= 0) ESP.restart();
  delay(2);
}
