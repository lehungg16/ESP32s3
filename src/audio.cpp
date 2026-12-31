#include "audio.h"
#include "music.h"
#include <AudioFileSourceBuffer.h>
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
static const size_t CMD = 384;        // "/file" trong thẻ, hoặc "?song=" online
static char lastError[96] = "";

static void setError(const char* s) {
  portENTER_CRITICAL(&mux);
  strlcpy(lastError, s, sizeof(lastError));
  portEXIT_CRITICAL(&mux);
}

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
  AudioFileSource* file = nullptr;
  AudioFileSourceBuffer* buf = nullptr;
  const size_t BUF = 65536;
  void* mem = ps_malloc(BUF);         // bộ đệm nhạc online trong PSRAM
  AudioFileSourceID3* id3 = nullptr;
  static char path[CMD];
  bool online = false;
  uint32_t tPlay = 0;

  auto close = [&]() {
    if (mp3->isRunning()) mp3->stop();
    delete id3;  id3 = nullptr;
    delete buf;  buf = nullptr;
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
        setError("");
        String name = path, error;
        AudioFileSource* src = nullptr;
        online = path[0] == '?';
        if (path[0] == '?') {            // nhạc online
          setError("Đang tìm bài...");
          file = musicOpen(path, name, error);
          if (file && mem) src = buf = new AudioFileSourceBuffer(file, mem, BUF);
          else src = file;
        } else {
          src = file = new AudioFileSourceSD(path);
        }
        if (src) {
          id3 = new AudioFileSourceID3(src);
          out->SetGain(volume / 100.0f);
          if (mp3->begin(id3, out)) { setNow(name.c_str()); setError(""); tPlay = millis(); }
          else { error = "Không phát được file này"; close(); }
        }
        if (error.length()) setError(error.c_str());
        Serial.println("[Nhac] " + (error.length() ? error : "Bat dau phat: " + name));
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
      if (!mp3->loop()) {
        // Dừng ngay sau khi mở: dữ liệu không phải MP3 hoặc mạng bị ngắt
        if (online && millis() - tPlay < 5000) {
          String e = "Nhạc dừng ngay, đã đọc " + String(file->getPos()) + " byte";
          setError(e.c_str());
          Serial.println("[Nhac] " + e);
        }
        close();
      }
      vTaskDelay(1);
    }
  }
}

void audioBegin() {
  q = xQueueCreate(1, CMD);
  vq = xQueueCreate(150, sizeof(Voice));
  xTaskCreatePinnedToCore(task, "audio", 32768, nullptr, 2, nullptr, 1);
}

void audioPlay(const String& path) {
  char p[CMD];
  strlcpy(p, path.c_str(), sizeof(p));
  if (q) xQueueOverwrite(q, p);
}

void audioPlayOnline(const String& song, const String& artist) {
  audioPlay("?song=" + urlEncode(song) + "&artist=" + urlEncode(artist));
}

String audioError() {
  char e[sizeof(lastError)];
  portENTER_CRITICAL(&mux);
  memcpy(e, lastError, sizeof(e));
  portEXIT_CRITICAL(&mux);
  return String(e);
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
