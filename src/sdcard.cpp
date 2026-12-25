#include "sdcard.h"
#include <SPI.h>

static SPIClass spi(HSPI);
static bool ready = false;
static String error;

// Gửi lệnh CMD0: thẻ nối đúng và có điện sẽ trả về 0x01
static uint8_t probe() {
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
  spi.beginTransaction(SPISettings(400000, MSBFIRST, SPI_MODE0));
  if (spi.transfer(0xA5) == 0xA5 && spi.transfer(0x5A) == 0x5A) {   // MOSI đang nối tắt với MISO
    spi.endTransaction();
    return 0xA5;
  }
  for (int i = 0; i < 10; i++) spi.transfer(0xFF);   // đánh thức thẻ
  digitalWrite(SD_CS, LOW);
  const uint8_t cmd0[] = {0x40, 0, 0, 0, 0, 0x95};
  for (uint8_t b : cmd0) spi.transfer(b);
  uint8_t r = 0xFF;
  for (int i = 0; i < 10 && r == 0xFF; i++) r = spi.transfer(0xFF);
  digitalWrite(SD_CS, HIGH);
  spi.transfer(0xFF);
  spi.endTransaction();
  return r;
}

void sdBegin() {
  spi.begin(SD_CLK, SD_MISO, SD_MOSI, SD_CS);
  gpio_pullup_en((gpio_num_t)SD_MISO);   // bù điện trở kéo lên nếu mạch thiếu
  gpio_pullup_en((gpio_num_t)SD_CS);
  delay(10);
  for (uint32_t hz : {20000000, 4000000, 1000000}) {   // thử từ nhanh đến chậm
    SD.end();
    ready = SD.begin(SD_CS, spi, hz);
    if (ready) break;
  }
  if (ready) error = "";
  else {
    SD.end();
    uint8_t r = probe();
    if (r == 0xA5) error = "Thử nối tắt ĐẠT: chân 15 và 17 của ESP32 tốt";
    else if (r == 0x01) error = "Thẻ có phản hồi nhưng không đọc được: format FAT32";
    else error = "Thẻ không phản hồi (mã 0x" + String(r, HEX) + "): kiểm tra nguồn và dây";
  }
  Serial.println(ready ? String("Da nhan the SD") : error);
}

bool sdReady() { return ready; }

String sdError() { return error; }
