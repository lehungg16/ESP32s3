#pragma once
#include <Arduino.h>

// Chế độ USB: 0 tắt, 1 ổ cứng (thẻ SD), 2 bàn phím, 3 nhận stream (chưa có chức năng)
void usbBegin();                  // gọi trong setup(), sau sdBegin()
void usbLoop();                   // gọi trong loop()
int usbMode();
String usbSet(int m);             // rỗng = thành công, còn lại là lý do lỗi
bool usbKey(const String& name);  // chỉ chạy ở chế độ bàn phím
