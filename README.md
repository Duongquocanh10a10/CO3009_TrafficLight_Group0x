# HỆ THỐNG ĐÈN GIAO THÔNG 2 TUYẾN ĐƯỜNG TRÊN MẠCH XNUCLEO-F103RB
**Môn học:** Vi Xử Lý – Vi Điều Khiển (CO3009) – Học kỳ 1 (2026–2027)  
**Giảng viên hướng dẫn:** TS. Nguyễn Hòa Hưng  
**Nền tảng phần cứng:** Kit XNUCLEO-F103RB (Vi điều khiển STM32F103RBT6)  
**Repository:** [Duongquocanh10a10/CO3009_TrafficLight_Group0x](https://github.com/Duongquocanh10a10/CO3009_TrafficLight_Group0x)

---

## 1. Thành viên Nhóm & Phân công Nhiệm vụ

| STT | Họ và tên | MSSV | Tài khoản GitHub | Nhánh làm việc chính | Module phụ trách độc quyền | Đóng góp |
| :-: | :--- | :---: | :---: | :---: | :--- | :-: |
| 1 | **Lê Hải Dương** | `[MSSV_A]` | `@YoungLee2554` | `feature/duong-scheduler-input` | `scheduler`, `software_timer`, `button`, `main.c` | 33.3% |
| 2 | **Dương Quốc Anh** | `[MSSV_B]` | `@Duongquocanh10a10` | `feature/hardware-drivers` | File `.ioc`, `traffic_light`, `dht20`, `lcd` | 33.3% |
| 3 | **Nguyễn Huỳnh Gia Bửu** | `[MSSV_C]` | `@iamanwir11` | `feature/fsm-logic` | `global`, `fsm_automatic`, `fsm_manual`, `fsm_tuning` | 33.3% |

---

## 2. Cấu trúc Thư mục Dự án

```text
CO3009_TrafficLight_Group0x/
├── STM32_Traffic_Light_Project/
│   ├── Core/
│   │   ├── Inc/
│   │   │   ├── main.h                  # Header cấu hình chân GPIO từ STM32CubeMX
│   │   │   ├── global.h                # Biến toàn cục, hằng số thời gian và mã trạng thái FSM
│   │   │   ├── scheduler.h             # Bộ lập lịch tác vụ Cooperative Scheduler O(1)
│   │   │   ├── software_timer.h        # Bộ đếm thời gian mềm cho các máy trạng thái
│   │   │   ├── button.h                # Đọc 5 nút nhấn, chống dội 3 mẫu và phát hiện nhấn giữ
│   │   │   ├── traffic_light.h         # Điều khiển 2 module đèn giao thông (D3-D4, D5-D6)
│   │   │   ├── dht20.h                 # Giao tiếp I2C1 đọc cảm biến nhiệt độ & độ ẩm DHT20
│   │   │   ├── lcd.h                   # Giao tiếp I2C1 điều khiển màn hình LCD 16x2
│   │   │   ├── fsm_automatic.h         # Máy trạng thái Chế độ Tự động (Automatic Mode)
│   │   │   ├── fsm_manual.h            # Máy trạng thái Chế độ Bằng tay (Manual Mode - Pha Vàng 3s)
│   │   │   └── fsm_tuning.h            # Máy trạng thái Chế độ Chỉnh thời gian (Tuning Mode)
│   │   └── Src/
│   │       ├── main.c                  # Khởi tạo phần cứng, ngắt TIM2 10ms và vòng lặp Dispatch
│   │       ├── global.c
│   │       ├── scheduler.c
│   │       ├── software_timer.c
│   │       ├── button.c
│   │       ├── traffic_light.c
│   │       ├── dht20.c
│   │       ├── lcd.c
│   │       ├── fsm_automatic.c
│   │       ├── fsm_manual.c
│   │       └── fsm_tuning.c
│   ├── Drivers/                        # Thư viện chuẩn CMSIS và STM32F1xx_HAL_Driver
│   ├── STM32_Traffic_Light_Project.ioc # File cấu hình phần cứng STM32CubeMX
│   └── STM32F103RBTX_FLASH.ld          # Linker Script cho vi điều khiển STM32F103RBT6
├── Detailed_ProjectGroup.md            # Đặc tả chi tiết bài tập lớn
├── Plan_and_Technical_Specification.md # Kế hoạch triển khai & đặc tả kỹ thuật
├── Task_Scheduler.md                   # Bảng phân công nhiệm vụ & checklist 3 thành viên
├── .gitignore                          # Loại trừ thư mục biên dịch (Debug/, Release/, .metadata/...)
└── README.md                           # Tài liệu hướng dẫn build, vận hành và quy chuẩn Git
```

---

## 3. Thông số Phần cứng & Driver Ngoại vi

### 3.1. Ánh xạ chân XNUCLEO-F103RB
* **Đèn giao thông Tuyến 1:** `D3` (`PB3` - `TL1_A`), `D4` (`PB5` - `TL1_B`).
* **Đèn giao thông Tuyến 2:** `D5` (`PB4` - `TL2_A`), `D6` (`PB10` - `TL2_B`).
* **Bảng mã 2-bit điều khiển đèn giao thông (`traffic_light`):**
  * `(A=0, B=0)` → `LIGHT_OFF` (Tắt)
  * `(A=1, B=1)` → `LIGHT_RED` (Đỏ)
  * `(A=1, B=0)` → `LIGHT_AMBER` (Vàng)
  * `(A=0, B=1)` → `LIGHT_GREEN` (Xanh)
* **Nút nhấn:** `D7` (`PA8` - `BTN_1`), `D8` (`PA9` - `BTN_2`), `D9` (`PC7` - `BTN_3`), `D10` (`PB6` - `BTN_4`), On-board `USER` (`PC13` - `BTN_USER`).
* **Bus I2C1 (Remap `PB8/SCL`, `PB9/SDA`):**
  * **Cảm biến DHT20 (`dht20`):** Địa chỉ 7-bit `0x38` (`0x38 << 1`), đọc không chặn (non-blocking) 2 pha để không làm treo Scheduler.
  * **Màn hình LCD 16x2 (`lcd`):** Hỗ trợ tự động dò địa chỉ I2C và phục hồi bus I2C khi bận; tương thích cả module **PCF8574** (`0x27`/`0x3F`/...) và **Grove RGB LCD AIP31068** (`0x3E` + đèn nền `0x62`).

---

## 4. Quy trình Làm việc trên GitHub & Chống Xung đột (Merge Conflict)

### 4.1. Nguyên tắc Phân vùng File (Tuyệt đối tuân thủ)
1. **Mỗi người chỉ sửa file của mình:** Thành viên nào chỉ được phép chỉnh sửa các file `.c/.h` thuộc cột **Module phụ trách độc quyền** ở Mục 1.
2. **Bảo vệ file `.ioc` và `main.c`:**
   * Chỉ **Thành viên B (Dương Quốc Anh)** được phép thay đổi cấu hình trong file `.ioc` và bấm *Generate Code*.
   * Mọi đoạn code viết thêm trong `main.c` bắt buộc phải đặt bên trong cặp thẻ `/* USER CODE BEGIN ... */` và `/* USER CODE END ... */`.
3. **Không commit thay đổi nháp khi test:** Nếu bạn sửa tạm `main.c` để test module cá nhân, hãy chạy lệnh `git checkout -- STM32_Traffic_Light_Project/Core/Src/main.c` trước khi `git commit`.

### 4.2. Các lệnh Git chuẩn hàng ngày cho Thành viên

* **Bước 1 – Clone dự án và tạo nhánh lần đầu:**
  ```bash
  git clone https://github.com/Duongquocanh10a10/CO3009_TrafficLight_Group0x.git
  cd CO3009_TrafficLight_Group0x
  git checkout main
  git checkout -b feature/<ten-nhanh-cua-ban>
  ```

* **Bước 2 – Đồng bộ code mới nhất trước khi làm việc:**
  ```bash
  git checkout main
  git pull origin main
  git checkout feature/<ten-nhanh-cua-ban>
  git merge main
  ```

* **Bước 3 – Commit và đẩy code lên nhánh cá nhân (sau khi Build `Ctrl + B` báo 0 lỗi):**
  ```bash
  git status
  git add STM32_Traffic_Light_Project/Core/Inc/<ten_file>.h STM32_Traffic_Light_Project/Core/Src/<ten_file>.c
  git commit -m "<ten_module>: <mo_ta_ngan_gon_thay_doi>"
  git push -u origin feature/<ten-nhanh-cua-ban>
  ```

* **Bước 4 – Gộp code bằng Pull Request:**
  * Mở GitHub → Tạo **Pull Request (PR)** từ nhánh `feature/...` vào nhánh `main`.
  * Nhờ 1 thành viên khác trong nhóm kiểm tra (Review) và nhấn **Merge Pull Request**.

---

## 5. Hướng dẫn Build và Nạp Chương trình

> ⚠️ **LƯU Ý QUAN TRỌNG VỀ PHẦN CỨNG:**
> Mạch **XNUCLEO-F103RB** sử dụng chip **STM32F103RB**. Khi cấu hình trong file `.ioc`, bắt buộc phải chọn board **NUCLEO-F103RB** và thiết lập **System Core → SYS → Debug: Serial Wire**. Nếu để *No Debug*, mạch sẽ bị khóa cổng nạp SWD sau lần nạp đầu tiên.

1. Mở **STM32CubeIDE** → Chọn **File** → **Open Projects from File System...** → Chọn thư mục `STM32_Traffic_Light_Project`.
2. Nhấn **`Ctrl + B`** (*Project → Build Project*) để biên dịch toàn bộ mã nguồn.
3. Cắm cáp USB kết nối cổng ST-LINK của mạch XNUCLEO-F103RB với máy tính.
4. Nhấn **`F11`** (*Run → Debug*) hoặc nút **Run** màu xanh để nạp chương trình xuống mạch.

---

## 6. Hướng dẫn Vận hành Hệ thống

Sau khi nạp chương trình hoặc nhấn nút Reset màu đen (`B2`), màn hình LCD hiển thị thông báo khởi động trong $1.5\text{ giây}$ rồi tự động vào **Chế độ Tự động (`AUTOMATIC`)** với thông số mặc định: Đỏ = $7\text{s}$, Xanh = $5\text{s}$, Vàng = $2\text{s}$.

* **Nút 1 (`D7 - PA8`):** Chuyển đổi tuần tự giữa 3 chế độ: `AUTOMATIC` → `MANUAL` → `TUNING` → `AUTOMATIC` (Nếu nhấn khi đang ở `TUNING` sẽ hủy thay đổi).
* **Nút 2 (`D8 - PA9`):**
  * Ở chế độ `MANUAL`: Kích hoạt chuyển làn đường (Tự động bật đèn Vàng $3\text{ giây}$ trước khi đảo chiều Xanh/Đỏ).
  * Ở chế độ `TUNING`: Tăng giá trị thời gian đang chọn ($+1\text{s}$), nhấn giữ $>1\text{s}$ để tăng nhanh.
* **Nút 3 (`D9 - PC7`):**
  * Ở chế độ `TUNING`: Giảm giá trị thời gian đang chọn ($-1\text{s}$), nhấn giữ $>1\text{s}$ để giảm nhanh.
* **Nút 4 (`D10 - PB6`):**
  * Ở chế độ `TUNING`: Nhấn lần 1 để xác nhận $T_{\text{Xanh}}$ và chuyển sang chỉnh $T_{\text{Vàng}}$. Nhấn lần 2 để tự động tính $T_{\text{Đỏ}} = T_{\text{Xanh}} + T_{\text{Vàng}}$, lưu cấu hình và quay về chế độ `AUTOMATIC`.
* **Nút USER (`PC13` - Nút màu xanh trên mạch):**
  * Ở chế độ `AUTOMATIC`: Chuyển đổi nội dung hiển thị dòng 2 trên LCD (Môi trường DHT20 ↔ Thông số cài đặt).
  * Ở chế độ `MANUAL`: Reset khẩn cấp về đầu chu kỳ `AUTOMATIC`.
  * Ở chế độ `TUNING`: Khôi phục bộ thời gian mặc định ($7\text{s} - 5\text{s} - 2\text{s}$).

**Link Video Demo hoạt động thực tế:** `[Chèn link YouTube/Google Drive video demo của nhóm tại đây]`
