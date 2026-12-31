#pragma once
#include <Arduino.h>
#include <FS.h>
#include <SD.h>

// Chân nối mạch đọc thẻ nhớ (đổi dây thì sửa 4 số này)
#define SD_CS   7
#define SD_MOSI 15
#define SD_CLK  16
#define SD_MISO 17

void sdBegin();                  // gọi trong setup()
bool sdReady();                  // true = đã nhận thẻ
String sdError();                // lý do không nhận thẻ
