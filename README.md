# Robot Mini

Firmware PlatformIO cho robot mini ESP32 gồm hai động cơ DC qua TB6612FNG và tay gắp Servo SG90. Thiết bị phát Wi-Fi nội bộ, phục vụ giao diện Web từ LittleFS và nhận lệnh qua WebSocket JSON.

## Tài liệu

- [Tài liệu hệ thống Robot Mini](docs/KienTrucVaLuongHoatDong.md): kiến trúc, phần cứng, thuật toán, giao thức và vận hành.
- [Hướng dẫn tương tác và tra cứu mã nguồn](docs/HuongDanTuongTacVaMaNguon.md): use case, sơ đồ trình tự và giải thích các hàm.
- [Hướng dẫn cho AI agent](AGENTS.md): ranh giới kiến trúc, quy tắc sửa mã và kiểm tra.

## Biên dịch và nạp

Chạy tại thư mục dự án:

```powershell
pio run -e robot_mini
pio run -e robot_mini --target buildfs
pio run -e robot_mini --target upload --upload-port COMx
pio run -e robot_mini --target uploadfs --upload-port COMx
```

Thay `COMx` bằng cổng nối ESP32. Firmware và LittleFS được nạp riêng; nếu chỉ thay giao diện trong `data/`, chỉ cần build và nạp LittleFS.
