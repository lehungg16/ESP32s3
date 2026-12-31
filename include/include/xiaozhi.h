#pragma once
#include <Arduino.h>

void xiaozhiBegin();                 // gọi trong setup()
void xiaozhiLoop();                  // gọi trong loop()
bool xiaozhiSet(const String& url);  // rỗng = tắt, false = sai địa chỉ
const char* xiaozhiStatus();
