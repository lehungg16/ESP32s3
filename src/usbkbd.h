#pragma once
#include <Arduino.h>

// 1 = cổng USB (GPIO19/20) nhận bàn phím, tab Lệnh bị tắt
// 0 = như cũ, ESP giả làm bàn phím cho máy tính
#define USB_HOST_KBD 1

void usbKbdBegin();                        // gọi trong setup()
bool usbKbdRead(char& key, bool& shift);   // gọi trong loop(), true = có phím mới
