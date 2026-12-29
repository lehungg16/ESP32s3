// Kết nối MCP của Xiaozhi: ESP32 là MCP server, nối ra qua WebSocket
#include "xiaozhi.h"
#include "audio.h"
#include <WiFi.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>

String fold(const String& s);  // trong main.cpp: bỏ dấu tiếng Việt

static WebSocketsClient ws;
static Preferences store;
static String endpoint;
static bool started = false, online = false;

static const char TOOLS[] = R"J([
{"name":"self.music.play_song","description":"Phát bài hát lưu trong ESP32 theo tên","inputSchema":{"type":"object","properties":{"name":{"type":"string","description":"Tên bài hát"}},"required":["name"]}},
{"name":"self.music.set_volume","description":"Chỉnh âm lượng 0-100","inputSchema":{"type":"object","properties":{"volume":{"type":"integer","minimum":0,"maximum":100}},"required":["volume"]}},
{"name":"self.music.pause_song","description":"Tạm dừng nhạc","inputSchema":{"type":"object","properties":{}}},
{"name":"self.music.resume_song","description":"Tiếp tục phát nhạc","inputSchema":{"type":"object","properties":{}}},
{"name":"self.music.stop_song","description":"Dừng nhạc","inputSchema":{"type":"object","properties":{}}}
])J";

static String play(const String& want, bool& ok) {
  String q = fold(want);
  File dir = LittleFS.open("/");
  for (File f = dir.openNextFile(); q.length() && f; f = dir.openNextFile()) {
    String name = f.name(), low = name;
    low.toLowerCase();
    if (f.isDirectory() || !low.endsWith(".mp3") || name.length() > 62) continue;
    if (fold(name.substring(0, name.length() - 4)).indexOf(q) < 0) continue;
    audioPlay("/" + name);
    ok = true;
    return "Đang phát " + name;
  }
  return "Không tìm thấy bài " + want;
}

static String runTool(const String& tool, JsonVariant args, bool& ok) {
  ok = false;
  if (tool == "self.music.play_song") return play(args["name"] | "", ok);
  if (tool == "self.music.set_volume") {
    if (args["volume"].isNull()) return "Thiếu âm lượng";
    audioVolume(args["volume"].as<int>());
    ok = true;
    return "Âm lượng " + String(audioGetVolume());
  }
  if (tool == "self.music.pause_song") {
    if (!audioNow().length()) return "Chưa phát bài nào";
    audioPause(true);
    ok = true;
    return "Đã tạm dừng";
  }
  if (tool == "self.music.resume_song") {
    if (!audioPaused()) return "Không có bài đang tạm dừng";
    audioPause(false);
    ok = true;
    return "Đã tiếp tục";
  }
  if (tool == "self.music.stop_song") {
    audioStop();
    ok = true;
    return "Đã dừng";
  }
  return "Không có công cụ này";
}

static void handle(uint8_t* data, size_t len) {
  JsonDocument req, res;
  if (deserializeJson(req, data, len)) return;
  if (req["id"].isNull()) return;  // thông báo, không cần trả lời
  String method = req["method"] | "";
  res["jsonrpc"] = "2.0";
  res["id"] = req["id"];

  if (method == "initialize") {
    JsonObject r = res["result"].to<JsonObject>();
    r["protocolVersion"] = req["params"]["protocolVersion"] | "2024-11-05";
    r["capabilities"]["tools"].to<JsonObject>();
    r["serverInfo"]["name"] = "esp32s3-music";
    r["serverInfo"]["version"] = "1.0";
  } else if (method == "ping") {
    res["result"].to<JsonObject>();
  } else if (method == "tools/list") {
    res["result"]["tools"] = serialized(TOOLS);
  } else if (method == "tools/call") {
    bool ok;
    String text = runTool(req["params"]["name"] | "", req["params"]["arguments"], ok);
    res["result"]["content"][0]["type"] = "text";
    res["result"]["content"][0]["text"] = text;
    res["result"]["isError"] = !ok;
  } else {
    res["error"]["code"] = -32601;
    res["error"]["message"] = "Method not found";
  }
  String out;
  serializeJson(res, out);
  ws.sendTXT(out);
}

static void onEvent(WStype_t type, uint8_t* data, size_t len) {
  if (type == WStype_CONNECTED) online = true;
  else if (type == WStype_DISCONNECTED) online = false;
  else if (type == WStype_TEXT) handle(data, len);
}

void xiaozhiBegin() {
  store.begin("xz", false);
  endpoint = store.getString("url", "");
  ws.onEvent(onEvent);
  ws.setReconnectInterval(15000);
  ws.enableHeartbeat(30000, 10000, 2);
}

void xiaozhiLoop() {
  if (!endpoint.length() || WiFi.status() != WL_CONNECTED) return;
  if (!started) {
    String rest = endpoint.substring(6);  // bỏ "wss://"
    int slash = rest.indexOf('/');
    ws.beginSSL(rest.substring(0, slash).c_str(), 443, rest.substring(slash).c_str(), "", "");
    started = true;
  }
  ws.loop();
}

bool xiaozhiSet(const String& url) {
  if (url.length() && (!url.startsWith("wss://") || url.indexOf('/', 6) < 0)) return false;
  if (started) ws.disconnect();
  started = online = false;
  endpoint = url;
  store.putString("url", url);
  return true;
}

const char* xiaozhiStatus() {
  if (!endpoint.length()) return "Chưa cài";
  return online ? "Đã kết nối" : "Đang chờ kết nối";
}
