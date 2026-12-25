# Tài Liệu Toàn Tập: Hệ Thống Robot Mini ESP32

Tài liệu này giải thích chi tiết cách hoạt động của toàn bộ hệ thống **Robot Mini điều khiển qua Wi-Fi**, từ phần cứng ESP32, kiến trúc phần mềm (Firmware C++), giao thức truyền tin (WebSocket/JSON) cho đến giao diện điều khiển trên trình duyệt (Frontend HTML/JS).

---

## 1. Tổng Quan Kiến Trúc Hệ Thống

Hệ thống được chia thành **2 phía** giao tiếp với nhau qua mạng Wi-Fi nội bộ (không cần Internet):
1. **Phía Robot (Firmware ESP32 - C++/Arduino):** Phát Wi-Fi (hoặc kết nối Wi-Fi có sẵn), chạy máy chủ Web để cung cấp giao diện, nhận lệnh JSON qua WebSocket, kiểm tra quyền/an toàn và xuất tín hiệu điện (PWM/Digital) ra động cơ và tay gắp.
2. **Phía Người Dùng (Frontend - `index.html` & `giaoDien.js`):** Chạy trên trình duyệt điện thoại/máy tính, hiển thị buồng lái, thu nhận thao tác cảm ứng/bàn phím, gửi lệnh điều khiển và vẽ lại đồng hồ tốc độ/tay gắp theo thời gian thực.

### Sơ đồ kiến trúc tổng thể

```text
+-------------------------------------------------------------------+
|                     TRÌNH DUYỆT (index.html / giaoDien.js)        |
|  [Cảm ứng / Phím] ---> [Throttle 45ms] ---> [WebSocket Client]    |
|  [Đồng hồ / HUD]  <--- [Cập nhật UI]   <--- [Nhận JSON / Pong]    |
+-------------------------------------------------------------------+
                                 ^  |
                    HTTP (Port 80)  |  WebSocket (/ws) - JSON
                                 |  v
+-------------------------------------------------------------------+
|                         ESP32 FIRMWARE                            |
|                                                                   |
|  [QuanLyMang] : Wi-Fi (AP/STA) + DNS Captive Portal + mDNS        |
|                                                                   |
|  [MayChuWeb]  : AsyncWebServer (LittleFS) + AsyncWebSocket        |
|       | (Core khác / Async Task)                                  |
|       +---> Đẩy vào Hàng đợi FreeRTOS (hangSuKienWeb - 12 phần tử)|
|       |                                                           |
|       v (Vòng lặp loop() chính lấy ra tối đa 4 sự kiện/lần)       |
|  [XuLyGiaoThuc] : Giải mã JSON, kiểm tra hợp lệ, phát trạng thái  |
|       |                                                           |
|       +---> [QuanLyPhien] : Phân quyền, PIN, Watchdog, E-Stop     |
|       |                                                           |
|       +---> [DieuKhienDongCo] : Trộn lái, Ramp mượt, xuất PWM     |
|       |                                                           |
|       +---> [DieuKhienTayGap] : Vận tốc phi tuyến, xuất xung Servo|
+-------------------------------------------------------------------+
                                 |
                                 v
                  [Phần cứng: 2 Động cơ DC + 1 Servo]
```

---

## 2. Cấu Hình Phần Cứng & Hằng Số (`CauHinhPhanCung.h`)

File này là "bảng thông số gốc" quyết định toàn bộ chân cắm và giới hạn vật lý của robot.

### 2.1. Sơ đồ chân GPIO & Timer PWM
ESP32 dùng bộ tạo xung phần cứng (LEDC) và chia tách Timer để động cơ và Servo không xung đột nhau:
* **Động cơ Trái (Kênh A):** Chiều quay `AIN1 = 26`, `AIN2 = 27`; Xung tốc độ `PWMA = 25` (Kênh PWM 2, **Timer 1**).
* **Động cơ Phải (Kênh B):** Chiều quay `BIN1 = 33`, `BIN2 = 14`; Xung tốc độ `PWMB = 32` (Kênh PWM 3, **Timer 1**).
* **Tay gắp (Servo):** Chân tín hiệu `CHAN_SERVO = 22` (**Timer 0**, tần số $50\text{ Hz}$, xung từ $500\text{ }\mu\text{s}$ đến $2400\text{ }\mu\text{s}$).
* **Tần số PWM động cơ:** $20000\text{ Hz}$ ($20\text{ kHz}$ - trên ngưỡng nghe của tai người để động cơ không bị rít), độ phân giải 8-bit (giá trị từ $0$ đến $255$).

### 2.2. Các hằng số thời gian & giới hạn hệ thống
| Hằng số | Giá trị | Ý nghĩa |
| :--- | :--- | :--- |
| `CHU_KY_DIEU_KHIEN_MS` | $20\text{ ms}$ | Tần số cập nhật động cơ & tay gắp ($50\text{ Hz}$). |
| `CHU_KY_TRANG_THAI_MS` | $200\text{ ms}$ | Cứ $200\text{ ms}$ robot gửi 1 gói trạng thái về tất cả client ($5\text{ Hz}$). |
| `CHU_KY_NHIP_TIM_MS` | $300\text{ ms}$ | Client gửi gói `nhip_tim` mỗi $300\text{ ms}$. |
| `THOI_GIAN_WATCHDOG_MS` | $1500\text{ ms}$ | Nếu quá $1.5\text{ s}$ không có nhịp tim từ chủ lái $\rightarrow$ **Dừng cơ cấu ngay**. |
| `THOI_GIAN_GIAI_PHONG_PHIEN_MS` | $1500\text{ ms}$ | Sau khi mất kết nối thêm $1.5\text{ s}$ $\rightarrow$ **Thu hồi quyền lái** để người khác nhận. |
| `TOI_DA_CLIENT_WEBSOCKET` | $4$ | Tối đa 4 thiết bị kết nối cùng lúc. |
| `DO_DAI_JSON_TOI_DA` | $384\text{ bytes}$ | Chống tràn bộ nhớ khi nhận gói tin lạ quá lớn. |

### 2.3. Thông tin mạng & Bảo mật mặc định
* **Chế độ ưu tiên:** `UU_TIEN_PHAT_WIFI_AP = true` (mặc định tự phát Wi-Fi).
* **Wi-Fi AP:** Tên `RobotMini_ESP32` / Mật khẩu `12345678` (IP cố định `192.168.4.1`).
* **Mã PIN:** Quản trị (`QUAN_TRI`) là `5678`; Điều khiển (`DIEU_KHIEN`) là `1234`.

---

## 3. Vòng Đời Chương Trình (`main.cpp`)

`main.cpp` là nhạc trưởng kết nối tất cả các đối tượng lại với nhau bằng kỹ thuật **Dependency Injection** (truyền tham chiếu đối tượng này vào hàm khởi tạo của đối tượng khác).

### 3.1. Giai đoạn `setup()` (Chạy 1 lần khi bật nguồn)
1. Bật cổng Serial (`115200` baud) để in log chẩn đoán.
2. `quanLyPhien.khoiTao()`: Xóa sạch danh sách client, reset trạng thái phiên.
3. `dieuKhienTayGap.khoiTao()` và `dieuKhienDongCo.khoiTao()`: Cấu hình chân GPIO, cấp phát Timer PWM, đưa tay gắp về góc khởi động $45^\circ$ và dừng động cơ.
4. `mayChuWeb.datBoXuLy(xuLyGiaoThuc)`: Gắn bộ xử lý giao thức vào máy chủ Web.
5. `quanLyMang.khoiTao()`: Khởi động Wi-Fi (AP hoặc STA).
6. `mayChuWeb.khoiTao()`: Mount hệ thống tệp `LittleFS` (chứa HTML/CSS/JS), tạo hàng đợi FreeRTOS, bật WebServer port 80 và WebSocket `/ws`.
7. **Kiểm tra an toàn khởi động:** `heThongSanSang = tayGapSanSang && dongCoSanSang && mayChuSanSang`. Nếu bất kỳ phần nào lỗi, `xuLyGiaoThuc.khoiTao(false)` sẽ **khóa toàn bộ lệnh điều khiển** để đảm bảo an toàn.

### 3.2. Giai đoạn `loop()` (Chạy liên tục không nghỉ)
Hệ thống sử dụng thiết kế **Non-blocking** (không dùng `delay()`), mọi tác vụ đều kiểm tra thời gian bằng `millis()`:
1. `quanLyMang.capNhat()`: Kiểm tra kết nối Wi-Fi và xử lý yêu cầu DNS Captive Portal.
2. `mayChuWeb.capNhat()`: Rút sự kiện từ hàng đợi FreeRTOS chuyển cho `XuLyGiaoThuc` và dọn dẹp các client WebSocket bị treo.
3. `quanLyPhien.capNhat(thoiGianHienTai)`: Kiểm tra Watchdog ($1500\text{ ms}$) và giải phóng phiên ($1500\text{ ms}$).
4. `dieuKhienDongCo.capNhat(thoiGianHienTai)`: Mỗi $20\text{ ms}$, tính toán làm mượt tốc độ (Ramp) và xuất PWM ra 2 bánh.
5. `dieuKhienTayGap.capNhat(thoiGianHienTai)`: Mỗi $20\text{ ms}$, cập nhật góc Servo mới dựa trên vận tốc gắp.
6. `xuLyGiaoThuc.capNhat(...)`: Phát thông báo nếu phiên vừa trống và gửi gói `trang_thai` định kỳ mỗi $200\text{ ms}$.

---

## 4. Phân Tích Chi Tiết Từng Module & Hàm

### 4.1. Quản Lý Mạng (`QuanLyMang.cpp`)
* **`khoiTao()`**:
  * Nếu `UU_TIEN_PHAT_WIFI_AP` là `true`: Gọi ngay `batDiemTruyCap()`.
  * Nếu `false`: Kết nối vào Wi-Fi router (`STA`). Nếu sau $10\text{ giây}$ (`10000 ms`) không kết nối được, hàm `capNhatTrangThaiWifi()` sẽ tự động ngắt STA và chuyển sang phát Wi-Fi AP dự phòng.
* **`batDiemTruyCap()`**:
  * Cấu hình IP tĩnh `192.168.4.1`, phát Wi-Fi `RobotMini_ESP32`.
  * Bật **DNS Captive Portal** (`mayChuDns.start(53, "*", diaChiIp)`): Mọi tên miền người dùng gõ trên điện thoại đều bị trỏ về `192.168.4.1` để tự động hiện trang điều khiển.
  * Bật **mDNS** (`batMdns()`): Cho phép truy cập bằng địa chỉ `http://robot.local`.

### 4.2. Máy Chủ Web & Cầu Nối Đa Luồng (`MayChuWeb.cpp`)
Thư viện `ESPAsyncWebServer` chạy trên một luồng (Task) nền riêng của ESP32, còn `loop()` chạy trên luồng chính. Nếu gọi thẳng logic điều khiển động cơ từ callback của WebSocket sẽ dễ gây xung đột dữ liệu (Race Condition) hoặc Watchdog Reset.

**Giải pháp của hệ thống: Hàng đợi FreeRTOS (`hangSuKienWeb`)**
1. **Nhận sự kiện (`xuLySuKienWebSocket`)**:
   * Khi có client kết nối (`WS_EVT_CONNECT`): Nếu vượt quá 4 client $\rightarrow$ đóng kết nối ngay (`close(1008)`).
   * Khi ngắt kết nối (`WS_EVT_DISCONNECT`): Đóng gói sự kiện `NgatKetNoi` đẩy vào cuối hàng đợi `xQueueSendToBack`.
   * Khi có dữ liệu (`WS_EVT_DATA`): Kiểm tra nghiêm ngặt phải là khung văn bản hoàn chỉnh (`WS_TEXT`, `final`, không phân mảnh) và độ dài $\le 384\text{ bytes}$. Sau đó copy chuỗi JSON vào `SuKienWeb` và đẩy vào hàng đợi. Nếu hàng đợi đầy (quá 12 gói chưa kịp xử lý), trả về lỗi `hang_xu_ly_day`.
2. **Xử lý sự kiện (`xuLyHangSuKien`)**:
   * Được gọi trong `loop()` chính. Mỗi vòng `loop()` rút ra **tối đa 4 sự kiện** (`soSuKien < 4`) để không làm chậm chu kỳ điều khiển động cơ $20\text{ ms}$, rồi chuyển cho `boXuLy->xuLyGoi()` hoặc `boXuLy->xuLyNgatKetNoi()`.
3. **Phục vụ giao diện & REST API**:
   * Các đường dẫn `/`, `/index.html`, `/giaoDien.css`, `/giaoDien.js` được đọc trực tiếp từ bộ nhớ flash `LittleFS`.
   * Đường dẫn `/api/trang-thai`: Trả về chuỗi JSON trạng thái hiện tại.
   * `onNotFound`: Trả về `/index.html` (hỗ trợ Captive Portal chuyển hướng mượt mà).

### 4.3. Quản Lý Phiên & Phân Quyền (`QuanLyPhien.cpp`)
Module này đóng vai trò là "cảnh sát giao thông", đảm bảo tại một thời điểm **chỉ có duy nhất 1 người (Chủ lái)** được điều khiển robot.

* **Các vai trò (`VaiTro`)**:
  * `ChuaXacThuc`: Mới kết nối WebSocket, chưa gửi gói `xac_thuc`.
  * `Xem`: Chỉ xem thông số, không cần PIN.
  * `XemChoQuyen`: Đăng nhập bằng vai trò `DIEU_KHIEN` (đúng PIN) nhưng đã có người khác đang lái $\rightarrow$ tự động xếp vào trạng thái chờ.
  * `DieuKhien`: Đang giữ quyền lái.
  * `QuanTri` (Admin): Có toàn quyền (điều khiển, chiếm quyền, mở khóa E-Stop, chỉnh cấu hình RAM).
* **Các hàm nghiệp vụ chính**:
  * `xacThuc(...)`: Kiểm tra PIN, cấp slot trong mảng `cacClient[4]`. Nếu chưa có chủ lái và vai trò là `DIEU_KHIEN`/`QUAN_TRI` $\rightarrow$ cấp quyền chủ lái ngay (`coChuLai = true`).
  * `coQuyenDieuKhien(idClient)`: Chỉ trả về `true` khi hội đủ 5 điều kiện: đang có chủ lái, đúng ID chủ lái, không bị mất kết nối, không bị khóa E-Stop, và client đang hoạt động.
  * `capNhat(thoiGianHienTai)` (**Cơ chế Watchdog 2 tầng**):
    * **Tầng 1 ($1500\text{ ms}$):** Nếu quá $1.5\text{ s}$ không nhận được `nhip_tim` (hoặc lệnh `dieu_khien`) từ chủ lái $\rightarrow$ đặt cờ `chuLaiMatKetNoi = true` và gọi `dungCoCau()` (dừng động cơ + dừng tay gắp ngay lập tức).
    * **Tầng 2 (thêm $1500\text{ ms}$):** Nếu sau khi mất kết nối thêm $1.5\text{ s}$ chủ lái vẫn không hồi âm $\rightarrow$ gọi `giaiPhongChuLai()`, hạ quyền chủ cũ xuống `Xem` (hoặc xóa slot nếu đã ngắt socket) và bật cờ `coSuKienPhienDaTrong = true` để báo cho người đang chờ (`XemChoQuyen`) biết.
  * `chiemQuyen(...)`: Chỉ Admin được gọi. Lập tức gọi `dungCoCau()`, hạ quyền chủ cũ xuống `Xem`, và chuyển quyền chủ lái sang Admin.
  * `yeuCauDungKhanCap(...)`: Chủ lái hoặc Admin đều có thể bấm. Khóa cứng `dungKhanCapDangKhoa = true` và gọi `dungCoCau()`.
  * `moKhoaDungKhanCap(...)`: **Chỉ Admin kèm mã PIN Admin đúng** mới mở khóa được.

### 4.4. Xử Lý Giao Thức (`XuLyGiaoThuc.cpp`)
Đây là nơi dịch JSON thành hành động và đóng gói trạng thái thành JSON.

* **Kiểm tra dữ liệu cực kỳ chặt chẽ**:
  * Hàm `chiCoTruong(...)`: Từ chối mọi gói JSON có chứa trường lạ không nằm trong danh sách cho phép.
  * Hàm `docSoNguyen(...)` và `docSoThuc(...)`: Kiểm tra kiểu dữ liệu, kiểm tra `isfinite()` (chống `NaN`/`Infinity`) và ép kiểm tra phạm vi (ví dụ `ga, lai, xoay, vanTocGap` phải từ $-100$ đến $100$; `capSo` phải là số nguyên $1, 2, 3$).
* **Cập nhật trạng thái & An toàn đa luồng (`phatTrangThai` & `taoJsonTrangThaiRest`)**:
  * Cứ mỗi $200\text{ ms}$, `phatTrangThai()` tạo chuỗi JSON trạng thái mới và gửi cho tất cả client đã xác thực.
  * Đồng thời, nó copy chuỗi JSON này vào biến đệm `trangThaiDaDongBo`. Vì biến này có thể bị đọc cùng lúc bởi luồng AsyncWebServer khi có người gọi HTTP `GET /api/trang-thai`, hệ thống dùng khóa nguyên tử FreeRTOS: `portENTER_CRITICAL(&khoaTrangThai)` và `portEXIT_CRITICAL(&khoaTrangThai)` để tránh đọc phải dữ liệu rách (corrupted).

### 4.5. Điều Khiển Động Cơ (`DieuKhienDongCo.cpp`)
Chịu trách nhiệm biến các con số trừu tượng (`ga`, `lai`, `xoay`, `capSo`) thành điện áp PWM thực tế.

#### 1. Thuật toán trộn kênh lái (`datLenh`)
Tất cả đầu vào đều nằm trong đoạn $[-100, 100]$. Có vùng chết (deadzone) `VUNG_CHET = 10` để tránh nhiễu khi tay người dùng chạm nhẹ.
* **Ưu tiên 1: Xoay tại chỗ** (khi $|xoay| > 10$):
  Hai bánh quay ngược chiều nhau với hệ số `HE_SO_XOAY_TAI_CHO` ($0.85$):
  $$v_{\text{trái}} = \text{xoay} \times 0.85, \quad v_{\text{phải}} = -\text{xoay} \times 0.85$$
* **Ưu tiên 2: Chạy tiến/lùi kết hợp đánh lái** (khi $|ga| > 10$):
  * Đi thẳng ($lai = 0$): $v_{\text{trái}} = v_{\text{phải}} = \text{ga}$.
  * Rẽ phải ($lai > 0$): Bánh trái giữ nguyên tốc độ `ga`, bánh phải giảm tốc tỷ lệ theo góc lái:
    $$v_{\text{trái}} = \text{ga}, \quad v_{\text{phải}} = \text{ga} \times \left(1 - \frac{\text{lai}}{100}\right)$$
  * Rẽ trái ($lai < 0$): Bánh phải giữ nguyên tốc độ `ga`, bánh trái giảm tốc:
    $$v_{\text{phải}} = \text{ga}, \quad v_{\text{trái}} = \text{ga} \times \left(1 - \frac{|\text{lai}|}{100}\right)$$
  *(Lưu ý thiết kế: Khi `ga` nằm trong vùng chết, đánh lái `lai` sẽ không làm xe chạy).*
* **Nhân hệ số Cấp số & Cân bằng bánh xe**:
  * Cấp số 1: $0.45$, Cấp số 2: $0.75$, Cấp số 3: $1.00$.
  * Tốc độ mục tiêu:
    $$v_{\text{mục tiêu}} = \text{constrain}(v \times k_{\text{cấp số}} \times k_{\text{cân bằng}}, -100, 100)$$

#### 2. Làm mượt tốc độ - Ramp (`lamMuot` trong `capNhat`)
Để tránh giật cục làm hỏng bánh răng hoặc sụt áp nguồn ESP32, mỗi chu kỳ $20\text{ ms}$, tốc độ hiện tại chỉ được phép thay đổi tối đa `BUOC_TOC_DO_RAMP_MOI_CHU_KY = 12` đơn vị tiến về tốc độ mục tiêu. (Từ $0$ lên $100\%$ mất khoảng $\approx 180\text{ ms}$).

#### 3. Ánh xạ sang phần cứng (`capNhatMotDongCo`)
* Nếu $|v| < 0.5$: Tắt cả 2 chân chiều (`LOW`, `LOW`), PWM = 0 (thả trôi/dừng).
* Nếu $v > 0$: Chân 1 `HIGH`, Chân 2 `LOW` (quay thuận). Ngược lại là quay nghịch.
* **Ánh xạ PWM có bù ma sát tĩnh:** Động cơ DC thường không quay được nếu PWM quá nhỏ. Hệ thống ánh xạ $|v| \in (0, 100]$ vào khoảng $[75, 255]$:
  $$\text{PWM} = 75 + (255 - 75) \times \frac{|v|}{100}$$

### 4.6. Điều Khiển Tay Gắp (`DieuKhienTayGap.cpp`)
Tay gắp không điều khiển trực tiếp theo góc mà điều khiển theo **vận tốc vô cấp** (kéo cần nhẹ thì gắp chậm, kéo mạnh thì gắp nhanh, thả tay là dừng giữ nguyên góc).

* **Đường cong vận tốc phi tuyến bậc 2 (`capNhat`)**:
  Khi `vanTocGap` $\neq 0$ (ngoài vùng chết $\pm 8$), đặt $t = \frac{\text{vanTocGap}}{100} \in [-1, 1]$:
  $$\omega = t \cdot |t| \cdot \omega_{\max} \quad (\text{với } \omega_{\max} = 110^\circ/\text{s})$$
  *Tác dụng của $t \cdot |t|$:* Ở vùng kéo nhẹ, độ phân giải rất mịn giúp kẹp đồ dễ vỡ chính xác; ở vùng kéo hết cỡ vẫn đạt tốc độ tối đa. Nếu $|\omega| < 12^\circ/\text{s}$ thì ép tối thiểu là $12^\circ/\text{s}$.
* **Cập nhật góc mỗi $20\text{ ms}$ ($0.02\text{ s}$)**:
  $$\theta_{\text{mới}} = \text{constrain}(\theta_{\text{cũ}} + \omega \times 0.02, \ \theta_{\text{kẹp}}, \ \theta_{\text{mở}})$$
  Nếu chạm giới hạn kẹp/mở, tự động đặt `vanTocGap = 0`.
* **Đổi góc sang độ rộng xung Servo (`doiGocSangXung`)**:
  $$\text{Xung (\mu s)} = 500 + \frac{\theta}{180} \times (2400 - 500)$$

---

## 5. Giao Thức Truyền Tin (WebSocket JSON)

Mọi giao tiếp thời gian thực đi qua endpoint `ws://<IP>/ws`.

### 5.1. Gói tin từ Client $\rightarrow$ Robot
| `loai` | Các trường dữ liệu | Chức năng & Điều kiện |
| :--- | :--- | :--- |
| `xac_thuc` | `vaiTro` (`"QUAN_TRI"`, `"DIEU_KHIEN"`, `"XEM"`), `maPin` (tùy chọn) | Đăng nhập phiên. Bắt buộc gửi đầu tiên. |
| `nhip_tim` | `thoiGianGuiMs` (số nguyên) | Giữ kết nối (Watchdog) và đo Ping. Gửi mỗi $300\text{ ms}$. |
| `dieu_khien` | `ga`, `lai`, `xoay`, `vanTocGap` ($-100..100$), `capSo` ($1..3$) | Điều khiển robot. Chỉ Chủ lái được gửi. Cũng tự động reset Watchdog. |
| `dung_khan_cap` | *(không có trường khác)* | Kích hoạt E-Stop. Chủ lái hoặc Admin được gửi. |
| `mo_khoa` | `maPin` (chuỗi) | Mở khóa E-Stop. Chỉ Admin + đúng PIN Admin. |
| `chiem_quyen` | *(không có trường khác)* | Admin cướp quyền chủ lái từ người hiện tại. |
| `nhan_quyen` | *(không có trường khác)* | Client ở trạng thái `XEM_CHO_QUYEN` xin lên làm chủ lái khi phiên trống. |
| `thoat_dieu_khien`| *(không có trường khác)* | Chủ lái chủ động nhả quyền. |
| `cau_hinh_ram` | `heSoCanBangTrai`, `heSoCanBangPhai`, `gocKepAnToan`, `gocMoAnToan` | Chỉ Admin. Lưu tạm trong RAM (mất khi tắt nguồn). |

### 5.2. Gói tin từ Robot $\rightarrow$ Client
| `loai` | Ý nghĩa |
| :--- | :--- |
| `xac_thuc_ket_qua` | Trả về `thanhCong`, `vaiTroDuocCap`, `idClient`, `idNguoiDangDieuKhien`, `ma`. |
| `pong` | Phản hồi lại `nhip_tim`, trả về `thoiGianGuiMs` để Client tính Ping RTT. |
| `trang_thai` | Phát sóng mỗi $200\text{ ms}$ chứa toàn bộ thông số: `trangThai` (`CHO_LENH`, `DANG_HOAT_DONG`, `MAT_KET_NOI`, `DUNG_KHAN_CAP`), `cheDoMang`, `tocDoTrai/Phai`, `pwmTrai/Phai`, `gocServoHienTai`, `capSo`, `dungKhanCap`... |
| `thong_bao` | Thông báo sự kiện quan trọng (`phien_da_trong`, `mat_quyen_dieu_khien`, `duoc_cap_quyen`, `da_chiem_quyen`...). |
| `loi` | Báo lỗi khi gói tin sai định dạng, sai PIN, ngoài phạm vi hoặc không đủ quyền. |
| `cau_hinh_ram_ket_qua` | Xác nhận cấu hình RAM mới đã được áp dụng. |

---

## 6. Cơ Chế Hoạt Động Phía Giao Diện (`giaoDien.js` & `index.html`)

Giao diện được thiết kế như một buồng lái thực thụ, tối ưu cho cả cảm ứng đa điểm trên điện thoại lẫn bàn phím máy tính:

1. **Cảm ứng đa điểm (Pointer Events API)**:
   * Dùng `Map` (`cacPointer`) lưu `pointerId -> tenTruc` kết hợp `setPointerCapture`. Nhờ đó bạn có thể **vừa dùng ngón trái xoay vô lăng, vừa dùng ngón phải kéo ga** cùng lúc mà không bị loạn.
   * Hỗ trợ 2 chế độ đánh lái (lưu vào `localStorage`): **Vô lăng xoay** ($\pm 135^\circ$, tính góc bằng `Math.atan2`) hoặc **Thanh trượt ngang**. Thả tay ra là tự trả về $0$.
2. **Điều khiển bàn phím**:
   * `W/S` hoặc `Lên/Xuống`: Ga tiến/lùi.
   * `A/D` hoặc `Trái/Phải`: Đánh lái.
   * `Z/C`: Quay tại chỗ.
   * `Q/E`: Nhả/Kẹp tay gắp (giữ thêm `Shift` để gắp nhanh $100\%$, bình thường là $40\%$).
   * `1/2/3`: Đổi cấp số.
   * `Space`: Kích hoạt **Dừng khẩn cấp (E-Stop)** ngay lập tức.
3. **Chống spam mạng (Throttling 45ms)**:
   * Hàm `guiDieuKhien(guiNgay)` giới hạn tần suất gửi gói `dieu_khien` tối đa 1 gói mỗi $45\text{ ms}$ ($\approx 22\text{ Hz}$) khi đang kéo cần liên tục. Tuy nhiên, khi **thả tay về 0**, tham số `guiNgay = true` được truyền vào để gửi lệnh dừng đi ngay lập tức không chờ đợi.
4. **An toàn phía trình duyệt**:
   * Nếu người dùng chuyển tab (`visibilitychange`), bấm ra ngoài cửa sổ (`blur`), hoặc bấm chuột phải (`contextmenu`), hàm `dungTatCaCanGat()` lập tức đưa mọi trục về $0$ và gửi lệnh dừng xuống robot.
5. **Đo Ping & Tự động kết nối lại**:
   * Vòng lặp `setInterval` kiểm tra mỗi $50\text{ ms}$, cứ đủ $300\text{ ms}$ sẽ gửi `nhip_tim`. Khi nhận `pong`, tính $\text{Ping} = \text{now} - \text{thoiGianGuiMs}$ và đổi màu (Xanh $< 100\text{ ms}$, Vàng $< 500\text{ ms}$, Đỏ $\ge 500\text{ ms}$).
   * Nếu rớt mạng (`close`), tự động thử kết nối lại sau $2\text{ giây}$ (hoặc $120\text{ ms}$ nếu là chủ động bấm nút "Đổi quyền").

---

## 7. Hành Trình Thực Tế Của Một Lệnh Điều Khiển

Để hình dung toàn bộ hệ thống phối hợp ra sao, hãy theo dõi quá trình **bạn kéo cần Ga lên 80% trên điện thoại**:

1. **Trình duyệt (`giaoDien.js`)**:
   * Sự kiện `pointermove` kích hoạt $\rightarrow$ `layGiaTriTheoViTri` tính ra `ga = 80`.
   * `datGiaTriTruc("ga", 80)` cập nhật vị trí tay cần trên màn hình và gọi `guiDieuKhien()`.
   * Qua bộ lọc Throttle $45\text{ ms}$, trình duyệt gửi chuỗi JSON qua WebSocket:
     `{"loai":"dieu_khien","ga":80,"lai":0,"xoay":0,"vanTocGap":0,"capSo":2}`
2. **ESP32 - Tầng Mạng (`MayChuWeb.cpp`)**:
   * Luồng AsyncWebSocket nhận chuỗi JSON, kiểm tra $\le 384\text{ bytes}$, đóng gói vào `SuKienWeb` và đẩy vào hàng đợi FreeRTOS `hangSuKienWeb`.
3. **ESP32 - Tầng Giao Thức (`XuLyGiaoThuc.cpp`)**:
   * Trong `loop()`, `mayChuWeb.capNhat()` rút sự kiện ra, gọi `xuLyGiaoThuc.xuLyGoi()`.
   * Kiểm tra JSON hợp lệ, kiểm tra `heThongSanSang`, hỏi `quanLyPhien.coQuyenDieuKhien(idClient)` $\rightarrow$ Hợp lệ!
   * Gọi `quanLyPhien.xuLyNhipTim()` để gia hạn Watchdog.
   * Gọi `dieuKhienDongCo.datLenh(80, 0, 0, 2)`.
4. **ESP32 - Tầng Cơ Cấu (`DieuKhienDongCo.cpp`)**:
   * `datLenh` tính tốc độ mục tiêu với cấp số 2 ($0.75$): $80 \times 0.75 = 60\%$.
   * Mỗi $20\text{ ms}$ trong `loop()`, hàm `capNhat()` tăng dần `tocDoTraiHienTai` và `tocDoPhaiHienTai` lên từng bước $+12\%$ ($0 \rightarrow 12 \rightarrow 24 \rightarrow 36 \rightarrow 48 \rightarrow 60\%$).
   * Tại $60\%$, `capNhatMotDongCo()` bật chân chiều thuận và xuất xung $\text{PWM} = 75 + (255-75) \times 0.6 = 183$ ra chân `PWMA` và `PWMB`. **Robot chạy tiến mượt mà.**
5. **Phản hồi ngược về màn hình**:
   * Cứ $200\text{ ms}$, `xuLyGiaoThuc.phatTrangThai()` đọc tốc độ $60\%$ và PWM $183$ từ `DieuKhienDongCo`, gửi gói `trang_thai` về điện thoại.
   * `giaoDien.js` nhận gói `trang_thai`, gọi `capNhatDongHo()` xoay kim đồng hồ tốc độ lên số `60` và hiển thị `PWM 183`.