# Hướng dẫn tương tác và tra cứu mã nguồn Robot Mini

## Mục đích

Tài liệu này giải thích Robot Mini chạy từ lúc cấp nguồn cho đến khi một thao tác trên Web thành lệnh tới động cơ hoặc Servo. Tài liệu dựa trên mã nguồn hiện tại, gồm:

- Các actor và use case người dùng có thể thực hiện.
- Sơ đồ trình tự cho khởi động, kết nối, điều khiển, phân quyền và lỗi.
- Đường đi của một gói WebSocket qua các lớp firmware.
- Vai trò của từng hàm trong firmware và giao diện Web.
- Quy tắc cần giữ khi sửa hoặc mở rộng dự án.

Đây là tài liệu tra cứu chi tiết, bổ sung cho [Tài liệu hệ thống](KienTrucVaLuongHoatDong.md), nơi có sơ đồ chân, thuật toán, đặc tả JSON và lệnh build/flash.

## 1. Đọc nhanh: luồng tổng thể

```mermaid
flowchart LR
    Nguoi["Người dùng<br/>Web hiện tại"]
    Android["App Android<br/>có thể phát triển"]
    Wifi["Wi-Fi nội bộ<br/>AP hoặc STA"]
    Mang["QuanLyMang"]
    Http["HTTP<br/>LittleFS và REST"]
    Ws["WebSocket /ws"]
    Web["MayChuWeb<br/>callback và Queue"]
    Queue["FreeRTOS Queue"]
    Protocol["XuLyGiaoThuc<br/>JSON và telemetry"]
    Session["QuanLyPhien<br/>RBAC và an toàn"]
    Motor["DieuKhienDongCo"]
    Gripper["DieuKhienTayGap"]
    Driver["TB6612FNG"]
    Servo["Servo SG90"]

    Nguoi --> Wifi
    Android --> Wifi
    Wifi --> Http
    Wifi --> Ws
    Mang --> Wifi
    Http --> Web
    Ws --> Web
    Web --> Queue
    Queue --> Protocol
    Protocol --> Session
    Session --> Motor
    Session --> Gripper
    Protocol --> Motor
    Protocol --> Gripper
    Motor --> Driver
    Gripper --> Servo
    Protocol -. telemetry .-> Ws
```

Ba điều cần nhớ:

1. Web UI chỉ tạo lệnh và hiển thị trạng thái; nó không trực tiếp điều khiển GPIO.
2. Callback WebSocket chỉ kiểm tra frame rồi xếp sự kiện vào Queue. `loop()` lấy sự kiện ra và xử lý trong ngữ cảnh chính của firmware.
3. `QuanLyPhien` là cổng kiểm tra quyền. Chỉ sau khi vượt qua cổng này, lệnh điều khiển mới tới động cơ hoặc Servo.

## 2. Thành phần, vai trò và nguồn dữ liệu

| Thành phần | Ai sử dụng | Trách nhiệm |
|---|---|---|
| Web UI trong `web/` | Người lái, Admin, người xem | Thu thao tác cảm ứng/bàn phím, gửi JSON, hiển thị telemetry và nhật ký SD. |
| Android trong tương lai | Người lái, Admin, người xem | Dùng cùng HTTP/REST và WebSocket JSON; không cần đổi logic cơ cấu trên ESP32. |
| `QuanLyMang` | `setup()` và `loop()` | Chạy AP/STA, mDNS, DNS captive portal và cập nhật trạng thái mạng. |
| `MayChuWeb` | Browser/App | Phục vụ HTTP, LittleFS, REST, WebSocket; giới hạn client và chuyển sự kiện qua Queue. |
| `XuLyGiaoThuc` | `MayChuWeb`, `loop()` | Xác thực cấu trúc JSON, gọi nghiệp vụ, gửi phản hồi và phát trạng thái. |
| `QuanLyPhien` | `XuLyGiaoThuc`, `loop()` | Ghi nhận vai trò/client, chủ lái, quyền Admin, watchdog, E-STOP và dừng an toàn. |
| `DieuKhienDongCo` | `XuLyGiaoThuc`, `QuanLyPhien`, `loop()` | Tính tốc độ mục tiêu, ramp, hướng quay, PWM và cân bằng bánh. |
| `DieuKhienTayGap` | `XuLyGiaoThuc`, `QuanLyPhien`, `loop()` | Chuyển vận tốc lệnh thành góc Servo có giới hạn. |

### Dữ liệu nằm ở đâu?

- Giá trị điều khiển tạm thời nằm trong RAM của trang Web và RAM của ESP32.
- Lệnh cơ cấu cuối cùng được giữ trong các đối tượng `DieuKhienDongCo` và `DieuKhienTayGap`.
- Phiên và trạng thái quyền nằm trong `QuanLyPhien`, chỉ tồn tại trong RAM.
- Chế độ vô lăng/thanh ngang của giao diện được lưu ở `localStorage` của trình duyệt dưới khóa `kieuLaiRobot`; không ghi xuống Flash của ESP32.
- LittleFS chỉ phục vụ `index.html`, `giaoDien.css`, `giaoDien.js`. Firmware mount bằng `LittleFS.begin(false)`, không tự format khi lỗi.
- Firmware hiện có một số thông báo `Serial` lúc khởi động/mạng; không có hệ thống log vận hành ghi xuống Flash.

## 3. Cấu trúc mã nguồn

| Tệp | Cách đọc / trách nhiệm |
|---|---|
| [`src/main.cpp`](../src/main.cpp) | Điểm bắt đầu: tạo đối tượng dùng chung, `setup()` khởi tạo và `loop()` điều phối. |
| [`include/CauHinhPhanCung.h`](../include/CauHinhPhanCung.h) | Nguồn cấu hình phần cứng, mạng, PIN, giới hạn và chu kỳ. |
| [`src/mang/QuanLyMang.h`](../src/mang/QuanLyMang.h), [`QuanLyMang.cpp`](../src/mang/QuanLyMang.cpp) | AP/STA, mDNS `robot.local`, captive DNS. |
| [`src/mang/MayChuWeb.h`](../src/mang/MayChuWeb.h), [`MayChuWeb.cpp`](../src/mang/MayChuWeb.cpp) | HTTP, LittleFS, `/api/trang-thai`, `/ws`, Queue sự kiện. |
| [`src/nghiepVu/XuLyGiaoThuc.h`](../src/nghiepVu/XuLyGiaoThuc.h), [`XuLyGiaoThuc.cpp`](../src/nghiepVu/XuLyGiaoThuc.cpp) | JSON, kiểm tra trường/giá trị, dispatch lệnh và telemetry. |
| [`src/nghiepVu/QuanLyPhien.h`](../src/nghiepVu/QuanLyPhien.h), [`QuanLyPhien.cpp`](../src/nghiepVu/QuanLyPhien.cpp) | RBAC, chủ lái, nhận/chiếm/nhả quyền, watchdog, E-STOP. |
| [`src/coCau/DieuKhienDongCo.h`](../src/coCau/DieuKhienDongCo.h), [`DieuKhienDongCo.cpp`](../src/coCau/DieuKhienDongCo.cpp) | Trộn lệnh lái, cấp số, ramp, PWM và dừng động cơ. |
| [`src/coCau/DieuKhienTayGap.h`](../src/coCau/DieuKhienTayGap.h), [`DieuKhienTayGap.cpp`](../src/coCau/DieuKhienTayGap.cpp) | Giữ góc Servo, cập nhật góc theo vận tốc và giới hạn an toàn. |
| [`web/index.html`](../web/index.html) | DOM, nhãn truy cập, slider và hộp thoại. |
| [`web/giaoDien.css`](../web/giaoDien.css) | Hình thức và bố cục đáp ứng kích thước màn hình. |
| [`web/giaoDien.js`](../web/giaoDien.js) | Trạng thái giao diện, WebSocket, điều khiển pointer/bàn phím, UI quyền và telemetry. |
| [`platformio.ini`](../platformio.ini) | Board, framework, thư viện, phân vùng và filesystem. |

## 4. Khởi động và vòng lặp firmware

### Trình tự khởi động

```mermaid
sequenceDiagram
    participant N as ESP32 / setup()
    participant S as QuanLyPhien
    participant M as DieuKhienDongCo
    participant G as DieuKhienTayGap
    participant W as QuanLyMang
    participant H as MayChuWeb
    participant X as XuLyGiaoThuc

    N->>S: khoiTao()
    N->>G: khoiTao(), attach Servo
    N->>M: khoiTao(), cấu hình GPIO/PWM
    N->>H: datBoXuLy(X)
    N->>W: khoiTao(), chọn AP hoặc bắt đầu STA
    N->>H: khoiTao(), tạo Queue, mount LittleFS, mở HTTP
    N->>X: khoiTao(Servo && motor && máy chủ/Queue sẵn sàng)
    Note over N,X: LittleFS lỗi làm trang tĩnh lỗi; không nằm trong cờ sẵn sàng cơ cấu
```

`heThongSanSang` được tính từ kết quả khởi tạo Servo, động cơ và `MayChuWeb`. `MayChuWeb::khoiTao()` trả về trạng thái tạo Queue, không phải kết quả mount LittleFS. Vì vậy có thể có trường hợp điều khiển đã sẵn sàng nhưng giao diện tĩnh trả HTTP 503 do LittleFS lỗi.

### Thứ tự mỗi vòng `loop()`

```mermaid
sequenceDiagram
    participant L as loop()
    participant W as QuanLyMang
    participant H as MayChuWeb
    participant Q as Queue WebSocket
    participant S as QuanLyPhien
    participant M as DieuKhienDongCo
    participant G as DieuKhienTayGap
    participant X as XuLyGiaoThuc

    L->>W: capNhat()
    L->>H: capNhat()
    H->>Q: xử lý tối đa 4 sự kiện
    Q-->>X: xuLyGoi() hoặc xuLyNgatKetNoi()
    L->>L: đọc millis() sau khi xử lý sự kiện
    L->>S: capNhat(thoiGianHienTai)
    L->>M: capNhat(thoiGianHienTai)
    L->>G: capNhat(thoiGianHienTai)
    L->>X: capNhat(thoiGianHienTai, cheDoMang)
    X-->>H: gửi telemetry / pong / thông báo
```

Đọc `millis()` sau `mayChuWeb.capNhat()` là quan trọng: xử lý gói có thể tự ghi mốc heartbeat bằng `millis()`. Mốc loop cũ hơn mốc heartbeat có thể gây hiệu số thời gian âm khi diễn giải kiểu không dấu. Watchdog trong `QuanLyPhien` dùng hiệu số có dấu và kiểm tra thời gian wraparound.

Chu kỳ và giới hạn chính: cơ cấu 20 ms, telemetry 200 ms, heartbeat UI 300 ms, watchdog chủ lái 1500 ms, thời gian giữ phiên mất kết nối 1500 ms, 4 client WebSocket, Queue 12 sự kiện, tối đa 4 sự kiện xử lý mỗi vòng, frame tối đa 384 byte.

## 5. Đường đi của một lệnh điều khiển

```mermaid
sequenceDiagram
    participant U as Người dùng
    participant J as giaoDien.js
    participant S as WebSocket /ws
    participant C as Callback MayChuWeb
    participant Q as FreeRTOS Queue
    participant X as XuLyGiaoThuc
    participant P as QuanLyPhien
    participant M as Motor / Servo

    U->>J: kéo slider hoặc nhấn phím
    J->>J: datGiaTriTruc() cập nhật state và giới hạn [-100,100]
    J->>S: gửi JSON dieu_khien
    S->>C: WS_EVT_DATA
    C->>C: kiểm tra frame text, hoàn chỉnh, <=384 byte
    C->>Q: chép sự kiện vào Queue không chờ
    Note over C,Q: Callback không gọi GPIO hoặc thực hiện thuật toán cơ cấu
    Q->>X: xuLyGoi(idClient, JSON) từ loop()
    X->>X: parse JSON, loại bỏ trường lạ, kiểm tra kiểu/phạm vi
    X->>P: xác nhận client đã xác thực và là chủ lái
    P-->>X: quyền hợp lệ
    X->>P: làm mới heartbeat của chủ lái
    X->>M: đặt lệnh ga/lái/xoay/cấp số và vận tốc gắp
    M->>M: capNhat() áp ramp/PWM/góc mỗi 20 ms
    X-->>J: trang_thai mỗi 200 ms
```

Nếu JSON sai, có trường lạ, giá trị ngoài phạm vi, client chưa xác thực, không có quyền điều khiển hoặc hệ thống chưa sẵn sàng, `XuLyGiaoThuc` gửi `loi` và không gọi bộ điều khiển cơ cấu.

## 6. Use case và cách người dùng tương tác

### UC-01: Kết nối Wi-Fi và mở buồng lái

1. Cấp nguồn cho robot, chờ ESP32 khởi tạo.
2. Mặc định `UU_TIEN_PHAT_WIFI_AP` là `true`; điện thoại/máy tính kết nối SSID `RobotMini_ESP32`, mật khẩu cấu hình hiện tại là `12345678`.
3. Mở `http://192.168.4.1` hoặc `http://robot.local`. Captive DNS có thể tự gợi ý trang, tùy hệ điều hành.
4. Browser tải `/`, `/giaoDien.css`, `/giaoDien.js` từ LittleFS.
5. Có thể gọi `GET /api/trang-thai` để đọc snapshot nhanh mà không đăng nhập.
6. Trang mở WebSocket tới cùng host tại `/ws`.

Nếu đổi sang STA (`UU_TIEN_PHAT_WIFI_AP false`), cần điền SSID/password trong cấu hình. STA thử 10 giây rồi mới fallback AP.

### UC-02: Xem trạng thái không cần PIN

1. Chọn vai trò `Xem trực tiếp`.
2. Browser mở WebSocket và gửi `{"loai":"xac_thuc","vaiTro":"XEM"}`.
3. Firmware đăng ký client là Viewer, trả `xac_thuc_ket_qua`, sau đó gửi telemetry cho mọi client đã xác thực.
4. Viewer không thể lái, gắp, đổi cấp số, gửi E-STOP hoặc áp dụng cấu hình.

`online:true` có nghĩa các thành phần khởi tạo điều khiển/Queue sẵn sàng; không có nghĩa Internet hoạt động hay đã có client.

### UC-03: Người điều khiển đăng nhập và lái

1. Chọn `Điều khiển`, nhập PIN Operator (giá trị hiện tại trong cấu hình là `1234`).
2. Khi socket mở, client gửi `xac_thuc`. Nếu chưa có chủ lái, `QuanLyPhien` cấp quyền và lưu `idClient`.
3. Browser bật các cần khi socket đang mở, vai trò là `DIEU_KHIEN`/`QUAN_TRI`, client hiện tại là chủ lái và E-STOP không khóa.
4. Người dùng điều khiển:
   - Ga dọc: `ga`, kéo lên là tiến, xuống là lùi.
   - Bẻ lái: `lai`, bằng vô lăng hoặc thanh ngang; chỉ tạo cua khi ga khác vùng chết.
   - Thanh xoay riêng: `xoay`, điều khiển quay tại chỗ, độc lập với `lai`.
   - Tay gắp: `vanTocGap`, kéo về một phía là nhả, phía kia là kẹp; thả về 0 giữ góc.
   - Cấp số: 1/2/3.
5. Mỗi lệnh hợp lệ của chủ lái cũng làm mới watchdog; ngoài ra browser gửi heartbeat mỗi 300 ms.
6. Browser gửi lệnh không nhanh hơn khoảng 45 ms, nhưng lệnh dừng/nhả cần gửi ngay.

### UC-04: Hai Operator cùng vào, Operator thứ hai chờ quyền

1. Operator thứ nhất đăng nhập lúc phiên trống và trở thành chủ lái.
2. Operator thứ hai xác thực đúng PIN nhưng được gán `XEM_CHO_QUYEN`, không được gửi lệnh cơ cấu.
3. Nếu chủ lái nhả quyền hoặc phiên được giải phóng, client chờ nhận `phien_da_trong`.
4. Client bấm `Nhận quyền lái`, gửi `nhan_quyen`.
5. Firmware chỉ cấp nếu client còn hoạt động, đúng vai trò chờ quyền, không có chủ lái và E-STOP không khóa.

### UC-05: Admin đăng nhập và chiếm quyền

Admin đăng nhập là vai trò riêng; việc xác thực Admin không tự động lấy quyền lái của người đang chạy. Admin bấm `Chiếm quyền` để tiếp quản.

```mermaid
sequenceDiagram
    participant O as Operator đang lái
    participant A as Admin
    participant W as MayChuWeb / Queue
    participant X as XuLyGiaoThuc
    participant P as QuanLyPhien
    participant M as Motor / Servo

    A->>W: WebSocket gửi xac_thuc QUAN_TRI
    W->>X: chuyển sự kiện qua Queue
    X->>P: xacThuc()
    P-->>A: Admin được xác thực, chủ lái vẫn là O
    A->>W: gửi chiem_quyen
    W->>X: xử lý gói ở loop()
    X->>P: chiemQuyen()
    P->>M: dungCoCau() dừng cả động cơ và vận tốc gắp
    P-->>O: mat_quyen_dieu_khien nếu socket O còn hoạt động
    P-->>A: da_chiem_quyen
    P->>P: chuyển id chủ lái sang A
```

Operator cũ đang kết nối bị hạ về Viewer; nếu socket cũ đã mất thì slot của client cũ được xóa. Sau đó mọi lệnh `dieu_khien` từ Operator cũ bị từ chối.

### UC-06: Mất heartbeat hoặc mất WebSocket

```mermaid
sequenceDiagram
    participant C as Chủ lái
    participant H as MayChuWeb
    participant Q as Queue
    participant X as XuLyGiaoThuc
    participant P as QuanLyPhien
    participant M as Motor / Servo
    participant W as Client khác đang chờ

    loop Khi bình thường
        C->>H: nhip_tim mỗi 300 ms
        C->>H: dieu_khien hợp lệ
        H->>Q: sự kiện
        Q->>X: xử lý
        X->>P: cập nhật mốc heartbeat
    end
    alt Socket phát sự kiện ngắt kết nối
        H->>Q: NgatKetNoi
        Q->>X: xuLyNgatKetNoi()
        X->>P: đánh dấu chủ lái mất kết nối
        P->>M: dừng ngay
    else Không có heartbeat hợp lệ trong 1500 ms
        P->>P: capNhat() phát hiện watchdog hết hạn
        P->>M: dừng ngay
    end
    Note over M: PWM động cơ về 0, vanTocGap về 0, góc Servo giữ nguyên
    P->>P: giữ chỗ 1500 ms rồi giải phóng chủ lái
    P-->>W: ghi nhận sự kiện phiên trống
```

Nếu socket vẫn mở, heartbeat chủ lái có thể xóa cờ mất kết nối trong thời gian giữ chỗ; cơ cấu vẫn đứng cho tới lệnh điều khiển tiếp theo. Nếu socket thực sự đóng, UI mở socket mới sau 2 giây và phải xác thực lại. Vì thời gian giữ phiên là 1,5 giây, phiên cũ thường đã được giải phóng trước lần kết nối lại đó.

### UC-07: Dừng khẩn cấp và mở khóa

1. Chủ lái hiện tại hoặc Admin đã xác thực bấm `Dừng khẩn cấp` (phím Space cũng gửi lệnh nếu nút được phép).
2. UI đặt các cần về 0 để phản hồi ngay, rồi gửi `{"loai":"dung_khan_cap"}`.
3. Firmware khóa E-STOP, gọi `dungCoCau()` để đặt PWM động cơ về 0 và vận tốc tay gắp về 0.
4. Tất cả lệnh điều khiển thường bị từ chối khi E-STOP khóa; telemetry ưu tiên trạng thái `DUNG_KHAN_CAP`.
5. Admin bấm `Mở khóa`; UI dùng PIN Admin đã nhập hoặc hỏi PIN, gửi `{"loai":"mo_khoa","maPin":"..."}`.
6. Mở khóa không tự cấp quyền lái. Client phải vẫn là chủ lái hoặc Admin cần chiếm quyền trước khi điều khiển.

Đây là E-STOP bằng phần mềm qua mạng, không thay thế công tắc dừng khẩn cấp vật lý.

### UC-08: Admin chỉnh cấu hình tạm thời

1. Admin mở `Cài đặt`, chỉnh hệ số cân bằng bánh trái/phải trong `[0.5, 1.5]`.
2. Admin chỉnh giới hạn tay gắp: `0 ≤ góc kẹp < góc mở ≤ 90`.
3. Góc Servo hiện tại phải nằm trong giới hạn mới; nếu không, UI cảnh báo và firmware cũng từ chối.
4. UI gửi `cau_hinh_ram`; firmware xác minh role, kiểu, trường và miền giá trị.
5. Nếu hợp lệ, `DieuKhienDongCo` cập nhật hệ số, `DieuKhienTayGap` cập nhật giới hạn, robot gửi `cau_hinh_ram_ket_qua`.
6. Cấu hình chỉ nằm trong RAM và mất khi khởi động lại.

### UC-09: Bàn phím và mất focus

| Phím | Lệnh |
|---|---|
| `W` / `S`, mũi tên lên/xuống | Ga tiến/lùi |
| `A` / `D`, mũi tên trái/phải | Bẻ lái |
| `Z` / `C` | Quay tại chỗ trái/phải |
| `Q` / `E` | Nhả/kẹp tay gắp ở 40%; giữ Shift dùng 100% |
| `1` / `2` / `3` | Chọn cấp số |
| Space | E-STOP nếu tài khoản hiện tại được phép |

`blur`, tab ẩn, menu chuột phải hoặc kết thúc pointer đưa giá trị cần điều khiển về 0. Khi thao tác vào input/select/textarea, các phím điều khiển không chặn nhập liệu.

## 7. Máy trạng thái

### Trạng thái robot hiển thị

Đây là nhãn được tính lại từ dữ liệu hiện thời, không phải một biến enum độc lập:

1. `DUNG_KHAN_CAP` nếu E-STOP đang khóa.
2. Nếu không, `MAT_KET_NOI` nếu chủ lái đang mất kết nối.
3. Nếu không, `DANG_HOAT_DONG` nếu tốc độ lệnh bánh hiện tại khác 0 hoặc vận tốc tay gắp khác 0.
4. Còn lại là `CHO_LENH`.

`KHOI_DONG` là trạng thái ban đầu của snapshot; telemetry định kỳ chỉ phát khi hệ thống sẵn sàng.

```mermaid
stateDiagram-v2
    [*] --> KHOI_DONG
    KHOI_DONG --> CHO_LENH: hệ thống sẵn sàng và có telemetry
    KHOI_DONG --> KHOI_DONG: chưa sẵn sàng; snapshot REST giữ trạng thái khởi tạo
    CHO_LENH --> DANG_HOAT_DONG: motor ramp hoặc Servo đang di chuyển
    DANG_HOAT_DONG --> CHO_LENH: mọi chuyển động về 0
    CHO_LENH --> MAT_KET_NOI: chủ lái mất socket hoặc quá hạn watchdog
    DANG_HOAT_DONG --> MAT_KET_NOI: chủ lái mất kết nối, cơ cấu bị dừng
    MAT_KET_NOI --> CHO_LENH: heartbeat cùng socket phục hồi hoặc chủ lái được giải phóng
    CHO_LENH --> DUNG_KHAN_CAP: lệnh E-STOP hợp lệ
    DANG_HOAT_DONG --> DUNG_KHAN_CAP: lệnh E-STOP hợp lệ
    MAT_KET_NOI --> DUNG_KHAN_CAP: E-STOP có ưu tiên cao hơn
    DUNG_KHAN_CAP --> CHO_LENH: Admin mở khóa, phiên không mất kết nối
    DUNG_KHAN_CAP --> MAT_KET_NOI: Admin mở khóa, phiên vẫn mất kết nối
```

### Trạng thái vai trò

Vai trò trong firmware chỉ gồm `CHUA_XAC_THUC`, `QUAN_TRI`, `DIEU_KHIEN`, `XEM` và `XEM_CHO_QUYEN`. Quyền làm chủ lái và cờ mất kết nối là trạng thái phiên riêng, không phải vai trò:

```mermaid
stateDiagram-v2
    [*] --> CHUA_XAC_THUC
    CHUA_XAC_THUC --> XEM: xác thực XEM không cần PIN
    CHUA_XAC_THUC --> QUAN_TRI: PIN Admin đúng
    CHUA_XAC_THUC --> DIEU_KHIEN: PIN Operator đúng, phiên trống
    CHUA_XAC_THUC --> XEM_CHO_QUYEN: PIN Operator đúng, đã có chủ
    XEM_CHO_QUYEN --> DIEU_KHIEN: nhan_quyen thành công khi phiên trống
    QUAN_TRI --> QUAN_TRI: chiem_quyen; role giữ nguyên, cờ chủ lái bật
    DIEU_KHIEN --> XEM: nhả quyền hoặc bị Admin tiếp quản
    DIEU_KHIEN --> XEM: watchdog giải phóng phiên khi socket còn mở
    DIEU_KHIEN --> CHUA_XAC_THUC: socket đóng và slot được dọn
    XEM_CHO_QUYEN --> CHUA_XAC_THUC: socket đóng và slot được dọn
    XEM --> CHUA_XAC_THUC: socket đóng và slot được dọn
    QUAN_TRI --> CHUA_XAC_THUC: socket đóng và slot được dọn
```

Nếu watchdog phát hiện mất nhịp nhưng socket còn mở, vai trò `DIEU_KHIEN` được giữ trong thời gian chờ; heartbeat cùng socket có thể phục hồi cờ kết nối. Nếu phiên được giải phóng, client còn kết nối được chuyển về `XEM`. Admin giữ role `QUAN_TRI` sau khi chiếm quyền; quyền chủ lái là cờ riêng. Admin có thể cấu hình hoặc E-STOP dù chưa lái, nhưng phải là chủ lái để gửi lệnh cơ cấu.

## 8. Thuật toán cơ cấu

### Động cơ

`DieuKhienDongCo::datLenh()` ưu tiên xoay tại chỗ khi `abs(xoay) > VUNG_CHET` (10):

```text
trái = xoay × 0,85
phải = -xoay × 0,85
```

Nếu `xoay` trong vùng chết và `abs(ga) > 10`, `lai` làm giảm bánh phía trong cua. Nếu `ga` cũng trong vùng chết, hai bánh dừng bất kể `lai` đang là bao nhiêu. Sau đó áp hệ số cấp số (45%, 75%, 100%) và hệ số cân bằng (mặc định 1.0, cấu hình RAM 0.5–1.5).

Mỗi 20 ms `capNhat()` dịch tốc độ hiện tại tối đa 12 điểm về mục tiêu. Tốc độ có dấu được ánh xạ sang PWM từ 75 đến 255; gần 0 thì dừng PWM. Đây là lệnh đã ramp, không phải tốc độ bánh đo bằng encoder.

### Servo

`vanTocGap` nằm trong `[-100,100]`; vùng `[-8,8]` được chuẩn hóa thành 0. Dấu dương là nhả, dấu âm là kẹp (có thể đảo bằng `DAO_CHIEU_TAY_GAP`). Mỗi 20 ms:

```text
tyLe = vanTocGap / 100
tocDoGoc = tyLe × abs(tyLe) × TOC_DO_GAP_TOI_DA
buocGoc = tocDoGoc × 0,02 giây
```

Tốc độ góc tối thiểu là 12°/s khi vượt vùng chết. Góc mặc định giới hạn 0°–90°, khởi động 45°. Không có cảm biến lực/vị trí nên đây là góc lệnh, không chứng minh vật đang được giữ an toàn.

## 9. Giao thức trao đổi ngắn gọn

### Các lệnh client gửi

| `loai` | Trường chính | Điều kiện |
|---|---|---|
| `xac_thuc` | `vaiTro`, `maPin` (bỏ PIN với Viewer) | Tối đa 4 client; sai PIN bị từ chối. |
| `dieu_khien` | `ga`, `lai`, `xoay`, `vanTocGap`, `capSo` | Chủ lái; bốn trục `[-100,100]`, cấp số nguyên 1–3. |
| `nhip_tim` | `thoiGianGuiMs` | Tất cả client nhận Pong; chỉ heartbeat chủ lái làm mới watchdog. |
| `nhan_quyen` | Không thêm trường | Client ở `XEM_CHO_QUYEN`, phiên trống và không E-STOP. |
| `chiem_quyen` | Không thêm trường | Chỉ Admin. |
| `thoat_dieu_khien` | Không thêm trường | Chỉ chủ lái. |
| `dung_khan_cap` | Không thêm trường | Admin hoặc chủ lái hiện tại. |
| `mo_khoa` | `maPin` | Admin và PIN đúng. |
| `cau_hinh_ram` | Hai hệ số cân bằng, hai góc | Admin, hệ thống sẵn sàng, giá trị trong miền an toàn. |

Ví dụ gói điều khiển hoàn chỉnh:

```json
{"loai":"dieu_khien","ga":60,"lai":-25,"xoay":0,"vanTocGap":-40,"capSo":2}
```

Robot trả về:

- `xac_thuc_ket_qua`: role được cấp, ID client và ID chủ lái.
- `pong`: echo `thoiGianGuiMs` và `thoiGianNhanMs`; browser tính RTT bằng đồng hồ của chính nó.
- `trang_thai`: mạng, role owner ID, ga/lái/xoay, tốc độ lệnh bánh, PWM, góc Servo, cấp số, heartbeat và E-STOP.
- `thong_bao`, `loi`, hoặc `cau_hinh_ram_ket_qua`.

Mọi loại gói được `XuLyGiaoThuc` kiểm tra trường cho phép. Frame văn bản tối đa 384 byte; frame nhị phân, phân mảnh hoặc không đầy đủ bị từ chối.

## 10. Tra cứu hàm firmware

### `main.cpp`

| Hàm | Vai trò |
|---|---|
| `setup()` | Mở Serial; khởi tạo phiên, Servo, động cơ, nối handler, mạng, máy chủ Web; tính cờ sẵn sàng và truyền cho `XuLyGiaoThuc`. |
| `loop()` | Cập nhật mạng/Web trước; xử lý sự kiện Queue; đọc thời gian mới; cập nhật session, motor, Servo và giao thức. |

### `QuanLyMang`

| Hàm | Vai trò |
|---|---|
| `QuanLyMang()` | Đặt trạng thái ban đầu là `DANG_KHOI_DONG`. |
| `khoiTao()` | Tắt lưu cấu hình Wi-Fi tự động; vào AP ngay hoặc bắt đầu kết nối STA theo cờ cấu hình. |
| `capNhat()` | Theo dõi STA/fallback và xử lý một yêu cầu DNS captive portal nếu DNS đang chạy. |
| `layCheDoMang()` | Trả chuỗi trạng thái mạng để đưa vào telemetry. |
| `batMdns()` | Khởi tạo `robot.local`, quảng bá dịch vụ HTTP cổng 80, chỉ làm một lần. |
| `batDiemTruyCap()` | Cấu hình `192.168.4.1/24`, phát AP, bật DNS wildcard và mDNS. |
| `capNhatTrangThaiWifi()` | Khi STA nối thành công thì bật mDNS; quá 10 giây thì ngắt STA và mở AP. |

### `MayChuWeb`

| Hàm | Vai trò |
|---|---|
| `MayChuWeb()` | Tạo HTTP cổng 80 và WebSocket `/ws`; đặt các cờ ban đầu. |
| `datBoXuLy()` | Gắn tham chiếu tới `XuLyGiaoThuc` để chuyển sự kiện và REST snapshot. |
| `khoiTao()` | Tạo Queue, mount LittleFS không format, đăng ký callback/routes và chạy HTTP server. Kết quả trả về phản ánh Queue tạo được. |
| `capNhat()` | Xử lý tối đa 4 event trong Queue rồi dọn client chết, giữ tối đa 4 WebSocket client. |
| `littleFsSanSang()` | Báo filesystem mount thành công hay không. |
| `guiText()` | Gửi một frame văn bản cho client ID chỉ định. |
| `nhanSuKienWebSocket()` | Callback tĩnh của thư viện; chuyển tiếp tới instance hiện tại. |
| `xuLySuKienWebSocket()` | Đóng client vượt giới hạn; kiểm tra frame text hoàn chỉnh/độ dài; chép dữ liệu hoặc ngắt kết nối vào Queue. |
| `xuLyHangSuKien()` | Lấy event ra khỏi Queue; gọi `xuLyGoi()` hoặc `xuLyNgatKetNoi()`. |
| `guiTepTinh()` | Trả HTTP 503 khi LittleFS không mount; nếu sẵn sàng thì phục vụ tệp từ LittleFS. |
| `phucVuTrangThai()` | Trả 503 nếu chưa có handler; ngược lại trả snapshot JSON REST. |
| `phucVuKhongTimThay()` | Phục vụ `index.html` làm fallback/captive portal; 503 nếu LittleFS lỗi. |

`SuKienWeb` sao chép tối đa 384 byte vào vùng đệm của Queue. Callback không gọi logic cơ cấu, do đó thời gian xử lý mạng không trực tiếp chạy chuỗi thuật toán lái.

### `XuLyGiaoThuc`

| Hàm | Vai trò |
|---|---|
| `taoJson()` | Hàm nội bộ serialize ArduinoJson thành `String`. |
| `docSoThuc()` | Chỉ nhận số JSON hữu hạn dạng float/int32. |
| `chiCoTruong()` | Từ chối field không nằm trong danh sách cho phép của loại lệnh. |
| `docSoNguyen()` | Đọc số hữu hạn trong miền rồi làm tròn về `int16_t`. |
| `XuLyGiaoThuc()` | Giữ tham chiếu tới motor, Servo, session, Web; tạo snapshot ban đầu `online:false`. |
| `khoiTao()` | Nhận cờ sẵn sàng hệ thống. |
| `guiLoi()` | Gửi gói `{loai:"loi", ma, thongDiep}` cho một client. |
| `guiThongBao()` | Gửi gói `{loai:"thong_bao", ma, thongDiep}` cho một client. |
| `phatThongBaoChoClientKhac()` | Phát thông báo cho client đã xác thực trừ client được bỏ qua. |
| `layChuoiTrangThai()` | Tính trạng thái theo ưu tiên E-STOP, mất kết nối, đang chạy, chờ lệnh. |
| `themTrangThai()` | Gắn snapshot các giá trị mạng, chủ lái, lệnh, tốc độ/PWM, Servo và E-STOP vào JSON. |
| `guiKetQuaXacThuc()` | Chuyển enum vai trò thành chuỗi JSON và trả kết quả auth cho client. |
| `xuLyGoi()` | Parse JSON; dispatch auth, heartbeat, lệnh điều khiển, E-STOP, quyền và cấu hình RAM sau kiểm tra. |
| `xuLyNgatKetNoi()` | Chuyển sự kiện đóng socket tới `QuanLyPhien`. |
| `capNhat()` | Đồng bộ trạng thái mạng, phát sự kiện phiên trống và telemetry định kỳ. |
| `taoJsonTrangThaiRest()` | Sao chép snapshot dùng critical section và trả JSON cho HTTP. |
| `phatTrangThai()` | Mỗi 200 ms serialize snapshot, giữ bản sao REST an toàn và broadcast tới client đã xác thực. |
| `phatSuKienPhienTrong()` | Lấy event phiên trống và báo client khác rằng có thể xin quyền lái. |

Dispatch trong `xuLyGoi()` theo loại lệnh:

1. `xac_thuc`: kiểm tra role/PIN và đăng ký phiên.
2. `nhip_tim`: cập nhật watchdog nếu sender là chủ lái; trả `pong` cho sender.
3. `dieu_khien`: bắt buộc đã xác thực, hệ thống sẵn sàng, là chủ lái, đúng field và đúng miền; làm mới watchdog rồi đặt lệnh motor/Servo.
4. `dung_khan_cap`, `mo_khoa`: gọi quyền an toàn tương ứng.
5. `chiem_quyen`, `nhan_quyen`, `thoat_dieu_khien`: gọi quản lý phiên và gửi thông báo.
6. `cau_hinh_ram`: chỉ Admin; xác minh giới hạn bánh/góc và trả kết quả cấu hình.
7. Loại khác hoặc gói lỗi nhận `loi`.

### `QuanLyPhien`

| Hàm | Vai trò |
|---|---|
| `QuanLyPhien()` | Gắn tham chiếu tới hai cơ cấu và khởi tạo trạng thái phiên. |
| `khoiTao()` | Xóa bảng 4 client, chủ lái, watchdog, E-STOP và event chờ. |
| `xacThuc()` | Kiểm tra role/PIN, cấp slot client; Operator/Admin lấy quyền nếu rảnh; Operator được xếp `XEM_CHO_QUYEN` nếu đang có chủ. |
| `laClientDaXacThuc()` | Kiểm tra ID có slot với role đã xác thực. |
| `laQuanTri()` | Kiểm tra role Admin và trạng thái client còn hoạt động. |
| `coQuyenDieuKhien()` | Kiểm tra chủ lái đúng ID, socket hoạt động, không mất kết nối và E-STOP không khóa. |
| `xuLyNhipTim()` | Chỉ chủ lái đang hoạt động được refresh watchdog/xóa cờ mất kết nối. |
| `xuLyNgatKetNoi()` | Nếu owner đóng socket: đánh dấu inactive, giữ chỗ và dừng ngay; client khác thì giải phóng slot. |
| `capNhat()` | Hết 1500 ms không heartbeat thì dừng; sau 1500 ms giữ phiên mất kết nối thì giải phóng chủ. |
| `nhanQuyen()` | Chuyển client đang chờ sang Operator nếu phiên rảnh và E-STOP mở. |
| `chiemQuyen()` | Chỉ Admin; dừng cơ cấu, hạ/xóa chủ cũ rồi chuyển owner sang Admin. |
| `thoatDieuKhien()` | Chỉ chủ lái hợp lệ; dừng cơ cấu và giải phóng phiên. |
| `yeuCauDungKhanCap()` | Chỉ Admin hoặc chủ lái; khóa E-STOP và dừng cơ cấu. |
| `moKhoaDungKhanCap()` | Chỉ Admin với PIN đúng mới gỡ khóa. |
| `laySuKienPhienDaTrong()` | Lấy và xóa cờ sự kiện phiên trống một lần. |
| `dangDungKhanCap()` | Đọc trạng thái E-STOP. |
| `dangMatKetNoi()` | Đọc trạng thái owner đang mất kết nối. |
| `layIdNguoiDangDieuKhien()` | Trả owner ID hoặc 0 nếu phiên trống. |
| `layIdClientDaXacThuc()` | Trả ID slot đang xác thực/hoạt động, phục vụ broadcast. |
| `layMsTuNhipTimCuoi()` | Trả thời gian từ heartbeat gần nhất; clamp về 0 nếu hiệu số có dấu không dương. |
| `timClient()` | Tìm vị trí slot theo ID. |
| `timChoTrong()` | Tìm slot role chưa xác thực. |
| `dungCoCau()` | Dừng ngay motor và đặt vận tốc tay gắp về 0, giữ góc Servo. |
| `giaiPhongChuLai()` | Hạ owner còn online về Viewer hoặc xóa slot đã disconnect; đặt phiên trống và tạo event. |

### `DieuKhienDongCo`

| Hàm | Vai trò |
|---|---|
| `DieuKhienDongCo()` | Giá trị ban đầu: dừng, cấp số 2, hệ số cân bằng 1.0. |
| `khoiTao()` | Cấu hình chân chiều, kênh PWM 20 kHz/8 bit và duty 0. |
| `datLenh()` | Clamp ga/lái/xoay, chọn cấp số; trộn spin hoặc ô tô; áp cấp số/cân bằng và giới hạn mục tiêu. |
| `datHeSoCanBang()` | Kiểm tra hệ số 0.5–1.5, lưu RAM và tính lại mục tiêu hiện tại. |
| `capNhat()` | Mỗi 20 ms ramp hai bánh và cập nhật chiều/PWM. |
| `dungNgay()` | Bỏ qua ramp, đặt mục tiêu/hiện tại/PWM về 0 và hai chân chiều LOW. |
| `layTocDoTrai()` / `layTocDoPhai()` | Đọc tốc độ lệnh sau ramp, có dấu. |
| `layGa()` / `layLai()` / `layXoay()` | Đọc trục người dùng cuối cùng được nhận. |
| `layPwmTrai()` / `layPwmPhai()` | Đọc duty PWM đang xuất. |
| `layCapSo()` | Đọc cấp số hiện hành. |
| `layHeSoCanBangTrai()` / `layHeSoCanBangPhai()` | Đọc hệ số RAM từng bánh. |
| `tinhHeSoCapSo()` | Chọn hệ số 0.45, 0.75 hoặc 1.0. |
| `lamMuot()` | Dịch tốc độ hiện tại tối đa 12 điểm về mục tiêu. |
| `capNhatMotDongCo()` | Chọn chiều theo dấu, tính PWM 75–255; gần 0 thì đặt PWM 0. |

### `DieuKhienTayGap`

| Hàm | Vai trò |
|---|---|
| `DieuKhienTayGap()` | Góc khởi động 45°, giới hạn 0–90°, vận tốc bằng 0. |
| `khoiTao()` | Cấp timer Servo, gắn chân 18/50 Hz, xuất góc khởi động. |
| `datVanToc()` | Clamp vận tốc vào `[-100,100]`, áp vùng chết 8 và tùy chọn đảo chiều. |
| `dungTaiCho()` | Đặt vận tốc bằng 0 mà không đổi góc hiện tại. |
| `datGioiHanGoc()` | Xác minh miền 0–90, thứ tự kẹp/mở và góc hiện tại còn trong giới hạn mới. |
| `capNhat()` | Mỗi 20 ms tính vận tốc phi tuyến, cập nhật và clamp góc, xuất micro giây. |
| `layGocHienTai()` | Trả góc lệnh hiện tại. |
| `layVanToc()` | Trả vận tốc tay gắp đã chuẩn hóa. |
| `layGocKep()` / `layGocMo()` | Trả giới hạn góc RAM. |
| `doiGocSangXung()` | Ánh xạ góc 0–180° sang dải xung 500–2400 µs; giới hạn cơ khí bên ngoài vẫn là 0–90°. |

## 11. Tra cứu hàm giao diện Web

`giaoDien.js` là script thường, không dùng framework. `phanTu` giữ tham chiếu DOM, `trangThaiDieuKhien` giữ state client và `cacTruc` ánh xạ bốn trục `ga`, `lai`, `xoay`, `vanTocGap`.

### Quyền, thông báo và trạng thái hiển thị

| Hàm | Vai trò |
|---|---|
| `laSocketMo()` | Xác nhận WebSocket đang mở. |
| `laAdmin()` | Kiểm tra role cục bộ là `QUAN_TRI`. |
| `dangLaChuLai()` | So ID client với ID owner trong telemetry. |
| `coTheDieuKhien()` | Gộp điều kiện socket, ID, role, owner và E-STOP để mở/khóa cần. |
| `tenVaiTro()` | Đổi mã role thành nhãn tiếng Việt. |
| `hienThiToast()` | Cập nhật thông báo ngắn và tạo toast tự mất sau 4,2 giây; giữ tối đa 3 toast. |
| `guiJson()` | Chỉ serialize/send nếu socket đang mở. |
| `capNhatTrangThaiKetNoi()` | Cập nhật nhãn và class trạng thái kết nối. |
| `capNhatHud()` | Đồng bộ mạng, role, owner, quyền bấm nút và trạng thái khóa các trục/cấp số. |
| `capNhatPing()` | Hiển thị RTT Pong, màu theo ngưỡng <100, <500 hoặc cao hơn; tooltip kèm tuổi heartbeat. |
| `capNhatTrangThaiRobot()` | Đổi mã trạng thái robot thành nhãn giao diện và class màu. |
| `capNhatDongHo()` | Vẽ kim/tốc độ bánh, PWM, góc Servo và hai càng minh họa. |

### Giá trị cần điều khiển, gửi lệnh và nhận telemetry

| Hàm | Vai trò |
|---|---|
| `layGiaTriTruc()` | Đọc giá trị trục từ client state. |
| `datGiaTriTruc()` | Clamp `[-100,100]`, cập nhật UI/HUD và yêu cầu gửi lệnh. |
| `tinhHanhTrinhCan()` | Tính hành trình tay nắm theo kích thước slider hiện tại. |
| `capNhatGiaTriCanGat()` | Cập nhật vị trí tay nắm, `aria-valuenow`, số hiển thị hoặc góc vô lăng. |
| `guiDieuKhien()` | Gửi gói đủ 5 trường; gom lệnh thường theo khoảng 45 ms, lệnh khẩn/gửi ngay bỏ qua trì hoãn. |
| `guiNhipTim()` | Gửi `nhip_tim` kèm đồng hồ client. |
| `capNhatTheoTrangThai()` | Nhận telemetry, đồng bộ tốc độ/PWM/góc/cấp số/owner/E-STOP rồi cập nhật hiển thị. |
| `xuLyXacThucKetQua()` | Lưu role/ID sau xác thực; đóng hộp thoại hoặc giữ lại để báo lỗi. |
| `xuLyThongDiep()` | Dispatch `xac_thuc_ket_qua`, `pong`, `trang_thai`, thông báo/lỗi và kết quả cấu hình. |

### Socket và đăng nhập

| Hàm | Vai trò |
|---|---|
| `moSocket()` | Mở `/ws` cùng host; khi `open` gửi xác thực; gắn listener message/error/close và lịch reconnect. |
| `capNhatTruongMaPin()` | Bật/tắt và đặt required cho PIN tùy role Viewer hay role có PIN. |
| `moHopDangNhap()` | Điền role hiện tại/mặc định và mở dialog đăng nhập. |
| `xuLyBamGuiDangNhap()` | Kiểm tra PIN, lưu yêu cầu; nếu đang có socket thì nhả quyền (nếu owner), đóng và kết nối lại theo role mới. |

Khi socket đóng bất thường, UI xóa state owner/quyền và đặt cần về 0 rồi thử lại sau 2 giây. Khi đổi role, socket mới được mở sau 120 ms; nếu đang là owner, UI gửi `thoat_dieu_khien` rồi chờ 80 ms trước khi đóng socket cũ.

### Pointer, vô lăng và đổi chế độ lái

| Hàm | Vai trò |
|---|---|
| `dungTatCaCanGat()` | Hủy timer, pointer capture và phím đang giữ; đặt mọi trục về 0; tùy tham số có gửi lệnh hay cập nhật khóa. |
| `layGocVoLangTuSuKien()` | Tính góc pointer so với tâm; trả `null` trong vùng chết 18% quanh tâm còi. |
| `layChenhLechGocVoLang()` | Rút gọn delta góc về `[-180,180]` để không nhảy khi qua ranh giới. |
| `layGiaTriTheoViTri()` | Đổi tọa độ pointer thành giá trị ngang/dọc; vô lăng dùng delta góc riêng. |
| `xuLyPointerXuong()` | Kiểm tra quyền/đa điểm, bắt pointer; khởi tạo mốc vô lăng hoặc đặt giá trị slider. |
| `xuLyPointerDiChuyen()` | Cập nhật trục; ở vùng tâm vô lăng xóa mốc góc để qua tâm không cộng nhầm 180°. |
| `xuLyPointerKetThuc()` | Xóa pointer capture và đưa trục tương ứng về 0 khi up/cancel/lost capture. |
| `ganSuKienCanGat()` | Gắn `pointerdown/move/up/cancel/lostpointercapture` cho 4 trục. |
| `datKieuLai()` | Chuyển giữa vô lăng và thanh ngang, cập nhật class/ARIA/ghi chú, lưu `kieuLaiRobot` vào localStorage. |

Vô lăng giới hạn hình ảnh ±135°; cả vô lăng và thanh ngang đều điều khiển cùng trường `lai`. `xoay` là thanh riêng để quay tại chỗ.

### Bàn phím và cấp số

| Hàm | Vai trò |
|---|---|
| `datGiaTriTheoPhim()` | Tính giá trị âm/dương theo tập phím đang giữ; không ghi đè trục đang bị pointer điều khiển. |
| `capNhatDieuKhienBanPhim()` | Ánh xạ WASD/mũi tên, Z/C và Q/E/Shift thành bốn trục. |
| `layPhimDieuKhien()` | Đổi `KeyboardEvent.code` sang tên phím chuẩn. |
| `xuLyPhimXuong()` | Bỏ qua ô nhập; chặn cuộn phím điều khiển; xử lý E-STOP, cấp số và giữ phím. |
| `xuLyPhimLen()` | Bỏ phím khỏi tập đang giữ, cập nhật trục và gửi lệnh ngay. |
| `datCapSo()` | Chỉ nhận số 1/2/3 khi có quyền, đồng bộ highlight và gửi lệnh. |

### E-STOP, cấu hình và quyền

| Hàm | Vai trò |
|---|---|
| `xuLyNutEstop()` | Gửi E-STOP hoặc gửi `mo_khoa`; hỏi PIN nếu client Admin chưa có PIN dùng cho mở khóa. |
| `moCaiDatRam()` | Mở dialog cấu hình nếu socket đang mở và client là Admin. |
| `xuLyLuuCaiDat()` | Kiểm tra miền hệ số/góc, góc Servo hiện tại, rồi gửi `cau_hinh_ram`. |
| `xuLyNhanQuyen()` | Gửi `nhan_quyen` nếu đang ở trạng thái chờ và owner trống. |
| `xuLyChiemQuyen()` | Gửi `chiem_quyen` nếu là Admin chưa phải owner. |
| `xuLyNhaQuyen()` | Đặt các cần về 0 và gửi `thoat_dieu_khien` nếu là owner. |

### Focus, fullscreen và khởi tạo giao diện

| Hàm | Vai trò |
|---|---|
| `xuLyMatTieuDiem()` | Dừng toàn bộ trục khi tab/window mất focus. |
| `dangToanManHinh()` | Kiểm tra trạng thái Fullscreen tiêu chuẩn hoặc WebKit. |
| `capNhatNutToanManHinh()` | Đổi nhãn nút vào/thoát fullscreen. |
| `xuLyToanManHinh()` | Yêu cầu/thoát fullscreen; báo toast nếu trình duyệt không hỗ trợ hoặc từ chối. |
| `capNhatSauThayDoiToanManHinh()` | Cập nhật nhãn fullscreen và tính lại hình học cần gạt. |
| `ganSuKienGiaoDien()` | Nối sự kiện cho dialog, nút, bàn phím, focus, resize và fullscreen. |
| `khoiTaoGiaoDien()` | Nối sự kiện, đọc chế độ lái lưu trong localStorage, đồng bộ UI ban đầu và bắt đầu bộ heartbeat 300 ms. |

## 12. Cách lần theo lỗi và sửa dự án

### Triệu chứng → nơi đọc đầu tiên

| Triệu chứng | Lần theo thứ tự |
|---|---|
| Không thấy SSID/IP | `CauHinhPhanCung.h` → `QuanLyMang::khoiTao()` → `batDiemTruyCap()` → Serial startup. |
| Trang HTTP lỗi/không tải file | `MayChuWeb::khoiTao()` → `LittleFS.begin(false)` → `guiTepTinh()` → build/nạp LittleFS. |
| WebSocket mở nhưng auth lỗi | `giaoDien.js::moSocket()` → `XuLyGiaoThuc::xuLyGoi()` nhánh `xac_thuc` → `QuanLyPhien::xacThuc()`. |
| UI khóa cần hoặc `khong_co_quyen_dieu_khien` | `capNhatHud()` → `coTheDieuKhien()` → telemetry owner/role → `QuanLyPhien::coQuyenDieuKhien()`. |
| Xe ngừng đột ngột | kiểm tra heartbeat, event disconnect, `QuanLyPhien::capNhat()`, sau đó `dungCoCau()`. |
| Xe không quay/dừng theo giá trị mong đợi | `giaoDien.js` gửi `ga/lai/xoay` → `XuLyGiaoThuc` validate → `DieuKhienDongCo::datLenh()`. |
| Tay gắp không nhúc nhích/đi sai chiều | `vanTocGap` → vùng chết/`DAO_CHIEU_TAY_GAP` → góc giới hạn → `doiGocSangXung()` và dây Servo. |
| Viewer/Admin/Operator nhầm quyền | `xacThuc()`, `nhanQuyen()`, `chiemQuyen()`, `thoatDieuKhien()` và thông báo `idNguoiDangDieuKhien`. |

### Quy trình thêm tính năng

1. Xác định tính năng thuộc UI, protocol, RBAC, cơ cấu hay mạng.
2. Nếu thêm lệnh từ client: định nghĩa trường JSON rõ ràng, kiểm tra bằng `chiCoTruong()` và kiểm tra kiểu/miền ở `XuLyGiaoThuc::xuLyGoi()`.
3. Giữ quyền và session trong `QuanLyPhien`; không để UI tự quyết định quyền.
4. Cập nhật dữ liệu cơ cấu qua public method của `DieuKhienDongCo`/`DieuKhienTayGap`; không ghi GPIO từ callback mạng.
5. Nếu có trạng thái mới, bổ sung telemetry, ánh xạ UI và tài liệu use case.
6. Kiểm tra JavaScript bằng `node --check web\giaoDien.js`; build firmware `pio run -e robot_mini`; build UI `pio run -e robot_mini --target buildfs`.
7. Chỉ nạp firmware khi C++/cấu hình firmware thay đổi; chỉ nạp `uploadfs` khi file trong `web/` thay đổi.

## 13. Giới hạn cần nhớ

- Không có encoder, cảm biến lực hoặc cảm biến vị trí độc lập; tốc độ/góc trên giao diện là lệnh hoặc trạng thái nội bộ.
- E-STOP là lệnh mạng, không phải công tắc vật lý.
- HTTP/WS không TLS; không expose cổng ra Internet.
- PIN mẫu hiện được đặt trong `CauHinhPhanCung.h`; thay PIN trước khi dùng trong mạng không tin cậy.
- Hệ thống có tối đa 4 client WebSocket; hàng đợi nhỏ nên client có thể nhận `hang_xu_ly_day` nếu gửi nhanh hơn tốc độ xử lý.
- Cấu hình RAM mất sau reboot; browser chỉ lưu chế độ lái, không lưu PIN trong localStorage.
