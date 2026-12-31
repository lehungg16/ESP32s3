// ESP đóng vai thiết bị Xiaozhi: gõ chữ (không mic), loa đọc câu trả lời
#include "ai.h"
#include "audio.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>

static const char* OTA_URL = "https://api.tenclass.net/xiaozhi/ota/";

static WebSocketsClient ws;
static String clientId, pending, status = "Chưa kết nối", session;
static String lines[12];
static int total = 0;
static bool active = false, ready = false;
static uint32_t tStart = 0;
static int mode = 0;
static uint32_t tMode = 0;

static void setMode(int m) { mode = m; tMode = millis(); }

static void addLine(const String& s) { lines[total++ % 12] = s; }

static void sendPending() {
  if (!ready || !pending.length()) return;
  JsonDocument d;
  d["session_id"] = session;
  d["type"] = "listen";
  d["state"] = "detect";
  d["text"] = pending;
  String out;
  serializeJson(d, out);
  ws.sendTXT(out);
  Serial.println("[AI gui] " + out);
  pending = "";
}

// Công cụ nhạc mà AI được gọi (MCP)
static const char TOOLS[] = R"J([
{"name":"self.music.play_song","description":"Phát bài hát online. Dùng khi người dùng muốn nghe nhạc, mở bài hát","inputSchema":{"type":"object","properties":{"song_name":{"type":"string"},"artist_name":{"type":"string"}},"required":["song_name"]}},
{"name":"self.music.stop_song","description":"Dừng nhạc","inputSchema":{"type":"object","properties":{}}},
{"name":"self.music.pause_song","description":"Tạm dừng nhạc","inputSchema":{"type":"object","properties":{}}},
{"name":"self.music.resume_song","description":"Tiếp tục phát nhạc","inputSchema":{"type":"object","properties":{}}},
{"name":"self.music.set_volume","description":"Chỉnh âm lượng 0-100","inputSchema":{"type":"object","properties":{"volume":{"type":"integer","minimum":0,"maximum":100}},"required":["volume"]}}
])J";

static void handleMcp(JsonVariant req) {
  if (req["id"].isNull()) return;      // thông báo, không cần trả lời
  JsonDocument res;
  res["session_id"] = session;
  res["type"] = "mcp";
  JsonObject p = res["payload"].to<JsonObject>();
  p["jsonrpc"] = "2.0";
  p["id"] = req["id"];
  String method = req["method"] | "";
  if (method == "initialize") {
    p["result"]["protocolVersion"] = "2024-11-05";
    p["result"]["capabilities"]["tools"].to<JsonObject>();
    p["result"]["serverInfo"]["name"] = "esp32s3-web";
    p["result"]["serverInfo"]["version"] = "1.0";
  } else if (method == "tools/list") {
    p["result"]["tools"] = serialized(TOOLS);
  } else if (method == "tools/call") {
    String tool = req["params"]["name"] | "";
    JsonVariant a = req["params"]["arguments"];
    String text = "OK";
    bool ok = true;
    if (tool == "self.music.play_song") {
      String song = a["song_name"] | "";
      if (song.length()) {
        audioPlayOnline(song, a["artist_name"] | "");
        addLine("Nhạc: " + song);
        text = "Đang tìm và phát " + song;
      } else { ok = false; text = "Thiếu tên bài"; }
    }
    else if (tool == "self.music.stop_song") audioStop();
    else if (tool == "self.music.pause_song") audioPause(true);
    else if (tool == "self.music.resume_song") audioPause(false);
    else if (tool == "self.music.set_volume" && !a["volume"].isNull()) audioVolume(a["volume"].as<int>());
    else { ok = false; text = "Không thực hiện được"; }
    p["result"]["content"][0]["type"] = "text";
    p["result"]["content"][0]["text"] = text;
    p["result"]["isError"] = !ok;
  } else {
    p["error"]["code"] = -32601;
    p["error"]["message"] = "Method not found";
  }
  String out;
  serializeJson(res, out);
  ws.sendTXT(out);
}

static void onEvent(WStype_t type, uint8_t* data, size_t len) {
  if (type == WStype_CONNECTED) {
    String hello = "{\"type\":\"hello\",\"version\":1,\"features\":{\"mcp\":true},\"transport\":\"websocket\",\"audio_params\":"
                   "{\"format\":\"opus\",\"sample_rate\":16000,\"channels\":1,\"frame_duration\":60}}";
    ws.sendTXT(hello);
  } else if (type == WStype_DISCONNECTED) {
    Serial.println("[AI] mat ket noi");
    active = ready = false;
    setMode(0);
    status = "Đã ngắt (gửi tin để nối lại)";
  } else if (type == WStype_BIN) {
    audioVoice(data, len);
    setMode(2);
  } else if (type == WStype_TEXT) {
    JsonDocument d;
    if (deserializeJson(d, data, len)) return;
    Serial.printf("[AI nhan] %.*s\n", (int)len, (const char*)data);
    String t = d["type"] | "";
    if (t == "hello") {
      session = d["session_id"] | "";
      ready = true;
      status = "Đã kết nối";
      sendPending();
    } else if (t == "mcp") {
      handleMcp(d["payload"]);
    } else if (t == "alert") {
      setMode(0);
      addLine("Server: " + String(d["message"] | ""));
    } else if (t == "tts") {
      String state = d["state"] | "";
      setMode(state == "stop" ? 0 : 2);
      if (state == "sentence_start") addLine("AI: " + String(d["text"] | ""));
    }
  }
}

// Hỏi server địa chỉ WebSocket; thiết bị mới sẽ nhận mã kích hoạt
static void connectAi() {
  WiFiClientSecure tls;
  tls.setInsecure();
  HTTPClient http;
  if (!http.begin(tls, OTA_URL)) { status = "Không mở được OTA"; return; }
  String mac = WiFi.macAddress();
  mac.toLowerCase();
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Device-Id", mac);
  http.addHeader("Client-Id", clientId);
  http.addHeader("Activation-Version", "1");
  http.addHeader("User-Agent", "esp32s3-web/1.0.0");
  http.addHeader("Accept-Language", "vi-VN");
  String body = "{\"version\":2,\"mac_address\":\"" + mac + "\",\"uuid\":\"" + clientId +
                "\",\"application\":{\"name\":\"xiaozhi\",\"version\":\"1.0.0\"},"
                "\"board\":{\"type\":\"esp32s3-web\",\"name\":\"esp32s3-web\",\"mac\":\"" + mac + "\"}}";
  int code = http.POST(body);
  String res = code == 200 ? http.getString() : "";
  http.end();
  JsonDocument d;
  if (code != 200 || deserializeJson(d, res)) { status = "Lỗi OTA: " + String(code); return; }
  const char* act = d["activation"]["code"];
  if (act) {
    status = "Vào xiaozhi.me, thêm thiết bị với mã " + String(act) + " rồi gửi lại";
    pending = "";
    return;
  }
  String url = d["websocket"]["url"] | "";
  String token = d["websocket"]["token"] | "";
  if (!url.startsWith("wss://")) { status = "Server không trả địa chỉ WebSocket"; return; }
  url.remove(0, 6);
  int slash = url.indexOf('/');
  String host = slash < 0 ? url : url.substring(0, slash);
  String path = slash < 0 ? "/" : url.substring(slash);
  int port = 443, colon = host.indexOf(':');
  if (colon > 0) { port = host.substring(colon + 1).toInt(); host = host.substring(0, colon); }
  if (token.length() && token.indexOf(' ') < 0) token = "Bearer " + token;
  String headers = "Authorization: " + token + "\r\nProtocol-Version: 1\r\nDevice-Id: " + mac +
                   "\r\nClient-Id: " + clientId;
  ws.setExtraHeaders(headers.c_str());
  ws.onEvent(onEvent);
  ws.beginSSL(host.c_str(), port, path.c_str());
  active = true;
  tStart = millis();
  status = "Đang kết nối";
}

void aiBegin() {
  Preferences p;
  p.begin("ai", false);
  clientId = p.getString("id", "");
  if (!clientId.length()) {
    uint8_t b[16];
    esp_fill_random(b, 16);
    b[6] = (b[6] & 0x0F) | 0x40;
    b[8] = (b[8] & 0x3F) | 0x80;
    char s[37];
    snprintf(s, sizeof(s), "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
             b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
    clientId = s;
    p.putString("id", clientId);
  }
  p.end();
}

bool aiSend(const String& text) {
  if (!text.length() || text.length() > 200 || WiFi.status() != WL_CONNECTED) return false;
  pending = text;
  setMode(1);
  addLine("Bạn: " + text);
  return true;
}

void aiLoop() {
  if (!active) {
    if (pending.length()) {
      connectAi();
      if (!active) pending = "";
    }
    return;
  }
  ws.loop();
  sendPending();
  if (active && !ready && millis() - tStart > 15000) {
    ws.disconnect();
    active = false;
    pending = "";
    status = "Kết nối quá lâu, hãy thử lại";
  }
}

int aiMode() {
  // Không thấy server phản hồi trong 20 giây thì thôi báo đèn
  if (mode && millis() - tMode > 20000) mode = 0;
  return mode;
}

String aiStateJson() {
  JsonDocument d;
  String err = audioError();
  d["st"] = err.length() ? status + " | " + err : status;
  JsonArray a = d["log"].to<JsonArray>();
  for (int i = total > 12 ? total - 12 : 0; i < total; i++) a.add(lines[i % 12]);
  String out;
  serializeJson(d, out);
  return out;
}
