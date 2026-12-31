#pragma once
#include <Arduino.h>

void aiBegin();                  // gọi trong setup()
void aiLoop();                   // gọi trong loop()
bool aiSend(const String& text); // gửi tin nhắn chữ cho Xiaozhi
String aiStateJson();            // trạng thái + hội thoại cho web
int aiMode();                    // 0 rảnh, 1 đang chờ, 2 đang trả lời
