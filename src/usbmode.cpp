// ESP32-S3 cắm vào máy tính: ổ cứng (thẻ SD) + bàn phím
#include "usbmode.h"
#include "audio.h"
#include "sdcard.h"
#include "fido.h"
#include <Preferences.h>
#include "USB.h"
#include "USBMSC.h"
#include "USBHIDKeyboard.h"
#include "USBHIDConsumerControl.h"

#if ARDUINO_USB_MODE
#error "Can -DARDUINO_USB_MODE=0 trong platformio.ini"
#endif

// Tạo lúc chạy: ở chế độ Security chỉ được có thiết bị FIDO
static USBMSC* msc;
static USBHIDKeyboard* kb;
static USBHIDConsumerControl* media;
static uint32_t rebootAt = 0;
static volatile int mode = 0;
static volatile bool ejected = false;

static int32_t onRead(uint32_t lba, uint32_t offset, void* buffer, uint32_t size) {
  if (mode != 1 || offset || size % 512) return -1;
  for (uint32_t i = 0; i < size / 512; i++)
    if (!SD.readRAW((uint8_t*)buffer + i * 512, lba + i)) return -1;
  return size;
}

static int32_t onWrite(uint32_t lba, uint32_t offset, uint8_t* buffer, uint32_t size) {
  if (mode != 1 || offset || size % 512) return -1;
  for (uint32_t i = 0; i < size / 512; i++)
    if (!SD.writeRAW(buffer + i * 512, lba + i)) return -1;
  return size;
}

// Người dùng bấm Eject trên máy tính -> tự tắt chế độ ổ cứng
static bool onStartStop(uint8_t, bool start, bool eject) {
  if (eject && !start) ejected = true;
  return true;
}

static void saveBoot(int m) {
  Preferences p;
  p.begin("usb", false);
  p.putUChar("boot", m);
  p.end();
}

void usbBegin() {
  Preferences p;
  p.begin("usb", true);
  int boot = p.getUChar("boot", 0);
  p.end();
  if (boot == 3) {
    fidoBegin();
    mode = 3;
    USB.productName("ESP32S3 Security Key");
    USB.begin();
    return;
  }
  msc = new USBMSC();
  kb = new USBHIDKeyboard();
  media = new USBHIDConsumerControl();
  msc->vendorID("ESP32S3");
  msc->productID("SD Card");
  msc->productRevision("1.0");
  msc->onRead(onRead);
  msc->onWrite(onWrite);
  msc->onStartStop(onStartStop);
  msc->mediaPresent(false);
  msc->begin(sdReady() ? SD.numSectors() : 0, 512);
  kb->begin();
  media->begin();
  USB.begin();
  if (boot) { saveBoot(0); usbSet(boot); }   // chế độ được chọn khi đang ở Security
}

int usbMode() { return mode; }

// Máy tính đã ghi vào thẻ nên ESP phải nhận lại thẻ mới thấy đúng file
static void diskOff() {
  msc->mediaPresent(false);
  mode = 0;
  delay(200);
  audioStop();
  delay(100);
  SD.end();
  sdBegin();
}

String usbSet(int m) {
  if (m < 0 || m > 3) return "Chế độ không hợp lệ";
  if (rebootAt) return "Đang khởi động lại, chờ vài giây";
  if (m == mode) return "";
  if (mode == 1) diskOff();
  if (m == 3 || mode == 3) {      // đổi loại thiết bị USB phải khởi động lại
    saveBoot(m);
    mode = m;
    rebootAt = millis() + 2500;
    return "";
  }
  mode = 0;
  if (m == 1) {
    if (!sdReady()) sdBegin();
    if (!sdReady()) return "Chưa nhận thẻ SD";
    if (!msc->begin(SD.numSectors(), SD.sectorSize())) return "Không mở được ổ cứng";
    ejected = false;
    mode = 1;
    msc->mediaPresent(true);
  }
  mode = m;
  return "";
}

void usbLoop() {
  if (rebootAt && (int32_t)(millis() - rebootAt) >= 0) ESP.restart();
  if (!ejected) return;
  ejected = false;
  if (mode == 1) { delay(500); diskOff(); }
}

static void tapMedia(uint16_t code) {
  media->press(code);
  delay(20);
  media->release();
}

// Dùng chung: Win+R, gõ thẳng vào hộp Run rồi Enter (không qua cmd)
static void runWin(const char* text) {
  kb->press(KEY_LEFT_GUI);
  kb->press('r');
  delay(50);
  kb->releaseAll();
  delay(100);                 // chờ hộp Run hiện ra
  kb->print(text);
  kb->write(KEY_DELETE);       // xóa phần Windows tự gợi ý thêm (nếu có)
  kb->write(KEY_RETURN);
}

// ---- Lệnh mở ứng dụng / trang web: mỗi lệnh một hàm ----
static void openChrome() { runWin("chrome https://wwww.google.com"); }
static void openGithub() { runWin("https://github.com"); }
static void openPhimHay() { runWin("https://phimhay.com"); }


// Tên phím trùng với chữ trên nút web và nút Telegram
bool usbKey(const String& name) {
  if (mode != 2 || !kb) return false;
  if (name == "Up") kb->write(KEY_UP_ARROW);
  else if (name == "Down") kb->write(KEY_DOWN_ARROW);
  else if (name == "Left") kb->write(KEY_LEFT_ARROW);
  else if (name == "Right") kb->write(KEY_RIGHT_ARROW);
  else if (name == "Enter") kb->write(KEY_RETURN);
  else if (name == "Chrome") openChrome();
  else if (name == "GitHub") openGithub();
  else if (name == "PhimHay") openPhimHay();
  else if (name == "Audio +") tapMedia(0x00E9);
  else if (name == "Audio -") tapMedia(0x00EA);
  else if (name == "Mute") tapMedia(0x00E2);
  else if (name == "Light +") tapMedia(0x006F);
  else if (name == "Light -") tapMedia(0x0070);
  else return false;
  return true;
}
