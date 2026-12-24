#pragma once
#include <Arduino.h>

typedef String (*TgHandler)(const String& text);   // nhận lệnh, trả lời

void tgBegin(TgHandler handler);                   // gọi trong setup()
void tgLoop();                                     // gọi trong loop()
void tgSave(const String& token, const String& chat);
