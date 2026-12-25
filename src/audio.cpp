#include "audio.h"
#include <SD.h>
#include <AudioFileSourceSD.h>
#include <AudioFileSourceID3.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutputI2S.h>

static QueueHandle_t q;               // đường dẫn cần phát, rỗng = dừng
static volatile int volume = 30;
static char now[64] = "";
static volatile bool paused = false;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

static void setNow(const char* s) {
  portENTER_CRITICAL(&mux);
  strlcpy(now, s, sizeof(now));
  portEXIT_CRITICAL(&mux);
}

// Phát nhạc ở task riêng để web không làm tiếng bị giật
static void task(void*) {
  AudioOutputI2S* out = new AudioOutputI2S();
  out->SetPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  out->SetOutputModeMono(true);
  AudioGeneratorMP3* mp3 = new AudioGeneratorMP3();
  AudioFileSourceSD* file = nullptr;
  AudioFileSourceID3* id3 = nullptr;
  char path[64];

  auto close = [&]() {
    if (mp3->isRunning()) mp3->stop();
    delete id3;  id3 = nullptr;
    delete file; file = nullptr;
    setNow("");
    paused = false;
  };

  for (;;) {
    // Đang phát thì không chờ, đang rảnh thì ngủ đến khi có yêu cầu
    if (xQueueReceive(q, path, mp3->isRunning() ? (paused ? pdMS_TO_TICKS(50) : 0) : portMAX_DELAY)) {
      close();
      if (path[0]) {
        file = new AudioFileSourceSD(path);
        id3 = new AudioFileSourceID3(file);
        out->SetGain(volume / 100.0f);
        if (mp3->begin(id3, out)) setNow(path);
        else close();
      }
    }
    if (mp3->isRunning() && !paused) {
      out->SetGain(volume / 100.0f);
      if (!mp3->loop()) close();
      vTaskDelay(1);
    }
  }
}

void audioBegin() {
  q = xQueueCreate(1, 64);
  xTaskCreatePinnedToCore(task, "audio", 12288, nullptr, 2, nullptr, 1);
}

void audioPlay(const String& path) {
  char p[64];
  strlcpy(p, path.c_str(), sizeof(p));
  if (q) xQueueOverwrite(q, p);
}

void audioStop() { audioPlay(""); }

void audioPause(bool on) { paused = on; }

bool audioPaused() { return paused; }

void audioVolume(int percent) { volume = constrain(percent, 0, 100); }

int audioGetVolume() { return volume; }

String audioNow() {
  char p[64];
  portENTER_CRITICAL(&mux);
  memcpy(p, now, sizeof(p));
  portEXIT_CRITICAL(&mux);
  return String(p);
}
