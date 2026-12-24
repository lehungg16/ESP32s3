# ESP32-S3 Multi-Function Web Server

<p align="center">
  <img src="https://img.shields.io/badge/Platform-ESP32--S3-blue?style=for-the-badge&logo=espressif" />
  <img src="https://img.shields.io/badge/Framework-Arduino-00979D?style=for-the-badge&logo=arduino" />
  <img src="https://img.shields.io/badge/Build-PlatformIO-orange?style=for-the-badge&logo=platformio" />
  <img src="https://img.shields.io/badge/Version-5.0.0-success?style=for-the-badge" />
</p>

<p align="center">
  <b>Biến ESP32-S3 thành một máy chủ mini có thể điều khiển và quản lý hoàn toàn thông qua trình duyệt web.</b>
</p>

---

## 1. Giới thiệu

**ESP32-S3 Multi-Function Web Server** là dự án xây dựng một hệ thống Web Server chạy trực tiếp trên vi điều khiển ESP32-S3.

Thay vì phải kết nối ESP32 với máy tính để thực hiện từng thao tác, người dùng có thể truy cập giao diện web bằng điện thoại hoặc máy tính để quản lý thiết bị.

Dự án tích hợp nhiều chức năng trong một firmware:

- Quản lý và cấu hình kết nối WiFi.
- Giám sát thông tin hệ thống theo thời gian thực.
- Quản lý dữ liệu trên bộ nhớ LittleFS.
- Upload, download và phát video trực tiếp.
- Điều khiển LED RGB và các chân GPIO.
- Cập nhật firmware từ xa thông qua OTA.
- Phát nhạc MP3 qua module khuếch đại âm thanh MAX98357A.
- Điều khiển thiết bị từ xa thông qua Telegram Bot.

## 2. Tính năng chính

### 2.1. WiFi Management

- ESP32-S3 tự phát WiFi cấu hình khi chưa có thông tin mạng.
- Quét và hiển thị danh sách WiFi xung quanh.
- Kết nối WiFi bằng DHCP hoặc cấu hình IP tĩnh.
- Lưu thông tin WiFi vào bộ nhớ Preferences.
- Truy cập thiết bị thông qua địa chỉ `esp32.local`.
- Tự động tắt Access Point sau khi kết nối mạng thành công.
- Tự bật lại Access Point khi mất kết nối quá thời gian quy định.
- Nhấn giữ nút BOOT 10 giây để bật lại WiFi cấu hình.

### 2.2. System Monitoring

Theo dõi thông tin hoạt động của ESP32-S3:

- Trạng thái kết nối WiFi.
- Địa chỉ IP hiện tại.
- Cường độ tín hiệu WiFi (RSSI).
- Địa chỉ MAC.
- Thông tin chip và xung nhịp CPU.
- RAM còn trống.
- Dung lượng Flash.
- Dung lượng LittleFS đã sử dụng.
- Thời gian thiết bị hoạt động (Uptime).

### 2.3. LittleFS File Manager

Quản lý dữ liệu trực tiếp trên bộ nhớ Flash:

- Hiển thị danh sách file và thư mục.
- Upload file từ máy tính hoặc điện thoại.
- Hỗ trợ kéo thả file vào giao diện web.
- Hiển thị tiến trình upload theo phần trăm.
- Download file từ ESP32-S3.
- Xóa file không cần thiết.
- Kiểm tra dung lượng bộ nhớ đã sử dụng.

### 2.4. Video Player

Tích hợp trình phát video ngay trên giao diện web:

- Phát video MP4 và WebM.
- Phát trực tiếp từ bộ nhớ LittleFS.
- Hỗ trợ tua video.
- Sử dụng HTTP Range Request để truyền dữ liệu theo từng đoạn.
- Không cần tải toàn bộ video về máy trước khi xem.

### 2.5. RGB LED & GPIO Control

Điều khiển phần cứng thông qua trình duyệt:

**RGB LED**
- Bật/tắt LED.
- Tùy chỉnh màu sắc.
- Chuyển đổi hiệu ứng màu.
- Chế độ tự động hiển thị trạng thái thiết bị.
- Gaming Mode với hiệu ứng cầu vồng liên tục.

**GPIO**
- Hiển thị danh sách chân GPIO được hỗ trợ.
- Điều khiển trạng thái HIGH/LOW.
- Bật/tắt chân GPIO từ giao diện web.

### 2.6. Firmware OTA Update

Cập nhật firmware mà không cần kết nối cáp USB để nạp chương trình:

- Upload firmware `.bin` qua giao diện web.
- Hiển thị tiến trình cập nhật.
- Kiểm tra trạng thái nạp firmware.
- Tự động khởi động lại sau khi cập nhật thành công.
- Sử dụng hai phân vùng OTA để hỗ trợ cập nhật firmware.

### 2.7. MP3 Music Player

Tích hợp trình phát nhạc sử dụng module MAX98357A:

- Upload file MP3 lên LittleFS.
- Hiển thị danh sách nhạc có sẵn.
- Tìm kiếm bài hát theo tên.
- Phát nhạc trực tiếp từ bộ nhớ ESP32-S3.
- Dừng phát nhạc.
- Điều chỉnh âm lượng từ giao diện web.
- Xử lý phát nhạc trên FreeRTOS Task riêng để hạn chế ảnh hưởng đến Web Server.

### 2.8. Telegram Bot

Hỗ trợ giám sát và điều khiển thiết bị từ xa thông qua Telegram:

- Nhận thông báo khi ESP32-S3 kết nối WiFi.
- Kiểm tra thông tin thiết bị bằng `/info`.
- Xem danh sách GPIO bằng `/pins`.
- Điều khiển LED bằng `/on`, `/off`.
- Bật chế độ LED tự động bằng `/auto`.
- Bật Gaming Mode bằng `/game`.
- Điều khiển GPIO từ xa.
- Gửi file hoặc video qua Telegram để lưu vào LittleFS.

## 3. Giao diện Web

Giao diện được thiết kế theo hướng đơn giản, trực quan và có thể sử dụng trên cả máy tính lẫn điện thoại.

Các nhóm chức năng chính:

| Khu vực | Chức năng |
|---|---|
| WiFi Setup | Cấu hình và quản lý WiFi |
| Giải trí | Quản lý file, phát video, điều khiển LED và phát nhạc |
| Update | Cập nhật firmware và các chức năng hệ thống |

Giao diện hỗ trợ:
- Chế độ sáng và tối (Light/Dark Mode).
- Hiển thị trạng thái thiết bị.
- Thanh tiến trình upload và OTA.
- Thao tác kéo thả file.
- Các nút điều khiển nhanh.

## 4. Phần cứng sử dụng

| Thành phần | Mô tả |
|---|---|
| ESP32-S3 DevKitC-1 | Vi điều khiển chính |
| Flash 16MB | Lưu firmware và dữ liệu |
| PSRAM 8MB | Bộ nhớ mở rộng |
| MAX98357A | Module khuếch đại âm thanh I2S |
| RGB LED | Hiển thị trạng thái và hiệu ứng |
| Nút BOOT | Kích hoạt WiFi cấu hình |

**Cấu hình mục tiêu:** ESP32-S3 N16R8 (16MB Flash + 8MB PSRAM).

## 5. Công nghệ sử dụng

| Công nghệ | Vai trò |
|---|---|
| Arduino Framework | Phát triển firmware |
| PlatformIO | Quản lý và biên dịch dự án |
| ESP32 WiFi | Kết nối mạng không dây |
| WebServer | Xây dựng HTTP Server |
| ESPmDNS | Truy cập bằng tên miền nội bộ |
| Preferences | Lưu cấu hình thiết bị |
| LittleFS | Hệ thống lưu trữ file |
| ESP32 Update | Cập nhật firmware OTA |
| FreeRTOS | Quản lý các tác vụ độc lập |
| ESP8266Audio | Giải mã và phát nhạc MP3 |
| LVGL | Thư viện giao diện được khai báo trong cấu hình dự án |

## 6. Cài đặt và sử dụng

### 6.1. Yêu cầu

- Visual Studio Code.
- PlatformIO IDE Extension.
- ESP32-S3 DevKitC-1 N16R8.
- Cáp USB hỗ trợ truyền dữ liệu.

### 6.2. Clone repository

```bash
git clone https://github.com/lehungg16/ESP32s3.git

cd ESP32s3
```

### 6.3. Build firmware

Mở dự án bằng Visual Studio Code và chọn môi trường:

```ini
[env:esp32-s3-devkitc-1]
```

Biên dịch firmware bằng lệnh:

```bash
pio run
```

### 6.4. Upload firmware

Kết nối ESP32-S3 với máy tính và thực hiện:

```bash
pio run --target upload
```

### 6.5. Upload dữ liệu LittleFS

Sau khi nạp firmware, có thể upload dữ liệu lên LittleFS bằng:

```bash
pio run --target uploadfs
```

## 7. Hướng dẫn truy cập

Khi khởi động lần đầu, ESP32-S3 sẽ phát WiFi cấu hình:

| Thông tin | Giá trị |
|---|---|
| WiFi SSID | `ESP32S3-Setup` |
| WiFi Password | `12345678` |
| Địa chỉ cấu hình | `http://192.168.4.1` |

Các bước thực hiện:

1. Kết nối điện thoại hoặc máy tính vào WiFi `ESP32S3-Setup`.
2. Mở trình duyệt và truy cập `http://192.168.4.1`.
3. Chọn mạng WiFi muốn kết nối.
4. Nhập mật khẩu WiFi và cấu hình DHCP hoặc IP tĩnh.
5. Lưu cấu hình và chờ ESP32-S3 kết nối.
6. Sau khi kết nối thành công, truy cập bằng địa chỉ IP được cấp hoặc `http://esp32.local`.

**Lưu ý bảo mật:** Nên thay đổi mật khẩu quản trị mặc định trước khi sử dụng trong mạng thực tế.

## 8. Cấu trúc dự án

```text
ESP32s3/
│
├── include/
│   ├── lv_conf.h
│   └── web_pages.h
│
├── lib/
│
├── src/
│   ├── main.cpp
│   ├── audio.cpp
│   ├── audio.h
│   ├── commands.cpp
│   ├── commands.h
│   ├── telegram.cpp
│   ├── telegram.h
│   └── test_loa.cpp
│
├── partitions.csv
├── platformio.ini
├── README.md
└── 7. CÁC BẢN CẬP NHẬT (CHANGELOG).txt
```

## 9. Lịch sử phát triển

| Phiên bản | Nội dung cập nhật |
|---|---|
| v1.0.0 | Web Server, WiFi Setup, DHCP/IP tĩnh, System Monitoring, LittleFS, GPIO, RGB LED và OTA |
| v2.0.0 | Tối ưu quản lý Access Point, tự kết nối WiFi và phục hồi khi mất mạng |
| v3.0.0 | Upload file, phát video MP4/WebM, xóa file và mở rộng Flash 16MB |
| v4.0.0 | Thiết kế lại giao diện, chia tab, Light/Dark Mode, kéo thả file và tiến trình upload |
| v4.1.0 | Thêm Gaming Mode với hiệu ứng RGB cầu vồng |
| v5.0.0 | Tích hợp trình phát nhạc MP3 qua MAX98357A, điều khiển phát/dừng và âm lượng |

Chi tiết: [CHANGELOG](7.%20C%C3%81C%20B%E1%BA%A2N%20C%E1%BA%A4P%20NH%E1%BA%ACT%20(CHANGELOG).txt).

## 10. Định hướng phát triển

- Hoàn thiện giao diện quản lý thiết bị.
- Tối ưu hiệu suất truyền file và phát video.
- Mở rộng các chức năng điều khiển phần cứng.
- Bổ sung thêm định dạng âm thanh.
- Cải thiện bảo mật cho Web Server và OTA.
- Mở rộng khả năng giám sát và điều khiển từ xa.

## 11. Tác giả

**GitHub:** [@lehungg16](https://github.com/lehungg16)

**Repository:** [ESP32s3](https://github.com/lehungg16/ESP32s3)

---

<p align="center">
  <b>ESP32-S3 Multi-Function Web Server</b><br/>
  Built with ESP32-S3, Arduino & PlatformIO.
</p>
