#pragma once
#include <Arduino.h>

struct Cmd { const char* id; const char* label; const char* url; };

extern const Cmd CMDS[];
extern const size_t CMD_COUNT;

void cmdBegin();                     // bật USB HID
String cmdListJson();                // danh sách lệnh cho web
bool cmdQueue(const String& id);     // xếp lệnh chờ chạy
void cmdRun();                       // gọi trong loop()