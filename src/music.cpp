#include "music.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <mbedtls/md.h>

String urlEncode(const String& s, const char* keep) {
  String o;
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = s[i];
    if (isalnum(c) || strchr("-_.~", c) || (c && strchr(keep, c))) o += (char)c;
    else {
      char h[4];
      snprintf(h, sizeof(h), "%%%02X", c);
      o += h;
    }
  }
  return o;
}

// Máy chủ nhạc yêu cầu các header xác thực này
static void addAuth(HTTPClient& http) {
  String mac = WiFi.macAddress();
  mac.toLowerCase();
  String chip = mac;
  chip.replace(":", "");
  String ts = String((uint32_t)(millis() / 1000));
  String data = mac + ":" + chip + ":" + ts + ":" + MUSIC_SECRET;
  uint8_t hash[32];
  mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),
             (const uint8_t*)data.c_str(), data.length(), hash);
  char key[33];
  for (int i = 0; i < 16; i++) snprintf(key + i * 2, 3, "%02X", hash[i]);
  http.addHeader("X-MAC-Address", mac);
  http.addHeader("X-Chip-ID", chip);
  http.addHeader("X-Timestamp", ts);
  http.addHeader("X-Dynamic-Key", key);
}

// Đọc MP3 qua HTTP/HTTPS, có kèm header xác thực
class HttpSource : public AudioFileSource {
 public:
  int request(const String& url) {
    tls.setInsecure();
    http.useHTTP10(true);          // tránh dữ liệu bị chia khúc (chunked)
    http.setTimeout(10000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    bool ok = url.startsWith("https://") ? http.begin(tls, url) : http.begin(plain, url);
    if (!ok) return -1;
    addAuth(http);
    static const char* keys[] = {"Content-Type"};
    http.collectHeaders(keys, 1);
    int code = http.GET();
    Serial.printf("[Nhac] HTTP %d, %s, %d byte: %s\n", code, http.header("Content-Type").c_str(), http.getSize(), url.c_str());
    opened = code == 200 || code == 206;
    if (opened) size = http.getSize();
    return code;
  }
  String text() { return http.getString(); }
  String type() { return http.header("Content-Type"); }
  uint32_t read(void* data, uint32_t len) override { return pull(data, len, true); }
  uint32_t readNonBlock(void* data, uint32_t len) override { return pull(data, len, false); }
  bool seek(int32_t, int) override { return false; }
  bool close() override { if (opened) http.end(); opened = false; return true; }
  bool isOpen() override { return opened; }
  uint32_t getSize() override { return size > 0 ? size : 0; }
  uint32_t getPos() override { return pos; }
  ~HttpSource() override { close(); }

 private:
  uint32_t pull(void* data, uint32_t len, bool wait) {
    if (!opened || (size > 0 && pos >= (uint32_t)size)) return 0;
    WiFiClient* s = http.getStreamPtr();
    if (!s) return 0;
    uint32_t t = millis();
    while (!s->available()) {
      if (!wait || !s->connected() || millis() - t > 8000) return 0;
      delay(5);
    }
    int n = s->read((uint8_t*)data, min((uint32_t)s->available(), len));
    if (n <= 0) return 0;
    pos += n;
    return n;
  }
  WiFiClient plain;
  WiFiClientSecure tls;
  HTTPClient http;
  bool opened = false;
  int size = -1;
  uint32_t pos = 0;
};

AudioFileSource* musicOpen(const char* query, String& title, String& error) {
  String url;
  {
    HttpSource info;
    int code = info.request(String(MUSIC_SERVER) + "/stream_pcm" + query);
    if (code != 200) { error = "Máy chủ nhạc lỗi " + String(code); return nullptr; }
    JsonDocument d;
    String body = info.text();
    Serial.println("[Nhac] " + body.substring(0, 300));
    if (deserializeJson(d, body)) { error = "Máy chủ nhạc trả dữ liệu sai"; return nullptr; }
    url = d["audio_url"] | "";
    title = String(d["title"] | "Nhạc online");
  }
  if (!url.length()) { error = "Không tìm thấy bài hát"; return nullptr; }
  if (!url.startsWith("http")) url = String(MUSIC_SERVER) + url;
  url = urlEncode(url, ":/?&=%+");
  HttpSource* src = new HttpSource();
  int code = src->request(url);
  if (code != 200 && code != 206) {
    delete src;
    error = "Không tải được nhạc, lỗi " + String(code);
    return nullptr;
  }
  String type = src->type();
  if (type.startsWith("text/") || type.startsWith("application/json")) {
    delete src;
    error = "Máy chủ không trả file nhạc (" + type + ")";
    return nullptr;
  }
  return src;
}
