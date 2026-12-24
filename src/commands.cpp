#include "commands.h"
#include "audio.h"
#include "USB.h"
#include "USBHIDKeyboard.h"

static USBHIDKeyboard Keyboard;
static int pending = -1;
static const uint16_t TYPE_DELAY_MS = 0;   // tăng lên (ví dụ 10) nếu bị mất ký tự

// Thêm lệnh mới: thêm 1 dòng {id, tên nút, link}. Tên nút không dùng dấu " hoặc 
const Cmd CMDS[] = {
  {"youtube",  "Mở YouTube",  "https://wwww.youtube.com"},
  {"facebook", "Mở Facebook", "https://wwww.facebook.com"},
  {"github",   "Mở GitHub",   "https://github.com"},
};
const size_t CMD_COUNT = sizeof(CMDS) / sizeof(CMDS[0]);

void cmdBegin() {
  if (AUDIO_USES_USB) return;   // GPIO19/20 đã dành cho loa
  Keyboard.begin();
  USB.begin();
}

String cmdListJson() {
  String s = "[";
  for (size_t i = 0; i < CMD_COUNT; i++) {
    if (i) s += ',';
    s += "{\"i\":\"" + String(CMDS[i].id) + "\",\"l\":\"" + String(CMDS[i].label) + "\"}";
  }
  return s + "]";
}

bool cmdQueue(const String& id) {
  for (size_t i = 0; i < CMD_COUNT; i++) {
    if (id == CMDS[i].id) { pending = i; return true; }
  }
  return false;
}

static void typeText(const char* t) {
  for (; *t; t++) {
    Keyboard.write(*t);
    if (TYPE_DELAY_MS) delay(TYPE_DELAY_MS);
  }
}

// Win+R, gõ link, Enter
void cmdRun() {
  if (pending < 0) return;
  int i = pending;
  pending = -1;
  Keyboard.press(KEY_LEFT_GUI);
  Keyboard.press('r');
  delay(30);
  Keyboard.releaseAll();
  delay(150);
  typeText(CMDS[i].url);
  delay(100);
  Keyboard.write(KEY_RETURN);
}