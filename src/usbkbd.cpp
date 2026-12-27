// Đọc bàn phím USB (chế độ Host). Không hỗ trợ cắm qua USB hub.
#include "usbkbd.h"
#include "usb/usb_host.h"

static usb_host_client_handle_t client;
static usb_device_handle_t dev;
static usb_transfer_t* xfer;
static QueueHandle_t keys;
static uint8_t intf, epIn, last[6];
static uint16_t mps;
static bool busy, gone;

// Mã phím HID -> ký tự phím tắt
static char toChar(uint8_t code) {
  switch (code) {
    case 0x15: return 'r';
    case 0x0A: return 'g';
    case 0x05: return 'b';
    case 0x10: return 'm';
    case 0x16: return 's';
    case 0x09: return 'f';
  }
  return 0;
}

static void onReport(usb_transfer_t* t) {
  busy = false;
  if (gone || t->status != USB_TRANSFER_STATUS_COMPLETED) return;
  if (t->actual_num_bytes >= 8) {
    const uint8_t* d = t->data_buffer;
    bool shift = d[0] & 0x22;                 // Shift trái hoặc phải
    for (int i = 2; i < 8; i++) {
      char c = toChar(d[i]);
      if (!c || memchr(last, d[i], 6)) continue;   // chỉ nhận lúc vừa nhấn
      uint16_t v = c | (shift ? 0x100 : 0);
      xQueueSend(keys, &v, 0);
    }
    memcpy(last, d + 2, 6);
  }
  busy = usb_host_transfer_submit(t) == ESP_OK;
}

// Đã chuyển bàn phím sang chế độ boot -> bắt đầu đọc phím
static void onReady(usb_transfer_t* t) {
  busy = false;
  if (gone) return;
  t->bEndpointAddress = epIn;
  t->num_bytes = mps;
  t->callback = onReport;
  busy = usb_host_transfer_submit(t) == ESP_OK;
}

// Tìm giao diện bàn phím: class 3 (HID), subclass 1 (boot), protocol 1
static bool findKeyboard(const usb_config_desc_t* cfg) {
  const uint8_t* p = (const uint8_t*)cfg;
  const uint8_t* end = p + cfg->wTotalLength;
  bool found = false;
  for (; p + 2 <= end && p[0]; p += p[0]) {
    if (p[1] == 0x04) {                       // interface
      found = p[5] == 3 && p[6] == 1 && p[7] == 1;
      if (found) intf = p[2];
    } else if (p[1] == 0x05 && found && (p[2] & 0x80) && (p[3] & 3) == 3) {   // endpoint IN
      epIn = p[2];
      mps = p[4] | (p[5] << 8);
      return true;
    }
  }
  return false;
}

static void openDevice(uint8_t addr) {
  if (dev || usb_host_device_open(client, addr, &dev) != ESP_OK) return;
  const usb_config_desc_t* cfg;
  if (usb_host_get_active_config_descriptor(dev, &cfg) != ESP_OK || !findKeyboard(cfg)
      || usb_host_interface_claim(client, dev, intf, 0) != ESP_OK) {
    usb_host_device_close(client, dev);
    dev = nullptr;
    Serial.println("USB: khong phai ban phim");
    return;
  }
  if (usb_host_transfer_alloc(64, 0, &xfer) != ESP_OK) {
    usb_host_interface_release(client, dev, intf);
    usb_host_device_close(client, dev);
    dev = nullptr;
    return;
  }
  memset(last, 0, sizeof(last));
  // SET_PROTOCOL(boot)
  const uint8_t setup[8] = {0x21, 0x0B, 0, 0, intf, 0, 0, 0};
  memcpy(xfer->data_buffer, setup, 8);
  xfer->device_handle = dev;
  xfer->bEndpointAddress = 0;
  xfer->num_bytes = 8;
  xfer->callback = onReady;
  xfer->context = nullptr;
  busy = usb_host_transfer_submit_control(client, xfer) == ESP_OK;
  Serial.println("USB: da nhan ban phim");
}

static void onEvent(const usb_host_client_event_msg_t* msg, void*) {
  if (msg->event == USB_HOST_CLIENT_EVENT_NEW_DEV) openDevice(msg->new_dev.address);
  else if (msg->event == USB_HOST_CLIENT_EVENT_DEV_GONE && msg->dev_gone.dev_hdl == dev) gone = true;
}

static void clientTask(void*) {
  usb_host_client_config_t cfg = {};
  cfg.is_synchronous = false;
  cfg.max_num_event_msg = 5;
  cfg.async.client_event_callback = onEvent;
  if (usb_host_client_register(&cfg, &client) != ESP_OK) vTaskDelete(nullptr);
  for (;;) {
    usb_host_client_handle_events(client, pdMS_TO_TICKS(100));
    if (gone && !busy) {                      // rút phím: dọn để cắm lại được
      usb_host_transfer_free(xfer);
      usb_host_interface_release(client, dev, intf);
      usb_host_device_close(client, dev);
      dev = nullptr;
      gone = false;
    }
  }
}

static void libTask(void*) {
  for (;;) {
    uint32_t flags;
    usb_host_lib_handle_events(portMAX_DELAY, &flags);
  }
}

void usbKbdBegin() {
  keys = xQueueCreate(8, sizeof(uint16_t));
  usb_host_config_t cfg = {};
  cfg.intr_flags = ESP_INTR_FLAG_LEVEL1;
  if (usb_host_install(&cfg) != ESP_OK) { Serial.println("USB host loi"); return; }
  xTaskCreatePinnedToCore(libTask, "usb_lib", 4096, nullptr, 2, nullptr, 0);
  xTaskCreatePinnedToCore(clientTask, "usb_kbd", 4096, nullptr, 2, nullptr, 0);
}

bool usbKbdRead(char& key, bool& shift) {
  uint16_t v;
  if (!keys || !xQueueReceive(keys, &v, 0)) return false;
  key = v & 0xFF;
  shift = v >> 8;
  return true;
}
