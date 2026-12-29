#pragma once
#include <Arduino.h>

// Chân nối MAX98357A (đổi dây thì sửa 3 số này)
#define I2S_LRC  4
#define I2S_BCLK 5
#define I2S_DOUT 6

// GPIO19/20 là D-/D+ của USB: loa dùng 2 chân này thì phải tắt bàn phím USB
#define AUDIO_USES_USB (I2S_LRC == 19 || I2S_LRC == 20 || I2S_BCLK == 19 || I2S_BCLK == 20 || I2S_DOUT == 19 || I2S_DOUT == 20)

void audioBegin();                    // gọi trong setup()
void audioPlay(const String& path);   // phát file MP3 trong thẻ nhớ
void audioStop();
void audioPause(bool on);              // true = tạm dừng, false = tiếp tục
bool audioPaused();
void audioVolume(int percent);        // 0..100
int audioGetVolume();
void audioVoice(const uint8_t* data, size_t len); // 1 gói Opus giọng nói AI
String audioNow();                    // file đang phát, rỗng = không phát
