#pragma once
#include <Arduino.h>

// Cấu hình màu LED RGB trạng thái. Muốn đổi màu thì chỉ sửa ở file này.
// Thứ tự ưu tiên: Lỗi > OTA > Security > AI/nhạc > Gaming/chỉnh tay > USB khác > WiFi
struct Rgb { uint8_t r, g, b; };

constexpr Rgb RGB_OFF       = {0, 0, 0};
constexpr Rgb RGB_ERROR     = {40, 0, 0};     // đỏ: mất WiFi, lỗi thẻ SD, lỗi lưu file, lỗi OTA
constexpr Rgb RGB_OTA       = {40, 12, 0};    // cam nháy: đang nạp firmware
constexpr Rgb RGB_SECURITY  = {25, 25, 25};   // trắng: USB Security (/usb 3)
constexpr Rgb RGB_AI_WAIT   = {25, 0, 40};    // tím nháy: chờ AI
constexpr Rgb RGB_AI_REPLY  = {0, 30, 30};    // xanh ngọc: AI trả lời
constexpr Rgb RGB_USB_DISK  = {0, 0, 40};     // xanh dương: USB Ổ cứng
constexpr Rgb RGB_USB_KEYS  = {40, 5, 20};    // hồng: USB Bàn phím
constexpr Rgb RGB_WIFI_OK   = {0, 20, 0};     // xanh lá: đã kết nối (nháy = đang kết nối)
constexpr Rgb RGB_WIFI_AP   = {30, 25, 0};    // vàng: đang phát WiFi cấu hình
constexpr Rgb RGB_BUTTON    = {30, 0, 30};    // tím nháy: đang giữ nút BOOT

// 1 = không nhận thẻ SD thì báo đỏ (che cả màu OTA, Security). 0 = bỏ qua lỗi thẻ SD
#define RGB_SD_ERROR   0 //1 là nạp
#define RGB_ERROR_MS   5000   // lỗi lưu file / OTA: giữ đỏ bao lâu

void ledError();              // báo đỏ tạm thời (viết trong main.cpp)
