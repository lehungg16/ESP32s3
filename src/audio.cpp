#include "audio.h"
#include <SD.h>
#include <AudioFileSourceSD.h>
#include <AudioFileSourceID3.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutputI2S.h>
#include <libopus/include/opus.h>

// Giọng AI: hàng đợi các gói Opus, giải mã ở 24 kHz
struct Voice { uint8_t* p; size_t n; };
static QueueHandle_t vq;
struct Speaker : AudioOutputI2S { int rate() { return hertz; } };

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
  Speaker* out = new Speaker();
  int err, musicRate = 44100;
  OpusDecoder* dec = opus_decoder_create(24000, 1, &err);
  static int16_t pcm[2880];           // tối đa 120 ms
  bool talking = false;
  uint32_t tVoice = 0;
  Voice v;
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
    // Đang có việc thì không chờ, đang rảnh thì ngủ 5 ms
    bool busy = (mp3->isRunning() && !paused && !talking) || uxQueueMessagesWaiting(vq);
    if (xQueueReceive(q, path, busy ? 0 : pdMS_TO_TICKS(5))) {
      close();
      if (path[0]) {
        file = new AudioFileSourceSD(path);
        id3 = new AudioFileSourceID3(file);
        out->SetGain(volume / 100.0f);
        if (mp3->begin(id3, out)) setNow(path);
        else close();
      }
      if (talking) { out->begin(); out->SetRate(24000); }   // close() có thể đã tắt I2S
    }
    // Giọng AI được ưu tiên, nhạc tạm nhường rồi phát tiếp
    if (xQueueReceive(vq, &v, 0)) {
      if (!talking) {
        talking = true;
        musicRate = out->rate();
        if (!mp3->isRunning()) out->begin();
        out->SetRate(24000);
      }
      int n = dec ? opus_decode(dec, v.p, v.n, pcm, 2880, 0) : 0;
      free(v.p);
      out->SetGain(volume / 100.0f);
      for (int i = 0; i < n; i++) {
        int16_t s[2] = {pcm[i], pcm[i]};
        for (int k = 0; k < 100 && !out->ConsumeSample(s); k++) vTaskDelay(1);
      }
      tVoice = millis();
      continue;
    }
    if (talking) {
      if (millis() - tVoice < 600) continue;   // chờ gói kế tiếp
      talking = false;
      if (mp3->isRunning()) out->SetRate(musicRate);
      else out->stop();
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
  vq = xQueueCreate(150, sizeof(Voice));
  xTaskCreatePinnedToCore(task, "audio", 32768, nullptr, 2, nullptr, 1);
}

void audioPlay(const String& path) {
  char p[64];
  strlcpy(p, path.c_str(), sizeof(p));
  if (q) xQueueOverwrite(q, p);
}

void audioStop() { audioPlay(""); }

void audioVoice(const uint8_t* data, size_t len) {
  if (!vq || !len) return;
  Voice v = {(uint8_t*)ps_malloc(len), len};
  if (!v.p) return;
  memcpy(v.p, data, len);
  if (!xQueueSend(vq, &v, 0)) free(v.p);
}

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
