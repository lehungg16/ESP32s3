// Khóa bảo mật U2F: giao thức CTAPHID + CTAP1
#include "fido.h"
#include "fido_cert.h"
#include <Arduino.h>
#include <Preferences.h>
#include "USBHID.h"
#include "esp_system.h"
#include "psa/crypto.h"   // dùng được cả Mbed TLS 3 và 4

static const uint8_t DESC[] = {
  0x06, 0xD0, 0xF1, 0x09, 0x01, 0xA1, 0x01,                                      // FIDO Alliance
  0x09, 0x20, 0x15, 0x00, 0x26, 0xFF, 0x00, 0x75, 0x08, 0x95, 0x40, 0x81, 0x02,  // nhận 64 byte
  0x09, 0x21, 0x15, 0x00, 0x26, 0xFF, 0x00, 0x75, 0x08, 0x95, 0x40, 0x91, 0x02,  // gửi 64 byte
  0xC0
};

static QueueHandle_t rxQueue;
static volatile uint32_t pressedAt = 0;
static volatile bool pressed = false;

static void IRAM_ATTR onButton() { pressedAt = millis(); pressed = true; }

// Mỗi lần bấm BOOT chỉ xác nhận được một thao tác, hết hạn sau 3 giây
static bool usePress() {
  if (!pressed || millis() - pressedAt > 3000) return false;
  pressed = false;
  return true;
}

class FidoHid : public USBHIDDevice {
public:
  USBHID hid;
  FidoHid() { hid.addDevice(this, sizeof(DESC)); }
  uint16_t _onGetDescriptor(uint8_t* dst) override { memcpy(dst, DESC, sizeof(DESC)); return sizeof(DESC); }
  void _onOutput(uint8_t, const uint8_t* buf, uint16_t len) override { push(buf, len); }
  void _onSetFeature(uint8_t, const uint8_t* buf, uint16_t len) override { push(buf, len); }
  void push(const uint8_t* buf, uint16_t len) {
    uint8_t p[64] = {0};
    memcpy(p, buf, len < 64 ? len : 64);
    xQueueSend(rxQueue, p, 0);
  }
};
static FidoHid* dev;

// ---- Mật mã ----
static void sha256(const uint8_t* in, size_t len, uint8_t out[32]) {
  size_t n;
  psa_hash_compute(PSA_ALG_SHA_256, in, len, out, 32, &n);
}

// Khóa gốc 32 byte, tạo một lần và lưu trong NVS (namespace "fido")
static bool master(uint8_t key[32], bool create) {
  Preferences p;
  p.begin("fido", false);
  bool ok = p.getBytesLength("master") == 32 && p.getBytes("master", key, 32) == 32;
  if (!ok && create) {
    esp_fill_random(key, 32);
    ok = p.putBytes("master", key, 32) == 32;
  }
  p.end();
  return ok;
}

// HMAC(khóa gốc, nhãn || appId || nonce)
static void derive(const uint8_t key[32], uint8_t label, const uint8_t* app, const uint8_t* nonce, uint8_t out[32]) {
  uint8_t in[65];
  in[0] = label;
  memcpy(in + 1, app, 32);
  memcpy(in + 33, nonce, 32);
  psa_key_attributes_t at = PSA_KEY_ATTRIBUTES_INIT;
  psa_set_key_type(&at, PSA_KEY_TYPE_HMAC);
  psa_set_key_usage_flags(&at, PSA_KEY_USAGE_SIGN_MESSAGE);
  psa_set_key_algorithm(&at, PSA_ALG_HMAC(PSA_ALG_SHA_256));
  psa_key_id_t id;
  size_t n = 0;
  memset(out, 0, 32);
  if (psa_import_key(&at, key, 32, &id) != PSA_SUCCESS) return;
  psa_mac_compute(id, PSA_ALG_HMAC(PSA_ALG_SHA_256), in, sizeof(in), out, 32, &n);
  psa_destroy_key(id);
}

// Một số nguyên trong chữ ký DER
static size_t derInt(uint8_t* out, const uint8_t* v) {
  size_t i = 0;
  while (i < 31 && !v[i]) i++;
  size_t pad = v[i] >> 7, len = 32 - i + pad;
  out[0] = 0x02; out[1] = len; out[2] = 0;
  memcpy(out + 2 + pad, v + i, 32 - i);
  return 2 + len;
}

// Ký ECDSA P-256 (chữ ký DER). pub != NULL thì trả thêm khóa công khai 65 byte
static size_t sign(const uint8_t priv[32], const uint8_t* msg, size_t len, uint8_t* sig, uint8_t* pub) {
  psa_key_attributes_t at = PSA_KEY_ATTRIBUTES_INIT;
  psa_set_key_type(&at, PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_SECP_R1));
  psa_set_key_bits(&at, 256);
  psa_set_key_usage_flags(&at, PSA_KEY_USAGE_SIGN_HASH);
  psa_set_key_algorithm(&at, PSA_ALG_ECDSA(PSA_ALG_SHA_256));
  psa_key_id_t id;
  if (psa_import_key(&at, priv, 32, &id) != PSA_SUCCESS) return 0;

  size_t n = 1, got = 0;
  if (pub && psa_export_public_key(id, pub, 65, &got) != PSA_SUCCESS) n = 0;
  if (n && sig) {
    uint8_t hash[32], raw[64];
    sha256(msg, len, hash);
    n = 0;
    if (psa_sign_hash(id, PSA_ALG_ECDSA(PSA_ALG_SHA_256), hash, 32, raw, 64, &got) == PSA_SUCCESS) {
      size_t body = derInt(sig + 2, raw);
      body += derInt(sig + 2 + body, raw + 32);
      sig[0] = 0x30; sig[1] = body;
      n = body + 2;
    }
  }
  psa_destroy_key(id);
  return n;
}

static uint16_t status(uint8_t* out, size_t n, uint16_t sw) {
  out[n] = sw >> 8;
  out[n + 1] = sw;
  return n + 2;
}

// ---- Lệnh U2F. d = dữ liệu, trả về độ dài phản hồi ----
static uint16_t doRegister(const uint8_t* d, size_t len, uint8_t* out) {
  if (len != 64) return status(out, 0, 0x6700);
  if (!usePress()) return status(out, 0, 0x6985);   // chờ bấm nút
  const uint8_t *chal = d, *app = d + 32;
  uint8_t key[32], kh[64], priv[32], pub[65];
  if (!master(key, true)) return status(out, 0, 0x6F00);
  esp_fill_random(kh, 32);
  derive(key, 'k', app, kh, priv);
  derive(key, 'm', app, kh, kh + 32);
  if (!sign(priv, NULL, 0, NULL, pub)) return status(out, 0, 0x6F00);

  size_t n = 0;
  out[n++] = 0x05;
  memcpy(out + n, pub, 65); n += 65;
  out[n++] = 64;
  memcpy(out + n, kh, 64); n += 64;
  memcpy(out + n, ATT_CERT, sizeof(ATT_CERT)); n += sizeof(ATT_CERT);

  uint8_t m[1 + 32 + 32 + 64 + 65];
  m[0] = 0;
  memcpy(m + 1, app, 32);
  memcpy(m + 33, chal, 32);
  memcpy(m + 65, kh, 64);
  memcpy(m + 129, pub, 65);
  size_t s = sign(ATT_KEY, m, sizeof(m), out + n, NULL);
  if (!s) return status(out, 0, 0x6F00);
  return status(out, n + s, 0x9000);
}

static uint16_t doAuth(uint8_t p1, const uint8_t* d, size_t len, uint8_t* out) {
  if (len < 65 || len != 65u + d[64]) return status(out, 0, 0x6700);
  const uint8_t *chal = d, *app = d + 32, *kh = d + 65;
  uint8_t key[32], mac[32], priv[32];
  if (d[64] != 64 || !master(key, false)) return status(out, 0, 0x6A80);
  derive(key, 'm', app, kh, mac);
  uint8_t diff = 0;
  for (int i = 0; i < 32; i++) diff |= mac[i] ^ kh[32 + i];
  if (diff) return status(out, 0, 0x6A80);          // khóa này không thuộc trang web này
  if (p1 == 0x07) return status(out, 0, 0x6985);    // chỉ kiểm tra: khóa hợp lệ
  if (!usePress()) return status(out, 0, 0x6985);
  derive(key, 'k', app, kh, priv);

  Preferences p;
  p.begin("fido", false);
  uint32_t count = p.getUInt("count", 0) + 1;
  p.putUInt("count", count);
  p.end();

  out[0] = 1;   // người dùng đã bấm nút
  out[1] = count >> 24; out[2] = count >> 16; out[3] = count >> 8; out[4] = count;
  uint8_t m[32 + 5 + 32];
  memcpy(m, app, 32);
  memcpy(m + 32, out, 5);
  memcpy(m + 37, chal, 32);
  size_t s = sign(priv, m, sizeof(m), out + 5, NULL);
  if (!s) return status(out, 0, 0x6F00);
  return status(out, 5 + s, 0x9000);
}

static uint16_t apdu(const uint8_t* a, size_t len, uint8_t* out) {
  if (len < 4) return status(out, 0, 0x6700);
  if (a[0]) return status(out, 0, 0x6E00);
  const uint8_t* d = a + 4;
  size_t n = 0;
  if (len >= 7 && a[4] == 0) {                  // độ dài mở rộng
    if (len > 7) { n = (a[5] << 8) | a[6]; d = a + 7; }
  } else if (len > 5) { n = a[4]; d = a + 5; }  // độ dài ngắn
  if (n && d + n > a + len) return status(out, 0, 0x6700);
  if (a[1] == 0x01) return doRegister(d, n, out);
  if (a[1] == 0x02) return doAuth(a[2], d, n, out);
  if (a[1] == 0x03) { memcpy(out, "U2F_V2", 6); return status(out, 6, 0x9000); }
  return status(out, 0, 0x6D00);
}

// ---- CTAPHID: chia và ghép gói 64 byte ----
static void sendMsg(uint32_t cid, uint8_t cmd, const uint8_t* data, size_t len) {
  uint8_t p[64] = {0};
  memcpy(p, &cid, 4);
  p[4] = cmd; p[5] = len >> 8; p[6] = len;
  size_t n = len < 57 ? len : 57;
  memcpy(p + 7, data, n);
  dev->hid.SendReport(0, p, 64, 500);
  for (uint8_t seq = 0; n < len; seq++) {
    memset(p + 4, 0, 60);
    p[4] = seq;
    size_t k = len - n < 59 ? len - n : 59;
    memcpy(p + 5, data + n, k);
    n += k;
    dev->hid.SendReport(0, p, 64, 500);
  }
}

static void sendError(uint32_t cid, uint8_t code) { sendMsg(cid, 0xBF, &code, 1); }

static void fidoTask(void*) {
  static uint8_t in[1024], out[1024];
  uint8_t p[64], cmd = 0, seq = 0;
  uint32_t cid, busy = 0, nextCid = 1;
  size_t want = 0, got = 0;
  for (;;) {
    if (xQueueReceive(rxQueue, p, pdMS_TO_TICKS(500)) != pdTRUE) {
      if (busy) { sendError(busy, 0x05); busy = 0; }   // quá thời gian
      continue;
    }
    memcpy(&cid, p, 4);
    if (!cid) continue;
    if (p[4] & 0x80) {                                  // gói đầu
      size_t len = (p[5] << 8) | p[6];
      if (p[4] == 0x86) {                               // INIT
        if (len != 8) { sendError(cid, 0x03); continue; }
        uint32_t give = cid == 0xFFFFFFFF ? nextCid++ : cid;
        if (busy == cid) busy = 0;
        uint8_t r[17];
        memcpy(r, p + 7, 8);
        memcpy(r + 8, &give, 4);
        r[12] = 2; r[13] = 1; r[14] = 0; r[15] = 0;
        r[16] = 0x01;                                   // hỗ trợ WINK, chỉ dùng CTAP1
        sendMsg(cid, 0x86, r, sizeof(r));
        continue;
      }
      if (busy && busy != cid) { sendError(cid, 0x06); continue; }
      if (len > sizeof(in)) { sendError(cid, 0x03); busy = 0; continue; }
      busy = cid; cmd = p[4]; want = len; seq = 0;
      got = len < 57 ? len : 57;
      memcpy(in, p + 7, got);
    } else {                                            // gói tiếp theo
      if (cid != busy) continue;
      if (p[4] != seq++) { sendError(cid, 0x04); busy = 0; continue; }
      size_t k = want - got < 59 ? want - got : 59;
      memcpy(in + got, p + 5, k);
      got += k;
    }
    if (got < want) continue;
    busy = 0;
    if (cmd == 0x83) sendMsg(cid, cmd, out, apdu(in, want, out));
    else if (cmd == 0x81) sendMsg(cid, cmd, in, want);   // PING
    else if (cmd == 0x88) sendMsg(cid, cmd, in, 0);      // WINK
    else if (cmd != 0x91) sendError(cid, 0x01);          // CANCEL không trả lời
  }
}

void fidoBegin() {
  psa_crypto_init();
  rxQueue = xQueueCreate(24, 64);
  dev = new FidoHid();
  dev->hid.begin();
  pinMode(0, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(0), onButton, FALLING);
  xTaskCreate(fidoTask, "fido", 10240, NULL, 2, NULL);
}