// Nhạc online: tìm bài trên máy chủ nhạc (theo xiaozhi-esp32 bản Việt Nam)
#pragma once
#include <Arduino.h>
#include <AudioFileSource.h>

// Đổi máy chủ nhạc thì sửa 2 dòng 
#define MUSIC_SERVER "http://192.168.123.23:5005"
// #define MUSIC_SERVER "http://www.xiaozhishop.xyz:5005"
#define MUSIC_SECRET "your-esp32-secret-key-2024"

// query dạng "?song=...&artist=..." đã mã hóa. Trả về nguồn MP3, lỗi thì nullptr
AudioFileSource* musicOpen(const char* query, String& title, String& error);
String urlEncode(const String& s, const char* keep = "");
