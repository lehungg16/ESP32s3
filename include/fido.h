#pragma once

// Khóa bảo mật U2F (FIDO CTAP1) qua USB HID. Bấm nút BOOT để xác nhận.
void fidoBegin();   // chỉ gọi khi khởi động ở chế độ Security, trước USB.begin()
