// // Kiểm tra loa MAX98357A qua Serial Monitor (115200). Không cần WiFi, LittleFS.
// #include <Arduino.h>
// #include <Preferences.h>
// #include <driver/i2s.h>
// #include <math.h>

// #define I2S_LRC  16
// #define I2S_BCLK 15
// #define I2S_DOUT 7
// #define RATE     22050

// Preferences prefs;
// int vol = 5;   // % biên độ, bắt đầu rất nhỏ cho an toàn

// void tone_(float freq, int ms) {
//   static float phase = 0;
//   int16_t buf[256 * 2];
//   int frames = RATE * ms / 1000;
//   while (frames > 0) {
//     for (int i = 0; i < 256; i++) {
//       int16_t s = (int16_t)(sinf(phase) * 32767 * vol / 100);
//       buf[i * 2] = buf[i * 2 + 1] = s;
//       phase += 2 * PI * freq / RATE;
//       if (phase > 2 * PI) phase -= 2 * PI;
//     }
//     size_t n;
//     i2s_write(I2S_NUM_0, buf, sizeof(buf), &n, portMAX_DELAY);
//     frames -= 256;
//   }
//   i2s_zero_dma_buffer(I2S_NUM_0);
// }

// void menu() {
//   Serial.println("\n1: bip 1kHz | 2: quet tan so | 3: tang dan am luong");
//   Serial.println("+ / - : chinh am luong | h: menu");
//   Serial.printf("Am luong: %d%%\n", vol);
// }

// // Lưu mức đang thử, nếu mạch khởi động lại thì biết chết ở mức nào
// void stepTest() {
//   int old = vol;
//   for (int v = 5; v <= 80; v += 5) {
//     vol = v;
//     prefs.putInt("step", v);
//     Serial.printf("Dang thu %d%%\n", v);
//     Serial.flush();
//     tone_(1000, 1000);
//     delay(300);
//   }
//   prefs.putInt("step", 0);
//   vol = old;
//   Serial.println("Qua het cac muc, mach khong khoi dong lai.");
// }

// void setup() {
//   Serial.begin(115200);
//   delay(1500);
//   prefs.begin("testloa", false);
//   Serial.printf("\n=== TEST LOA ===\nMa khoi dong: %d (1=cap dien, 4=loi code, 9=sut ap)\n", (int)esp_reset_reason());
//   int died = prefs.getInt("step", 0);
//   if (died) Serial.printf(">>> Lan truoc bi ngat khi dang thu muc %d%%\n", died);
//   prefs.putInt("step", 0);

//   i2s_config_t cfg = {};
//   cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
//   cfg.sample_rate = RATE;
//   cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
//   cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
//   cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
//   cfg.dma_buf_count = 8;
//   cfg.dma_buf_len = 256;
//   cfg.tx_desc_auto_clear = true;
//   i2s_pin_config_t pins = {};
//   pins.mck_io_num = I2S_PIN_NO_CHANGE;
//   pins.bck_io_num = I2S_BCLK;
//   pins.ws_io_num = I2S_LRC;
//   pins.data_out_num = I2S_DOUT;
//   pins.data_in_num = I2S_PIN_NO_CHANGE;
//   esp_err_t e1 = i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr);
//   esp_err_t e2 = i2s_set_pin(I2S_NUM_0, &pins);
//   Serial.printf("I2S: %s / %s\n", esp_err_to_name(e1), esp_err_to_name(e2));
//   menu();
// }

// void loop() {
//   if (!Serial.available()) { delay(10); return; }
//   char c = Serial.read();
//   if (c == '1') { Serial.println("Bip..."); tone_(1000, 1000); Serial.println("Xong"); }
//   else if (c == '2') {
//     for (int f = 200; f <= 5000; f += 200) { Serial.printf("%d Hz\n", f); tone_(f, 250); }
//   }
//   else if (c == '3') stepTest();
//   else if (c == '+') { vol = min(vol + 5, 80); menu(); }
//   else if (c == '-') { vol = max(vol - 5, 5); menu(); }
//   else if (c == 'h') menu();
// }
