# BÁO CÁO CẬP NHẬT GIAO DIỆN ĐẠI HỌC BÁCH KHOA HÀ NỘI (HUST) & KIỂM THỬ TÍNH NĂNG GAME TETRIS OOP

- **Dự án**: Game Tetris OOP (C++20 • Direct2D • DirectWrite • WIC • WinMM 8-Channel Audio)
- **Đơn vị / Nhóm thực hiện**: Nhóm 81 — Đại học Bách Khoa Hà Nội (HUST)
- **Sinh viên**: Nguyễn Vũ Hoàng (`202418903`) — Nguyễn Nhất Phong (`202418959`)
- **Giảng viên hướng dẫn**: TS. Trần Ngọc Thăng
- **Ngày nghiệm thu**: 23/12/2026

---

## 1. Tổng quan mục tiêu nâng cấp giao diện (HUST Brand Identity)

Đợt nâng cấp này chuyển đổi toàn diện diện mạo thị giác của trò chơi **Game Tetris OOP** từ giao diện xanh đen cũ (*Deep Slate `#0B1220`*) sang hệ thống nhận diện thương hiệu chính thức của **Đại học Bách Khoa Hà Nội (Hanoi University of Science and Technology — HUST)**, đồng thời đảm bảo độ tương phản chuẩn mực cho cả 7 khối màu **Tetris Guideline**:

1. **Tích hợp Logo Đại học Bách Khoa Hà Nội chính thức**:
   - Biểu trưng **Logo Bách Khoa** (ngôi sao vàng trên nền đỏ, chiếc compa gắn tâm bánh răng công nghiệp, cuốn sách mở rộng mang dòng chữ `ĐẠI HỌC BÁCH KHOA`) và chữ hiệu **`HUST`** được chuẩn hóa ở định dạng PNG 32-bit RGBA (`data/hust_logo.png`, `data/hust_wordmark.png`), nhúng dự phòng trực tiếp vào mã nguồn C++ (`include/ui/HustLogoData.h`) và đóng gói thành biểu tượng cửa sổ đa phân giải (`data/hust_icon.ico`, nhúng qua `src/TetrisOOP.rc`).
   - Sử dụng bộ lọc lấy mẫu vùng **WIC Fant Resampling (`WICBitmapInterpolationModeFant`)** tạo sẵn 2 mức mipmap (`96×144` và `180×270`) giúp Logo Bách Khoa hiển thị sắc nét tuyệt đối ở mọi kích thước mà không bị răng cưa khi co giãn cửa sổ.
2. **Hệ thống màu nền & Bảng màu Đỏ Bách Khoa – Vàng Ánh Kim**:
   - Áp dụng đúng mã màu quy chuẩn theo *Sổ tay hệ thống nhận diện thương hiệu ĐHBK Hà Nội*:
     - **Đỏ Bách Khoa chủ đạo (`HUST_RED`)**: `#CE1628` (`RGB(206, 22, 40)`)
     - **Vàng Ánh Kim Bách Khoa (`HUST_GOLD`)**: `#F3C108` (`RGB(243, 193, 8)`)
     - **Trắng Ngà Học Thuật (`HUST_IVORY`)**: `#FFFAF2` (`RGB(255, 250, 242)`)
   - Thiết kế nền chuyển sắc đa tầng (**Multi-layered Crimson-Burgundy Linear Gradients**):
     - Khung nền chính chuyển sắc mượt từ Đỏ Rượu Vang (`#520B17`) xuống Đỏ Hồng Ngọc Sẫm (`#190408`), đi kèm lưới kỹ thuật vàng mờ (`alpha = 4.5%`) và 4 góc viền kiến trúc mạ vàng.
     - Ma trận bàn chơi `10×20` sử dụng nền **Đỏ Đen Obsidian-Garnet (`#110306`)** kèm **Watermark Logo Bách Khoa** chìm chính giữa (`opacity = 9.5%`), giúp tôn nổi hoàn toàn cả 7 khối Tetromino (kể cả khối `Z` đỏ `#FF1744` và khối `L` cam `#FF9100`) với tỷ lệ tương phản `> 8.5 : 1`.
3. **Đồng bộ Thanh tiêu đề gốc Windows 11 & Sửa lỗi Win32 `WM_NCCREATE`**:
   - Phát hiện và khắc phục triệt để lỗi `WM_NCCREATE` trong `GameEngine.cpp` (trước đây trả về `TRUE` trực tiếp thay vì ủy quyền `DefWindowProcW`, khiến thanh tiêu đề cửa sổ Windows bị khuyết chữ).
   - Tích hợp `DwmSetWindowAttribute` nhuộm thanh tiêu đề cửa sổ Windows 11 sang màu **Đỏ Đô Bách Khoa (`#4E0813`)** với chữ tiêu đề vàng ngà **`Game Tetris OOP - Đại học Bách Khoa Hà Nội (HUST • Nhóm 81)`** và biểu tượng **Logo Bách Khoa** trên góc trái cửa sổ & thanh Taskbar.

---

## 2. Bảng thông số kỹ thuật hệ màu UI mới (`include/ui/Theme.h`)

| Thành phần giao diện | Hằng số C++ (`tetris::theme`) | Mã HEX | Giá trị RGB | Vai trò thị giác |
| :--- | :--- | :---: | :---: | :--- |
| **Đỏ Bách Khoa chủ đạo** | `HUST_RED` | `#CE1628` | `(206, 22, 40)` | Màu thương hiệu ĐHBK, nút đang chọn, viền khung chính |
| **Vàng Bách Khoa** | `HUST_GOLD` | `#F3C108` | `(243, 193, 8)` | Viền bàn chơi, tiêu đề bảng, huy hiệu & điểm nhấn ngôi sao |
| **Trắng Ngà Học Thuật** | `HUST_IVORY` | `#FFFAF2` | `(255, 250, 242)` | Nền khung đỡ Logo Bách Khoa & chữ chính độ tương phản cao |
| **Nền ngoài cửa sổ** | `BG_CANVAS` | `#180408` | `(24, 4, 8)` | Vùng đệm Letterbox khi mở rộng cửa sổ Widescreen |
| **Nền khung chính (Gradient)** | `BG_OUTER_TOP` → `BG_OUTER_BOT` | `#520B17` → `#190408` | `(82,11,23)` → `(25,4,8)` | Nền đỏ đô chuyển sắc sang trọng, không gây mỏi mắt |
| **Thanh Header ĐHBK** | `BG_HEADER_TOP` → `BG_HEADER_BOT` | `#981020` → `#5C0914` | `(152,16,32)` → `(92,9,20)` | Dải băng nhận diện `ĐẠI HỌC BÁCH KHOA HÀ NỘI • HUST` |
| **Nền Panel chức năng** | `BG_PANEL` | `#2B0710` | `(43, 7, 16)` | Các bảng `HOLD`, `THỐNG KÊ KHỐI`, `NEXT (3)`, `ĐIỂM SỐ` |
| **Nền ma trận `10×20`** | `BG_BOARD` | `#110306` | `(17, 3, 6)` | Nền tối sâu làm nổi bật 7 khối màu Guideline & Ghost Piece |
| **Lưới ma trận `10×20`** | `GRID_LINE` | `#3B111A` | `(59, 17, 26)` | Đường kẻ ô vuông tông đỏ ruby tinh tế |

---

## 3. Đối chiếu trực quan Trước và Sau khi nâng cấp

### 3.1. Màn hình Menu chính (Trước vs. Sau)

| Giao diện cũ (Deep Slate `#0B1220`) | Giao diện mới (ĐHBK Hà Nội — HUST Edition) |
| :---: | :---: |
| ![Menu cũ](tests/results/screenshots/before_ui/01_menu.png) | ![Menu Bách Khoa mới](tests/results/screenshots/01_menu.png) |

### 3.2. Màn hình Gameplay `10×20` (Trước vs. Sau)

| Giao diện cũ (Deep Slate `#0B1220`) | Giao diện mới (ĐHBK Hà Nội — HUST Edition) |
| :---: | :---: |
| ![Gameplay cũ](tests/results/screenshots/before_ui/02_gameplay.png) | ![Gameplay Bách Khoa mới](tests/results/screenshots/02_gameplay.png) |

---

## 4. Hình ảnh chụp thực tế cửa sổ Game trên Windows 11 (Live In-Game Captures)

Toàn bộ các ảnh dưới đây được chụp trực tiếp từ tiến trình cửa sổ thực tế **`TetrisOOP.exe`** đang vận hành ở tốc độ **60 FPS** trên màn hình Windows 11 (bao gồm cả thanh tiêu đề gốc Windows với biểu tượng Logo Bách Khoa):

### 4.1. Cửa sổ Menu Chính & Tính năng Bật/Tắt Âm thanh (`Phím M` / Click chuột)

| Cửa sổ Menu Chính (`60 FPS`, Âm thanh BẬT) | Kiểm thử tắt nóng Âm thanh (`Phím M` → Lưu `config.json`) |
| :---: | :---: |
| ![Cửa sổ Menu thực tế](tests/results/screenshots/live_ingame/live_01_window_menu.png) | ![Bật tắt âm thanh thực tế](tests/results/screenshots/live_ingame/live_02_audio_toggle.png) |

### 4.2. Cửa sổ Gameplay thực tế & Hiệu ứng Xóa 4 Hàng (`TETRIS! +800 × LEVEL`)

- Kiểm chứng trực tiếp trong phiên chơi: giữ khối `I` vào ô **`★ HOLD (C)`**, xoay khối `J` theo chuẩn **SRS**, hiển thị **Ghost Piece** đồng bộ tức thì bên dưới khối đang rơi, bộ đếm **`★ THỐNG KÊ KHỐI`** tăng theo thời gian thực, hàng đợi **`★ NEXT (3)`**, huy hiệu **`ĐẠI HỌC BÁCH KHOA HÀ NỘI • EST. 1956`** và tốc độ khung hình **`60 FPS`**.

| Cửa sổ Gameplay đang chơi thực tế (`60 FPS`) | Banner ăn mừng xóa 4 hàng liên tiếp (`TETRIS!`) |
| :---: | :---: |
| ![Gameplay thực tế](tests/results/screenshots/live_ingame/live_03_gameplay_live.png) | ![Banner Tetris 4 hàng](tests/results/screenshots/06_tetris_banner.png) |

### 4.3. Chế độ Tạm dừng (`Pause`) & Co giãn cửa sổ động (`Responsive Letterbox Scaling`)

- Kiểm chứng nhấn phím `P` đóng băng ma trận ngay lập tức và kéo giãn cửa sổ lên kích thước rộng **`1162×801` (Widescreen)**: bộ dựng Direct2D tự động căn giữa tỷ lệ khung hình chuẩn mà không làm méo chữ hay biến dạng khối vuông.

| Cửa sổ Tạm dừng (`PauseState`) | Kiểm thử kéo giãn cửa sổ Widescreen (`1162×801`) |
| :---: | :---: |
| ![Cửa sổ Pause thực tế](tests/results/screenshots/live_ingame/live_04_pause_live.png) | ![Kéo giãn cửa sổ Widescreen](tests/results/screenshots/live_ingame/live_05_resized_widescreen.png) |

### 4.4. Màn hình Kết thúc (`Game Over`) & Bảng xếp hạng Bách Khoa (`data/highscores.json`)

- Khi các khối chạm đỉnh ma trận (*Block Out*), trò chơi tự động chuyển sang **`GAME OVER`**, ghi nhận kỷ lục mới của phiên chơi (`NHOM 81 — 000,246 điểm — 2026-12-23 19:19`) xuống tệp `data/highscores.json` và hiển thị ngay trên **`BẢNG XẾP HẠNG BÁCH KHOA`**.

| Cửa sổ Game Over thực tế | Bảng xếp hạng Bách Khoa cập nhật trực tiếp từ phiên chơi |
| :---: | :---: |
| ![Game Over thực tế](tests/results/screenshots/live_ingame/live_06_gameover_live.png) | ![Bảng xếp hạng thực tế](tests/results/screenshots/live_ingame/live_07_highscores_live.png) |

---

## 5. Kết quả Kiểm thử Tính năng & Bộ Test Tự động (27/27 Test Cases — 100% PASS)

Bộ kiểm thử tự động `TetrisTests.exe` đã được mở rộng từ 25 lên **27 Test Cases** (bổ sung **`TC-26`** kiểm định bảng màu/tài nguyên Logo Bách Khoa và **`TC-27`** kiểm định tọa độ click chuột trên toàn bộ các màn hình Overlay):

| Mã TC | Nhóm chức năng | Hạng mục kiểm thử | Kết quả | Thời gian |
| :---: | :--- | :--- | :---: | ---: |
| **TC-01** | Di chuyển & Rơi | Di chuyển Trái/Phải 1 ô & Chặn tường biên `[0..9]` | **PASS** | `0.94 ms` |
| **TC-02** | Di chuyển & Rơi | Rơi mềm (`Soft Drop` nhanh gấp 10 lần + 1 điểm/ô) | **PASS** | `0.70 ms` |
| **TC-03** | Di chuyển & Rơi | Rơi cứng (`Hard Drop` khóa tức thì 0ms delay + 2 điểm/ô) | **PASS** | `0.29 ms` |
| **TC-04** | Di chuyển & Rơi | Đường cong gia tốc rơi đơn điệu từ Level 1 đến Level 20 | **PASS** | `< 0.01 ms` |
| **TC-05** | Xoay SRS & Va chạm | Xoay thuận/ngược `90°` (`CW`/`CCW`) quanh tâm chuẩn SRS | **PASS** | `< 0.01 ms` |
| **TC-06** | Xoay SRS & Va chạm | Xoay sát tường trái/phải với bảng bù `I_KICK_TABLE` 5 bước | **PASS** | `0.02 ms` |
| **TC-07** | Xoay SRS & Va chạm | Xoay áp đáy (`Floor Kick` đẩy khối lên trên hàng 19) | **PASS** | `< 0.01 ms` |
| **TC-08** | Xoay SRS & Va chạm | Ngăn chặn va chạm xuyên qua các khối đã cố định | **PASS** | `0.01 ms` |
| **TC-09** | Xoay SRS & Va chạm | Thời gian chờ khóa `Lock Delay 500ms` & trượt đặt lại bộ đếm | **PASS** | `< 0.01 ms` |
| **TC-10** | Xóa hàng & Ma trận | Xóa 1, 2, 3 hàng đầy & dồn hàng phía trên chính xác | **PASS** | `0.36 ms` |
| **TC-11** | Xóa hàng & Ma trận | Xóa 4 hàng (`TETRIS! +800 × Level`) & kích hoạt Banner vàng-đỏ | **PASS** | `0.29 ms` |
| **TC-12** | Xóa hàng & Ma trận | Xóa các hàng đầy ngắt quãng không liền kề (`Gravity Fall`) | **PASS** | `0.02 ms` |
| **TC-19** | Xóa hàng & Ma trận | Tính điểm chuỗi `Combo` liên tiếp (`+50 × Combo × Level`) | **PASS** | `0.31 ms` |
| **TC-13** | Hold, Next & Ghost | Đổi khối `Hold (C)` & khóa chống spam tối đa 1 lần/lượt | **PASS** | `0.01 ms` |
| **TC-14** | Hold, Next & Ghost | Hàng đợi xem trước `Next (3)` chuẩn FIFO qua các túi khối | **PASS** | `< 0.01 ms` |
| **TC-15** | Hold, Next & Ghost | Khối chiếu bóng `Ghost Piece` đồng bộ tức thì (`0-frame lag`) | **PASS** | `0.01 ms` |
| **TC-20** | Hold, Next & Ghost | Công bằng túi `7-Bag` (700 khối, 100 túi, hạn khối `I <= 12`) | **PASS** | `0.18 ms` |
| **TC-16** | Điểm, Level & Lưu trữ | Tăng cấp độ `Level Up` chính xác sau mỗi 10 hàng đã xóa | **PASS** | `0.31 ms` |
| **TC-17** | Điểm, Level & Lưu trữ | Lưu và tải lại bảng xếp hạng JSON `data/highscores.json` | **PASS** | `35.66 ms` |
| **TC-21** | Điểm, Level & Lưu trữ | Điểm thưởng `Back-to-Back Tetris` (`1200 × Level`) & Drop Points | **PASS** | `1.40 ms` |
| **TC-22** | Điểm, Level & Lưu trữ | Toàn bộ cấu hình, âm thanh, dữ liệu nằm khép kín trong `data/` | **PASS** | `124.73 ms` |
| **TC-18** | Vòng đời & UI HUST | Chuyển trạng thái sang `GameOverState` khi nghẽn đỉnh (*Block Out*) | **PASS** | `13.68 ms` |
| **TC-23** | Vòng đời & UI HUST | Chuyển đổi đa hình 5 trạng thái **State Pattern** & đóng băng khi Pause | **PASS** | `85.72 ms` |
| **TC-24** | Vòng đời & UI HUST | Pool âm thanh 8 kênh độc lập không ngắt nhạc hiệu `Tetris Clear` | **PASS** | `88.67 ms` |
| **TC-25** | Vòng đời & UI HUST | Benchmark 600 frames `>> 60 FPS` & Xuất 6 ảnh PNG giao diện HUST | **PASS** | `231.29 ms` |
| **TC-26** | Vòng đời & UI HUST | **Kiểm chứng mã màu `#CE1628`/`#F3C108` & giải mã WIC Logo Bách Khoa** | **PASS** | `92.18 ms` |
| **TC-27** | Vòng đời & UI HUST | **Kiểm chứng tương tác Click chuột trên Menu, Pause & High Score** | **PASS** | `88.85 ms` |

- **Tổng kết kiểm thử**: **27 / 27 Test Cases ĐẠT (100.0%)** — Hiệu năng vòng lặp thực tế ổn định ở **60 FPS**, đóng gói hoàn chỉnh các bản phát hành trong `releases/` (`TetrisOOP_Setup.exe`, `TetrisOOP_Portable.zip`, `TetrisOOP_SourceCode.zip`, `TetrisOOP_Slides_LaTeX.zip`).
