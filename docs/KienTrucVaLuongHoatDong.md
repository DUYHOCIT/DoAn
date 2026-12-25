# Tài liệu hệ thống Robot Mini

## 1. Mục đích và phạm vi

Robot Mini là xe hai bánh vi sai dùng ESP32, driver TB6612FNG và tay gắp Servo SG90. Giao diện Web được lưu trong LittleFS trên ESP32; giao diện và firmware trao đổi qua WebSocket JSON nên ứng dụng Android sau này có thể dùng lại cùng giao thức mà không đổi lõi điều khiển.

Tài liệu này mô tả cấu hình và hành vi đang có trong mã nguồn. Đây không phải mô tả cho các tính năng dự kiến nhưng chưa được triển khai.

### Các giới hạn quan trọng

- Không có cảm biến lực ở tay gắp, cảm biến tốc độ bánh, encoder hoặc cảm biến vị trí độc lập. Tốc độ hiển thị là giá trị điều khiển đã ramp, không phải tốc độ đo từ bánh xe.
- Servo được điều khiển theo góc lệnh 0–90°. Firmware không thể xác nhận vật đã được kẹp hay lực kẹp thực tế.
- Dừng khẩn cấp hiện là lệnh qua WebSocket/bàn phím, không phải công tắc E-STOP vật lý độc lập.
- AP, PIN quản trị, PIN điều khiển đang dùng giá trị mẫu trong mã nguồn. Cần thay đổi trước khi vận hành ở nơi không tin cậy.
- Hệ thống dùng HTTP/WS trong mạng nội bộ, không có TLS. Không chuyển tiếp cổng ra Internet; PIN và lệnh không được mã hóa ở tầng ứng dụng.
- Mục tiêu độ trễ thấp trong mạng nội bộ là mục tiêu thiết kế, không phải cam kết trong mọi điều kiện vô tuyến.

## 2. Cấu trúc dự án

```text
RobotESP32/
├── platformio.ini
├── include/
│   └── CauHinhPhanCung.h
├── src/
│   ├── main.cpp
│   ├── mang/
│   │   ├── QuanLyMang.h
│   │   ├── QuanLyMang.cpp
│   │   ├── MayChuWeb.h
│   │   └── MayChuWeb.cpp
│   ├── nghiepVu/
│   │   ├── XuLyGiaoThuc.h
│   │   ├── XuLyGiaoThuc.cpp
│   │   ├── QuanLyPhien.h
│   │   └── QuanLyPhien.cpp
│   ├── luuTru/
│   │   ├── QuanLyLogSd.h
│   │   └── QuanLyLogSd.cpp
│   └── coCau/
│       ├── DieuKhienDongCo.h
│       ├── DieuKhienDongCo.cpp
│       ├── DieuKhienTayGap.h
│       └── DieuKhienTayGap.cpp
├── web/
│   ├── index.html
│   ├── giaoDien.css
│   └── giaoDien.js
├── docs/
│   └── KienTrucVaLuongHoatDong.md
├── README.md
└── .gitignore
```

Thư mục `.pio/` được PlatformIO sinh ra khi biên dịch và bị loại khỏi Git. Hiện tại dự án chưa có thư mục `test/`.

| Tệp hoặc nhóm | Trách nhiệm |
|---|---|
| `platformio.ini` | Khai báo ESP32 Dev Module, Arduino-ESP32, phân vùng, LittleFS và thư viện. |
| `include/CauHinhPhanCung.h` | Chân GPIO, thông số PWM, vùng chết, cấp số, ramp, Servo, Wi-Fi, PIN, giới hạn client và chu kỳ. |
| `src/main.cpp` | Khởi tạo các module đúng thứ tự và điều phối vòng lặp chính. |
| `src/mang/QuanLyMang.*` | Khởi động AP hoặc STA, địa chỉ mạng, mDNS và DNS captive portal. |
| `src/mang/MayChuWeb.*` | HTTP, đọc tệp LittleFS, REST, WebSocket, hàng đợi FreeRTOS và dọn client. |
| `src/nghiepVu/XuLyGiaoThuc.*` | Phân tích/kiểm tra JSON, gọi nghiệp vụ, phát thông báo và telemetry. |
| `src/nghiepVu/QuanLyPhien.*` | Vai trò, xác thực PIN, chủ lái, chiếm/nhận/nhả quyền, watchdog và E-STOP. |
| `src/coCau/DieuKhienDongCo.*` | Trộn ga/lái/xoay, cấp số, cân bằng bánh, ramp, chiều quay và PWM. |
| `src/coCau/DieuKhienTayGap.*` | Điều khiển vận tốc Servo, giới hạn góc và đổi góc thành xung micro giây. |
| `src/luuTru/QuanLyLogSd.*` | Mount microSD, hàng đợi ghi CSV, quản lý phiên và API nhật ký có xác thực Admin. |
| `web/index.html` | Cấu trúc buồng lái, cần điều khiển, trạng thái và hộp thoại nhật ký. |
| `web/giaoDien.css` | Giao diện và bố cục đáp ứng desktop, điện thoại dọc/ngang. |
| `web/giaoDien.js` | Kết nối WebSocket, gửi lệnh, heartbeat, nhận trạng thái, điều khiển cảm ứng/bàn phím và truy vấn nhật ký SD. |

### Cấu hình PlatformIO

Môi trường build là `robot_mini`; nền tảng `espressif32@6.9.0`, framework Arduino-ESP32 Core 2.0.17, bo `esp32dev`. Các thư viện khai báo trong `platformio.ini` gồm ESPAsyncWebServer, AsyncTCP, ArduinoJson và ESP32Servo. LittleFS là filesystem của thiết bị; ESPmDNS, WiFi, DNSServer và các thư viện lõi ESP32 được cung cấp bởi framework.

## 3. Phần cứng và chân kết nối

| Tín hiệu | GPIO | Kết nối |
|---|---:|---|
| `CHAN_AIN1` | 26 | TB6612FNG, chiều động cơ A / bánh trái |
| `CHAN_AIN2` | 27 | TB6612FNG, chiều động cơ A / bánh trái |
| `CHAN_PWMA` | 25 | TB6612FNG, PWM động cơ A / bánh trái |
| `CHAN_BIN1` | 33 | TB6612FNG, chiều động cơ B / bánh phải |
| `CHAN_BIN2` | 14 | TB6612FNG, chiều động cơ B / bánh phải |
| `CHAN_PWMB` | 32 | TB6612FNG, PWM động cơ B / bánh phải |
| `CHAN_SERVO` | 22 | Tín hiệu Servo SG90 |
| `STBY` | Không nối GPIO | Nối cứng lên HIGH (3,3 V) để bật TB6612FNG |

Hai kênh PWM động cơ dùng tần số 20 kHz và độ phân giải 8 bit. Servo dùng Timer PWM riêng ở 50 Hz. Sơ đồ nguồn, dòng định mức và bố trí dây không được cấu hình trong firmware; khi lắp cần chọn nguồn phù hợp với động cơ/Servo và nối chung GND giữa ESP32, driver và nguồn tín hiệu.

## 4. Kiến trúc tổng thể

```mermaid
graph TD
    Web["Giao diện Web<br/>điện thoại hoặc máy tính"]
    Android["Ứng dụng Android<br/>có thể phát triển sau"]
    Wifi["Wi-Fi nội bộ<br/>AP hoặc STA"]
    Dns["DNS captive portal<br/>chỉ ở chế độ AP"]
    Mdns["mDNS<br/>robot.local"]
    Http["HTTP :80<br/>giao diện và REST"]
    Ws["WebSocket /ws<br/>JSON"]
    Mang["QuanLyMang<br/>Wi-Fi, DNS, mDNS"]
    WebServer["MayChuWeb<br/>LittleFS, route, WebSocket"]
    Queue["FreeRTOS Queue<br/>tối đa 12 sự kiện"]
    Protocol["XuLyGiaoThuc<br/>kiểm tra JSON và telemetry"]
    Session["QuanLyPhien<br/>RBAC, watchdog, E-STOP"]
    Motor["DieuKhienDongCo<br/>trộn lệnh, ramp, PWM"]
    Gripper["DieuKhienTayGap<br/>vận tốc và góc Servo"]
    Driver["TB6612FNG<br/>STBY nối 3,3 V"]
    Left["Động cơ A<br/>bánh trái"]
    Right["Động cơ B<br/>bánh phải"]
    Servo["Servo SG90<br/>góc lệnh 0–90°"]

    Web --> Wifi
    Android --> Wifi
    Wifi --> Http
    Wifi --> Ws
    Dns --> Wifi
    Mdns --> Wifi
    Mang --> Wifi
    Mang --> Dns
    Mang --> Mdns
    Http --> WebServer
    Ws --> WebServer
    WebServer --> Queue
    Queue --> Protocol
    Protocol --> Session
    Protocol --> Motor
    Protocol --> Gripper
    Session --> Motor
    Session --> Gripper
    Motor --> Driver
    Driver --> Left
    Driver --> Right
    Gripper --> Servo
    Protocol --> WebServer
```

`MayChuWeb` nhận sự kiện bất đồng bộ từ thư viện WebSocket, kiểm tra khung tin và chép sự kiện vào hàng đợi. `loop()` lấy sự kiện ra xử lý trong ngữ cảnh chính của firmware; callback mạng không trực tiếp điều khiển GPIO. Lệnh đi từ giao thức tới `QuanLyPhien` để kiểm tra quyền rồi mới được chuyển tới cơ cấu. Trạng thái đi theo chiều ngược lại qua `XuLyGiaoThuc` tới các client đã xác thực.

Web UI và Android dùng cùng endpoint, schema JSON, RBAC và quy tắc điều khiển. Lõi ESP32 không cần biết loại giao diện nào đang kết nối.

## 5. Khởi động, vòng lặp và thời gian

### Trình tự khởi động

1. Mở Serial ở 115200 baud và in thông báo tình trạng khởi động.
2. Khởi tạo quản lý phiên, tay gắp và động cơ.
3. Gắn `XuLyGiaoThuc` vào `MayChuWeb`.
4. Khởi tạo Wi-Fi trước máy chủ Web; thứ tự này tránh khởi động AsyncWebServer trước mạng.
5. Mount LittleFS ở chế độ không format tự động, đăng ký route HTTP/WebSocket và bắt đầu máy chủ.
6. Đặt trạng thái sẵn sàng điều khiển dựa trên kết quả khởi tạo Servo, động cơ và hàng đợi Web. Nếu không đủ điều kiện, lệnh lái/gắp bị khóa.

`online` trong REST/telemetry phản ánh cờ khởi tạo hệ thống nói trên; nó không phải phép kiểm tra Internet hay xác nhận điện thoại đang kết nối. LittleFS lỗi sẽ làm các route giao diện trả 503, nhưng mount LittleFS không nằm trong biểu thức `heThongSanSang`.

### Vòng lặp chính

Mỗi vòng lặp gọi `QuanLyMang.capNhat()` và `MayChuWeb.capNhat()` trước. Máy chủ Web xử lý tối đa bốn sự kiện hàng đợi mỗi lượt và dọn client chết. Sau đó `main.cpp` mới đọc `millis()` một lần làm mốc hiện tại, rồi lần lượt cập nhật phiên, động cơ, Servo và giao thức. Việc đọc mốc sau khi xử lý sự kiện giúp tránh dùng thời điểm cũ hơn heartbeat vừa nhận.

| Hoạt động | Chu kỳ hoặc giới hạn |
|---|---:|
| Cập nhật motor và Servo | 20 ms |
| Telemetry WebSocket | 200 ms |
| Heartbeat từ giao diện | 300 ms |
| Giới hạn gửi lệnh điều khiển từ Web UI | Tối thiểu cách nhau khoảng 45 ms; lệnh nhả cần được gửi ngay |
| Watchdog chủ lái | 1500 ms không heartbeat hợp lệ |
| Giữ phiên mất kết nối trước khi giải phóng | 1500 ms sau khi phát hiện |
| Client WebSocket | Tối đa 4 |
| Sự kiện chờ trong hàng đợi Web | 12 |
| Độ dài JSON WebSocket | Tối đa 384 byte |

Các phép đo thời gian chờ trong firmware dùng phép trừ không dấu cho chu kỳ đã trôi qua hoặc chuyển sang hiệu số có dấu ở watchdog, nhờ đó xử lý được `millis()` quay vòng. Watchdog được làm mới bởi `nhip_tim` hợp lệ của chủ lái và cả gói `dieu_khien` hợp lệ của chủ lái.

## 6. Mạng và dịch vụ

### Wi-Fi AP/STA

`UU_TIEN_PHAT_WIFI_AP` hiện là `true`, vì vậy firmware phát AP:

- SSID: `RobotMini_ESP32`
- Mật khẩu mặc định: `12345678`
- IP tĩnh: `192.168.4.1/24`

`QuanLyMang` gọi `WiFi.persistent(false)` và tắt auto-reconnect. Nếu chuyển `UU_TIEN_PHAT_WIFI_AP` thành `false`, cần điền `TEN_WIFI_STA` và `MAT_KHAU_WIFI_STA` trong `CauHinhPhanCung.h`; firmware thử kết nối STA trong 10 giây rồi chuyển sang AP nếu thất bại.

mDNS quảng bá `robot.local` và dịch vụ HTTP TCP cổng 80. Ở AP, `DNSServer` trả truy vấn tên miền về `192.168.4.1`; điện thoại có thể hiện thông báo captive portal tùy hệ điều hành. Nếu không tự bật trang, mở `http://192.168.4.1` hoặc `http://robot.local`.

Các giá trị `cheDoMang` được báo qua telemetry gồm `DANG_KHOI_DONG`, `STA_DANG_KET_NOI`, `STA`, `AP` và `AP_LOI`.

### HTTP và WebSocket

| Đường dẫn | Chức năng |
|---|---|
| `/` và `/index.html` | Phục vụ trang Web từ LittleFS |
| `/giaoDien.css` | Phục vụ stylesheet |
| `/giaoDien.js` | Phục vụ mã giao diện |
| `/api/trang-thai` | Trả JSON trạng thái nhanh |
| `/api/log/thong-tin` | Thông tin thẻ SD; yêu cầu `X-Ma-Pin` Admin |
| `/api/log/phien` | Danh sách phiên/tệp và xóa phiên cũ; yêu cầu `X-Ma-Pin` Admin |
| `/api/log/xem` | Đọc ngược CSV theo cursor; yêu cầu `X-Ma-Pin` Admin |
| `/api/log/tai` | Tải CSV theo khối; yêu cầu `X-Ma-Pin` Admin |
| `/ws` | WebSocket thời gian thực |
| Đường dẫn chưa khai báo | Trả `index.html` để hỗ trợ captive portal |

Nếu LittleFS chưa mount, route tệp giao diện và fallback trả HTTP 503. Máy chủ vẫn đăng ký REST và WebSocket. Khung WebSocket phải là một frame văn bản hoàn chỉnh; frame nhị phân, phân mảnh hoặc dài hơn giới hạn bị từ chối. Khi hàng đợi đầy, client nhận lỗi `hang_xu_ly_day`.

`/api/log/xem` dùng nhóm `su_kien` hoặc `dieu_khien`, mặc định trả 30 dòng/lần (tối đa 50) và hỗ trợ lọc `ip` theo chuỗi con không phân biệt hoa thường.

## 7. Điều khiển cơ cấu

### Động cơ và lái

Gói điều khiển có `ga`, `lai`, `xoay`, `vanTocGap` và `capSo`; các giá trị đầu vào được kiểm tra miền `[-100,100]`, còn `capSo` phải là số nguyên 1, 2 hoặc 3.

Thứ tự ưu tiên trộn tốc độ:

1. **Quay tại chỗ:** nếu `abs(xoay) > 10`:
   - `tocDoTrai = xoay × 0,85`
   - `tocDoPhai = -xoay × 0,85`
   - Lệnh ga/lái không cộng thêm chuyển động bánh trong chu kỳ này.
2. **Lái ô tô:** nếu `abs(xoay) <= 10` và `abs(ga) > 10`:
   - `lai > 0`: bánh trái nhận `ga`, bánh phải nhận `ga × (1 − lai/100)`.
   - `lai < 0`: bánh phải nhận `ga`, bánh trái nhận `ga × (1 − abs(lai)/100)`.
   - `lai = 0`: hai bánh nhận cùng giá trị `ga`.
   - Công thức giữ nguyên dấu của `ga`, áp dụng cho cả tiến và lùi.
3. **Dừng xe:** nếu `abs(xoay) <= 10` và `abs(ga) <= 10`, mục tiêu hai bánh bằng 0, kể cả khi `lai` khác 0. Đánh lái không tự biến thành quay tại chỗ.

Sau khi trộn, firmware nhân tốc độ với hệ số cấp số và hệ số cân bằng từng bánh, rồi giới hạn kết quả `[-100,100]`.

| Cấp số | Hệ số |
|---|---:|
| `SO_1_CHAM` | 45% |
| `SO_2_CHUAN` | 75% |
| `SO_3_NHANH` | 100% |

Ramping chạy mỗi 20 ms, thay đổi tối đa 12 điểm phần trăm mỗi chu kỳ. Giá trị tốc độ khác 0 được ánh xạ tuyến tính sang PWM 75–255 để giảm ì/kêu rè; tốc độ 0 cho PWM 0. `dungNgay()` bỏ qua ramp, đặt hai PWM về 0 và đưa các chân chiều động cơ về LOW.

Hệ số cân bằng mặc định của hai bánh là 1,0; Admin có thể chỉnh trong RAM từ 0,5 đến 1,5. Không có cảm biến tốc độ để hiệu chỉnh vòng kín.

### Tay gắp Servo

Tay gắp không nhận lực; `vanTocGap` chỉ quyết định chiều và tốc độ góc lệnh:

- `vanTocGap > 0`: nhả.
- `vanTocGap < 0`: kẹp.
- `abs(vanTocGap) <= 8`: đặt vận tốc bằng 0, giữ nguyên góc lệnh.
- `DAO_CHIEU_TAY_GAP` đảo dấu để phù hợp hướng lắp Servo.

Mỗi 20 ms, firmware tính:

```text
tyLe = vanTocGap / 100
tocDoGoc = tyLe × abs(tyLe) × 110 độ/giây
buocGoc = tocDoGoc × 0,02 giây
```

Ngay khi vượt vùng chết, độ lớn vận tốc góc tối thiểu là 12 độ/giây. Góc được giới hạn giữa `gocKepAnToan` và `gocMoAnToan`; mặc định là 0°–90°, góc khởi động là 45°. Hàm đổi góc dùng dải xung 500–2400 µs tương ứng 0–180°; với giới hạn cơ khí 0–90° hiện tại, đầu ra thực tế là khoảng 500–1450 µs ở 50 Hz. Nếu đã tới biên mà lệnh tiếp tục đi xa hơn, vận tốc được đặt về 0. Cần hiệu chuẩn theo Servo thực tế trước khi dùng.

Khi dừng, firmware không nhả càng: vận tốc được đặt 0 và xung Servo tiếp tục giữ góc lệnh hiện tại. Do không có phản hồi góc/lực, cần kiểm tra cơ khí và hiệu chuẩn xung cho Servo cụ thể trước khi nâng vật.

## 8. Phiên, phân quyền và an toàn

### Vai trò

| Vai trò | Xác thực | Quyền |
|---|---|---|
| `QUAN_TRI` | PIN quản trị (`5678` mặc định) | Xem, điều khiển khi có quyền, chiếm quyền, E-STOP/mở khóa và chỉnh hệ số/góc RAM. |
| `DIEU_KHIEN` | PIN điều khiển (`1234` mặc định) | Lái và điều khiển tay gắp khi được cấp chủ lái. |
| `XEM` | Không cần PIN | Xem telemetry; không điều khiển cơ cấu. |
| `XEM_CHO_QUYEN` | Được cấp khi chủ lái đã tồn tại | Xem, sau đó gửi `nhan_quyen` khi phiên trống. |

Mỗi WebSocket được nhận diện bằng `idClient`. Tại một thời điểm chỉ có một chủ lái. Nếu `DIEU_KHIEN` xác thực khi đang có chủ, client được xếp `XEM_CHO_QUYEN`. Admin có thể xác thực riêng và dùng `chiem_quyen`; firmware dừng động cơ/Servo trước khi chuyển chủ, thông báo người lái cũ rồi gán quyền cho Admin. Admin đăng nhập trong lúc đã có người lái không tự động chiếm quyền.

Khi chủ lái chủ động gửi `thoat_dieu_khien`, cơ cấu dừng và phiên được giải phóng ngay. Client đang chờ phải gửi `nhan_quyen` để yêu cầu quyền; robot chỉ cấp nếu phiên trống và E-STOP không khóa.

### Watchdog và E-STOP

- Nếu không nhận heartbeat hoặc lệnh điều khiển hợp lệ của chủ lái trong 1500 ms, watchdog đặt trạng thái mất kết nối và dừng động cơ ngay; vận tốc tay gắp về 0, góc hiện tại được giữ.
- Nếu socket chủ lái báo đóng, sự kiện được xử lý ở vòng lặp và cơ cấu dừng ngay, không chờ hết watchdog.
- Sau khi phát hiện mất kết nối, phiên giữ chỗ thêm 1500 ms rồi mới giải phóng. Nếu socket cũ vẫn còn mở và heartbeat đến lại trong khoảng này, cờ mất kết nối được xóa; cơ cấu vẫn đứng cho tới lệnh điều khiển kế tiếp. Mất socket thật không tự khôi phục danh tính cho WebSocket mới.
- E-STOP dừng cơ cấu tức thời và khóa điều khiển thường. Chỉ client Admin đã xác thực, nhập đúng PIN quản trị mới mở khóa. Hết watchdog hoặc có heartbeat không tự mở khóa E-STOP.
- Dừng cơ cấu ở đây là dừng lệnh điện; không có phanh cơ hoặc phản hồi tốc độ để bảo đảm xe hết quán tính tức thời.

`QuanLyPhien` dùng trực tiếp `DieuKhienDongCo` và `DieuKhienTayGap` để dừng an toàn; dự án không có lớp riêng tên `QuanLyAnToan`.

## 9. Giao diện Web

Giao diện được phục vụ nội bộ từ LittleFS, không tải font, thư viện hay tài nguyên CDN. Các thành phần chính:

- Thanh trạng thái mạng, vai trò, chủ lái, Ping, toàn màn hình và E-STOP.
- Thanh Quay tại chỗ riêng; có thể chọn vô lăng tròn hoặc thanh ngang để bẻ lái; hai cần dọc đặt cạnh nhau cho ga và tay gắp.
- Đồng hồ/trạng thái tốc độ hai bánh, PWM, cấp số và minh họa góc tay gắp.
- Hộp thoại Admin để cân bằng bánh và giới hạn góc Servo; cấu hình chỉ tồn tại trong RAM.

Hai kiểu lái cùng điều khiển trường `lai`, không làm thay đổi giao thức với firmware. Vô lăng tính chênh lệch góc con trỏ, xử lý vòng qua ±180° và giới hạn góc hiển thị ±135°; thanh ngang đặt trực tiếp giá trị lái theo vị trí kéo. Nhả thao tác ở một trong hai kiểu đều đưa `lai` về 0. Mỗi trục có thể nhận một `pointerId`; các trục khác có thể được thao tác đồng thời. Cần ga và tay gắp tự giãn theo chiều cao còn lại của màn hình; vô lăng phóng lớn theo vùng hiển thị.

Phím tắt khi không nhập trong ô văn bản:

| Phím | Tác dụng |
|---|---|
| `W` / `S`, hoặc mũi tên lên/xuống | Ga tiến/lùi |
| `A` / `D`, hoặc mũi tên trái/phải | Đánh lái trái/phải |
| `Z` / `C` | Quay tại chỗ trái/phải |
| `Q` / `E` | Nhả/kẹp tay gắp; mặc định 40%, giữ Shift để dùng 100% |
| `1` / `2` / `3` | Chọn cấp số |
| `Space` | Gửi E-STOP nếu nút đang được phép |

Khi cửa sổ mất focus, tab bị ẩn hoặc menu chuột phải được gọi, giao diện đặt toàn bộ trục về 0. `pointerup`, `pointercancel` và mất pointer capture trả riêng cần tương ứng về 0. Khi WebSocket đóng bất thường, UI dừng các giá trị cục bộ và thử kết nối lại sau 2 giây; khi đổi vai trò, UI gửi `thoat_dieu_khien` nếu đang là chủ lái, chờ 80 ms rồi đóng socket. Sau sự kiện đóng, UI mở socket mới sau 120 ms. Mọi socket mới phải xác thực lại, không mặc nhiên kế thừa quyền của socket cũ.

## 10. Đặc tả WebSocket JSON

### Quy tắc

- URL: `ws://<địa-chỉ>/ws`; nếu giao diện được phục vụ bằng HTTPS thì JavaScript chọn `wss://`.
- Mỗi frame là đối tượng JSON UTF-8 có trường `loai`. Firmware từ chối JSON lỗi, gói không phải đối tượng, trường lạ ở từng loại lệnh, sai kiểu và giá trị ngoài phạm vi.
- Tên trường giao thức giữ đúng dạng trong ví dụ (`loai`, `thoiGianGuiMs`, `vanTocGap`, `capSo`); không đổi tên hoặc đổi chữ hoa/thường khi viết Android.
- Tối đa 384 byte mỗi frame JSON; tối đa bốn client; trạng thái được gửi tới client đã xác thực.

### Client gửi lên robot

| `loai` | Trường và điều kiện |
|---|---|
| `xac_thuc` | `vaiTro`: `QUAN_TRI`, `DIEU_KHIEN` hoặc `XEM`; `maPin` bắt buộc đúng với Admin/Operator, không cần cho Viewer. Có thể gửi thêm cặp `thoiGianThucSec` và `muiGioPhut` để đồng bộ thời gian log trong RAM. |
| `dieu_khien` | Bắt buộc `ga`, `lai`, `xoay`, `vanTocGap` trong `[-100,100]`, `capSo` là số nguyên 1–3. Chỉ chủ lái được điều khiển. |
| `nhip_tim` | `thoiGianGuiMs` là số nguyên không âm; heartbeat của chủ lái làm mới watchdog (gói `dieu_khien` hợp lệ của chủ lái cũng làm mới); mọi socket đều nhận `pong`. |
| `dung_khan_cap` | Không có trường khác; chỉ Admin hoặc chủ lái hiện tại, đã xác thực, được gửi. |
| `mo_khoa` | `maPin`; chỉ Admin đang xác thực và PIN chính xác được mở khóa. |
| `chiem_quyen` | Không có trường khác; chỉ Admin. |
| `nhan_quyen` | Không có trường khác; chỉ `XEM_CHO_QUYEN` khi còn hoạt động, chưa có chủ lái và E-STOP không khóa. |
| `thoat_dieu_khien` | Không có trường khác; chỉ chủ lái. |
| `cau_hinh_ram` | Admin; `heSoCanBangTrai`, `heSoCanBangPhai` trong 0,5–1,5; `gocKepAnToan`/`gocMoAnToan` trong 0–90, góc kẹp nhỏ hơn góc mở và góc hiện tại phải nằm trong giới hạn mới. |

Ví dụ xác thực:

```json
{"loai":"xac_thuc","vaiTro":"DIEU_KHIEN","maPin":"1234"}
```

```json
{"loai":"xac_thuc","vaiTro":"QUAN_TRI","maPin":"5678"}
```

```json
{"loai":"xac_thuc","vaiTro":"XEM"}
```

Ví dụ lái ôm cua, gắp và quay tại chỗ:

```json
{"loai":"dieu_khien","ga":65,"lai":-40,"xoay":0,"vanTocGap":-70,"capSo":2}
```

```json
{"loai":"dieu_khien","ga":0,"lai":0,"xoay":55,"vanTocGap":0,"capSo":2}
```

```json
{"loai":"nhip_tim","thoiGianGuiMs":845120}
```

```json
{"loai":"dung_khan_cap"}
```

```json
{"loai":"mo_khoa","maPin":"5678"}
```

```json
{"loai":"cau_hinh_ram","heSoCanBangTrai":1.0,"heSoCanBangPhai":1.0,"gocKepAnToan":0,"gocMoAnToan":90}
```

### Robot trả về

**Kết quả xác thực:**

```json
{"loai":"xac_thuc_ket_qua","thanhCong":true,"vaiTroDuocCap":"DIEU_KHIEN","idClient":"12","idNguoiDangDieuKhien":"12","ma":"duoc_cap_quyen"}
```

`vaiTroDuocCap` có thể là `QUAN_TRI`, `DIEU_KHIEN`, `XEM`, `XEM_CHO_QUYEN` hoặc `CHUA_XAC_THUC`. `idNguoiDangDieuKhien` là chuỗi định danh hoặc `null`. `thanhCong` cho biết gói xác thực có được chấp nhận hay không; `ma` giải thích kết quả.

**Pong và trạng thái định kỳ (mỗi 200 ms):**

```json
{"loai":"pong","thoiGianGuiMs":845120,"thoiGianNhanMs":845123}
```

```json
{"loai":"trang_thai","online":true,"trangThai":"CHO_LENH","cheDoMang":"AP","idNguoiDangDieuKhien":"12","ga":0,"lai":0,"xoay":0,"tocDoTrai":0,"tocDoPhai":0,"pwmTrai":0,"pwmPhai":0,"gocServoHienTai":45.0,"vanTocGap":0,"capSo":2,"msTuNhipTimCuoi":120,"dungKhanCap":false}
```

Client tính RTT bằng thời gian nhận Pong trừ `thoiGianGuiMs`; hai đồng hồ không cần đồng bộ. `tocDoTrai`/`tocDoPhai` là tốc độ lệnh chuẩn hóa sau trộn và ramp, có dấu; PWM là giá trị đầu ra 0–255. Không có tốc độ bánh đo thực.

**Thông báo, lỗi và kết quả cấu hình:**

```json
{"loai":"thong_bao","ma":"mat_quyen_dieu_khien","thongDiep":"Quyền điều khiển đã được Admin tiếp quản."}
```

```json
{"loai":"loi","ma":"khong_co_quyen_dieu_khien","thongDiep":"Client này không có quyền điều khiển."}
```

```json
{"loai":"cau_hinh_ram_ket_qua","thanhCong":true,"heSoCanBangTrai":1.0,"heSoCanBangPhai":1.0,"gocKepAnToan":0,"gocMoAnToan":90}
```

Các mã thường gặp gồm `json_khong_hop_le`, `thieu_truong`, `gia_tri_khong_hop_le`, `gia_tri_ngoai_pham_vi`, `sai_ma_pin`, `vai_tro_khong_hop_le`, `chi_toi_da_bon_client`, `dang_co_nguoi_dieu_khien`, `chua_xac_thuc`, `khong_co_quyen_dieu_khien`, `khong_co_quyen_quan_tri`, `e_stop_dang_khoa`, `he_thong_chua_san_sang`, `hang_xu_ly_day` và `loai_lenh_khong_ho_tro`.

### REST trạng thái nhanh

`GET /api/trang-thai` không yêu cầu xác thực và trả cùng snapshot trạng thái gần nhất nhưng không có trường `loai`; mọi client trong mạng có thể đọc trạng thái. Ví dụ:

```json
{"online":true,"trangThai":"CHO_LENH","cheDoMang":"AP","idNguoiDangDieuKhien":null,"ga":0,"lai":0,"xoay":0,"tocDoTrai":0,"tocDoPhai":0,"pwmTrai":0,"pwmPhai":0,"gocServoHienTai":45.0,"vanTocGap":0,"capSo":2,"msTuNhipTimCuoi":0,"dungKhanCap":false}
```

Khi `XuLyGiaoThuc` chưa sẵn sàng, snapshot khởi tạo là `online:false`, `trangThai:"KHOI_DONG"`, `cheDoMang:"DANG_KHOI_DONG"` và chủ lái `null`. REST là phép kiểm tra trạng thái; không cấp quyền và không thay thế WebSocket.

## 11. Sơ đồ luồng các tình huống chính

### A. Kết nối, xác thực, điều khiển và Ping/Pong

```mermaid
sequenceDiagram
    participant C as Web UI hoặc ứng dụng Android
    participant W as Wi-Fi AP/STA
    participant H as MayChuWeb
    participant Q as Hàng đợi sự kiện
    participant X as XuLyGiaoThuc và QuanLyPhien
    participant M as Động cơ và tay gắp

    C->>W: Kết nối mạng nội bộ
    C->>H: GET / hoặc GET /api/trang-thai
    C->>H: Mở WebSocket /ws
    C->>H: xac_thuc
    H->>Q: Xếp frame WebSocket hợp lệ
    Q->>X: Lấy sự kiện trong loop()
    X-->>C: xac_thuc_ket_qua và chủ lái hiện tại
    loop Khoảng 300 ms
        C->>H: nhip_tim với thoiGianGuiMs
        H->>Q: Đưa heartbeat vào hàng đợi
        Q->>X: Chủ lái cập nhật mốc watchdog
        X-->>C: pong giữ lại thoiGianGuiMs
    end
    C->>H: dieu_khien gồm ga, lai, xoay, vanTocGap, capSo
    H->>Q: Kiểm tra frame và giới hạn độ dài
    Q->>X: Kiểm tra JSON, vai trò, quyền và phạm vi
    X->>M: Đặt mục tiêu động cơ và vận tốc tay gắp
    M-->>X: Cập nhật trạng thái theo chu kỳ 20 ms
    X-->>C: trang_thai theo chu kỳ 200 ms
```

### B. Hai người truy cập, Admin chiếm quyền

```mermaid
sequenceDiagram
    participant O as Client 1: DIEU_KHIEN
    participant V as Client 2: DIEU_KHIEN
    participant A as Client 3: QUAN_TRI
    participant P as QuanLyPhien
    participant M as Động cơ và Servo

    O->>P: xac_thuc DIEU_KHIEN đúng PIN
    P-->>O: xac_thuc_ket_qua, quyền lái được cấp
    V->>P: xac_thuc DIEU_KHIEN đúng PIN
    P-->>V: xac_thuc_ket_qua với vaiTroDuocCap XEM_CHO_QUYEN
    A->>P: xac_thuc QUAN_TRI đúng PIN
    P-->>A: Xác thực Admin; chủ lái vẫn là O
    A->>P: chiem_quyen
    P->>M: Dừng cơ cấu ngay
    P-->>O: thong_bao mat_quyen_dieu_khien
    P-->>A: thong_bao da_chiem_quyen
    P->>P: Gán chủ lái duy nhất sang A
    O->>P: dieu_khien
    P-->>O: loi khong_co_quyen_dieu_khien
```

### C. Mất Wi-Fi khi đang lái và kéo tay gắp

```mermaid
sequenceDiagram
    participant C as Client đang điều khiển
    participant H as MayChuWeb
    participant P as QuanLyPhien
    participant M as Động cơ và Servo

    loop Khi kết nối bình thường
        C->>H: nhip_tim mỗi 300 ms
        C->>H: dieu_khien với ga và vanTocGap khác 0
        H->>P: Xử lý sự kiện ở loop()
        P->>M: Động cơ chạy ramp; Servo tiến theo góc lệnh
    end
    Note over C,H: Mất Wi-Fi hoặc đường truyền
    alt Socket đóng được thông báo
        H->>P: Sự kiện NgatKetNoi
        P->>M: PWM về 0, vận tốc Servo về 0 ngay
    else Socket còn mở nhưng heartbeat không tới
        P->>P: Watchdog hết hạn sau 1500 ms
        P->>M: PWM về 0, vận tốc Servo về 0 ngay
    end
    Note over M: Giữ nguyên góc Servo cuối; không có phản hồi lực
    P->>P: Chờ thêm 1500 ms trước khi giải phóng phiên
    Note over P,C: Client đã mất socket phải xác thực lại; client khác có thể nhận thông báo phiên trống
```

## 12. Trạng thái robot

Các trạng thái dưới đây là nhãn telemetry được tính từ tình trạng phiên và cơ cấu; firmware không lưu một enum trạng thái máy riêng. Thứ tự ưu tiên khi tính là E-STOP, mất kết nối chủ lái, đang chuyển động, rồi chờ lệnh.

```mermaid
stateDiagram-v2
    [*] --> KHOI_DONG
    KHOI_DONG: Đang khởi tạo; online=false nếu chưa sẵn sàng
    KHOI_DONG --> CHO_LENH: Khởi tạo đủ điều kiện và phát telemetry
    KHOI_DONG --> KHOI_DONG: Cơ cấu hoặc hàng đợi Web khởi tạo lỗi
    CHO_LENH: Không có tốc độ bánh hoặc chuyển động Servo
    CHO_LENH --> DANG_HOAT_DONG: Có tốc độ bánh hoặc vanTocGap khác 0
    DANG_HOAT_DONG: Cập nhật cơ cấu mỗi 20 ms
    DANG_HOAT_DONG --> CHO_LENH: Nhả lệnh hoặc cơ cấu dừng
    CHO_LENH --> MAT_KET_NOI: Chủ lái đóng socket hoặc watchdog hết hạn
    DANG_HOAT_DONG --> MAT_KET_NOI: Chủ lái mất kết nối
    MAT_KET_NOI: Dừng động cơ, đóng băng góc lệnh tay gắp
    MAT_KET_NOI --> CHO_LENH: Heartbeat phục hồi hoặc phiên được giải phóng
    CHO_LENH --> DUNG_KHAN_CAP: Chủ lái/Admin gửi E-STOP hợp lệ
    DANG_HOAT_DONG --> DUNG_KHAN_CAP: Chủ lái/Admin gửi E-STOP hợp lệ
    MAT_KET_NOI --> DUNG_KHAN_CAP: E-STOP vẫn có ưu tiên cao hơn
    DUNG_KHAN_CAP: Cơ cấu dừng và lệnh chuyển động bị khóa
    DUNG_KHAN_CAP --> CHO_LENH: Admin mở khóa bằng PIN, phiên còn hợp lệ
    DUNG_KHAN_CAP --> MAT_KET_NOI: Admin mở khóa nhưng phiên vẫn mất kết nối
```

Nếu khởi tạo không thành công, cờ `online` vẫn false và lệnh điều khiển bị từ chối; do telemetry định kỳ bị khóa khi hệ thống chưa sẵn sàng, trạng thái REST ban đầu có thể tiếp tục là `KHOI_DONG`. Nếu E-STOP đang khóa, trạng thái `DUNG_KHAN_CAP` được ưu tiên kể cả khi phiên lái mất kết nối.

## 13. Bộ nhớ, nhật ký và cấu hình

- Nhật ký CSV được ghi vào thẻ microSD trong `/robot_logs_v2/`; firmware không ghi dữ liệu vận hành xuống Flash, EEPROM, Preferences hoặc LittleFS.
- LittleFS chỉ chứa và phục vụ `index.html`, `giaoDien.css`, `giaoDien.js`; firmware mount với `LittleFS.begin(false)` nên không tự format khi lỗi.
- `WiFi.persistent(false)` ngăn lưu cấu hình Wi-Fi qua NVS. PIN, cân bằng bánh, giới hạn góc và trạng thái phiên nằm trong mã cấu hình hoặc RAM.
- Tham số Admin thay đổi qua `cau_hinh_ram` chỉ tồn tại tới khi khởi động lại.
- `QuanLyLogSd` dùng hàng đợi RAM và task ghi riêng trên Core 1. Log được gộp thành hai file `su_kien_*.csv` và `dieu_khien_*.csv`; mỗi lô mở một file cho từng nhóm, không mở/đóng theo từng dòng. Kiểm tra/dọn dẹp dung lượng chỉ chạy lúc mount và chu kỳ 5 phút; đường ghi lô không gọi lại các phép quét/dọn dẹp chậm. Trạng thái SD dùng spinlock riêng để `loop()` đọc tức thì mà không khóa chờ ghi SPI. Lỗi SD không ảnh hưởng cờ sẵn sàng cơ cấu; API đọc, tải và xóa log yêu cầu PIN Admin qua `X-Ma-Pin`.
- Serial báo trạng thái mount/self-test SD lúc khởi động; nhật ký sự kiện được ghi thành CSV trên thẻ, không ghi vào Flash.

## 14. Biên dịch và nạp

Chạy các lệnh từ thư mục gốc dự án:

```powershell
pio run -e robot_mini
pio run -e robot_mini --target buildfs
```

Nạp firmware và filesystem là hai thao tác riêng:

```powershell
pio run -e robot_mini --target upload --upload-port COMx
pio run -e robot_mini --target uploadfs --upload-port COMx
```

Thay `COMx` bằng cổng nối ESP32. Khi chỉ thay HTML/CSS/JavaScript, cần build và nạp lại LittleFS (`buildfs`, `uploadfs`); không cần nạp firmware trừ khi mã C++ hoặc cấu hình firmware thay đổi. Sau khi nạp, kết nối Wi-Fi `RobotMini_ESP32` và mở `http://192.168.4.1`.
