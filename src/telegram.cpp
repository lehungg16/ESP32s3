#include "telegram.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include "sdcard.h"
#include "usbmode.h"
#include "rgb_config.h"
#include "cJSON.h"

String safeName(const String& in);   // có sẵn trong main.cpp

static const char* HOST = "https://api.telegram.org";
static const char* KEYBOARD =
  "{\"keyboard\":[[\"/info\",\"/usb 0\"],[\"/usb 1\",\"/usb 2\",\"/usb 3\"],[\"/on\",\"/off\"],[\"/auto\",\"/game\"],[\"/wifi\",\"/reset\"]],\"resize_keyboard\":true}";
// Hiện khi đang bật chế độ Bàn phím (/usb 2)
static const char* KEYPAD =
  "{\"keyboard\":[[\"Up\"],[\"Left\",\"Enter\",\"Down\",\"Right\"],[\"Audio -\",\"Mute\",\"Audio +\"],[\"Light -\",\"Chrome\",\"Light +\"],[\"GitHub\"],[\"PhimHay\"],[\"/usb 0\",\"/usb 1\",\"/usb 3\",\"/info\"]],\"resize_keyboard\":true}";

static String token, chatId;
static TgHandler handler;
static QueueHandle_t inQ, outQ;      // chuyển lệnh giữa task Telegram và loop()

void tgSave(const String& t, const String& c) {
  Preferences p;
  p.begin("tg", false);
  if (t.length()) p.putString("token", t);   // để trống = giữ token cũ
  p.putString("chat", c);
  p.end();
}

// Gọi Bot API. Trả về JSON (nhớ cJSON_Delete) hoặc nullptr
static cJSON* api(const char* method, cJSON* body) {
  WiFiClientSecure net;
  net.setInsecure();                 // không kiểm tra chứng chỉ máy chủ
  HTTPClient http;
  http.setTimeout(15000);
  char* data = cJSON_PrintUnformatted(body);
  cJSON_Delete(body);
  cJSON* res = nullptr;
  if (data && http.begin(net, String(HOST) + "/bot" + token + "/" + method)) {
    http.addHeader("Content-Type", "application/json");
    if (http.POST((uint8_t*)data, strlen(data)) == 200) res = cJSON_Parse(http.getString().c_str());
    http.end();
  }
  cJSON_free(data);
  return res;
}

static void tgSend(const String& to, const String& text) {
  cJSON* b = cJSON_CreateObject();
  cJSON_AddStringToObject(b, "chat_id", to.c_str());
  cJSON_AddStringToObject(b, "text", text.c_str());
  if (to == chatId) cJSON_AddRawToObject(b, "reply_markup", usbMode() == 2 ? KEYPAD : KEYBOARD);
  cJSON_Delete(api("sendMessage", b));
}

// Tải file người dùng gửi vào thẻ nhớ
static String saveFile(cJSON* doc) {
  const char* id = cJSON_GetStringValue(cJSON_GetObjectItem(doc, "file_id"));
  const char* name = cJSON_GetStringValue(cJSON_GetObjectItem(doc, "file_name"));
  cJSON* sz = cJSON_GetObjectItem(doc, "file_size");
  size_t size = sz ? (size_t)sz->valuedouble : 0;
  if (!id) return "Không đọc được file";
  if (size > 20UL * 1024 * 1024) return "File quá 20MB, bot không tải được";
  if (!sdReady()) return "Chưa nhận thẻ nhớ";
  if (size + 8192 > SD.totalBytes() - SD.usedBytes()) return "Thẻ nhớ không đủ chỗ";

  cJSON* b = cJSON_CreateObject();
  cJSON_AddStringToObject(b, "file_id", id);
  cJSON* r = api("getFile", b);
  const char* path = cJSON_GetStringValue(
    cJSON_GetObjectItem(cJSON_GetObjectItem(r, "result"), "file_path"));
  String url = path ? String(HOST) + "/file/bot" + token + "/" + path : String();
  cJSON_Delete(r);
  if (!url.length()) return "Không lấy được đường dẫn file";

  tgSend(chatId, "Đang tải file (" + String(size / 1024) + " KB)...");

  String dest = safeName(name ? String(name) : String("video.mp4"));
  WiFiClientSecure net;
  net.setInsecure();
  HTTPClient http;
  http.setTimeout(15000);
  bool ok = false;
  int code = 0, n = 0;
  if (http.begin(net, url)) {
    code = http.GET();
    if (code == 200) {
      File f = SD.open("/_tg.tmp", "w");
      if (f) {
        n = http.writeToStream(&f);
        f.close();
        ok = n > 0 && (!size || (size_t)n == size);
      }
    }
    http.end();
  }
  if (ok) {
    SD.remove(dest);
    ok = SD.rename("/_tg.tmp", dest);
  }
  if (!ok) { SD.remove("/_tg.tmp"); return "Lưu file thất bại (HTTP " + String(code) + ", đã ghi " + String(n) + " byte)"; }
  return "Đã lưu " + dest;
}

static void onMessage(cJSON* msg) {
  cJSON* cid = cJSON_GetObjectItem(cJSON_GetObjectItem(msg, "chat"), "id");
  if (!cid) return;
  char from[24];
  snprintf(from, sizeof(from), "%.0f", cid->valuedouble);
  if (chatId != from) {              // người lạ: chỉ báo Chat ID, không chạy lệnh
    tgSend(from, String("Chat ID của bạn: ") + from + "\nNhập số này vào web của ESP để cấp quyền.");
    return;
  }
  cJSON* doc = cJSON_GetObjectItem(msg, "document");
  if (!doc) doc = cJSON_GetObjectItem(msg, "video");
  if (doc) {
    String res = saveFile(doc);
    if (!res.startsWith("Đã lưu")) ledError();   // LED đỏ
    tgSend(chatId, res);
    return;
  }

  const char* text = cJSON_GetStringValue(cJSON_GetObjectItem(msg, "text"));
  if (!text) return;
  char in[64];
  strlcpy(in, text, sizeof(in));
  xQueueSend(inQ, in, 0);
  char* out = nullptr;
  if (xQueueReceive(outQ, &out, portMAX_DELAY) && out) {
    tgSend(chatId, out);
    free(out);
  }
}

static void task(void*) {
  double offset = 0;
  bool first = true, announced = false;
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      announced = false;
      vTaskDelay(pdMS_TO_TICKS(2000));
      continue;
    }
    cJSON* b = cJSON_CreateObject();
    cJSON_AddNumberToObject(b, "offset", first ? -1 : offset);   // lần đầu: bỏ tin cũ
    cJSON_AddNumberToObject(b, "timeout", first ? 0 : 10);
    cJSON* r = api("getUpdates", b);
    if (!r) { vTaskDelay(pdMS_TO_TICKS(5000)); continue; }
    if (!announced && chatId.length()) {
      tgSend(chatId, "ESP32 đã kết nối, IP: " + WiFi.localIP().toString() + " (mã khởi động " + String((int)esp_reset_reason()) + ")");
      announced = true;
    }
    cJSON* u;
    cJSON_ArrayForEach(u, cJSON_GetObjectItem(r, "result")) {
      cJSON* id = cJSON_GetObjectItem(u, "update_id");
      if (!id) continue;
      offset = id->valuedouble + 1;
      if (!first) onMessage(cJSON_GetObjectItem(u, "message"));
    }
    first = false;
    cJSON_Delete(r);
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

void tgBegin(TgHandler h) {
  Preferences p;
  p.begin("tg", false);
  token = p.getString("token", "");
  chatId = p.getString("chat", "");
  p.end();
  if (!token.length()) return;       // chưa có token thì không chạy bot
  handler = h;
  inQ = xQueueCreate(1, 64);
  outQ = xQueueCreate(1, sizeof(char*));
  xTaskCreatePinnedToCore(task, "telegram", 12288, nullptr, 1, nullptr, 0);
}

void tgLoop() {
  char in[64];
  if (!inQ || !xQueueReceive(inQ, in, 0)) return;
  char* out = strdup(handler(String(in)).c_str());
  xQueueSend(outQ, &out, 0);
}
