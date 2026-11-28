# Game Tetris OOP (C++20 • Direct2D • Multi-Channel Audio)

Sản phẩm đồ án môn **Lập trình Hướng đối tượng (OOP)** — **Nhóm 81**, tuân thủ quy chuẩn **Tetris Guideline** (7-Bag Randomizer, Super Rotation System với bảng bù tường 5 bước riêng cho khối `I`, Ghost Piece 0-frame lag, Hold Queue, Lock Delay 500ms, Điểm Combo & Back-to-Back Tetris, và Âm thanh đa kênh 8 luồng).

---

## 1. Cấu trúc thư mục dự án

Toàn bộ mã nguồn, dữ liệu trò chơi, tài nguyên âm thanh, bộ kiểm thử tự động, hệ thống slide LaTeX Beamer và gói cài đặt đều được lưu trữ khép kín trong thư mục dự án:

- `include/` & `src/`: Mã nguồn C++20 kiến trúc OOP (**State Pattern** & **Factory Method**).
- `data/`: Dữ liệu cục bộ của trò chơi (`config.json`, `highscores.json`, `stats.json`, và `audio/*.wav`).
- `tests/`: Bộ kiểm thử tự động **25 Test Cases** (`TC-01`..`TC-25`) cùng báo cáo `tests/results/test_report.md` và ảnh chụp giao diện `tests/results/screenshots/`.
- `slides/`: Hệ thống file thuyết trình **LaTeX Beamer 16:9** phân tách module, biên dịch trực tiếp bằng **`pdflatex`**.
- `installer/`: Kịch bản đóng gói bộ cài Windows Inno Setup (`TetrisOOP.iss`).
- `releases/`: Các gói xuất bản cuối cùng (`TetrisOOP_Setup.exe`, `TetrisOOP_SourceCode.zip`, `TetrisOOP_Slides_LaTeX.zip`).

---

## 2. Tổ hợp phím điều khiển

| Phím bấm | Chức năng |
| :--- | :--- |
| `←` / `→` (hoặc `A` / `D`) | Di chuyển khối sang Trái / Phải (hỗ trợ DAS/ARR mượt) |
| `↑` hoặc `X` | Xoay thuận chiều kim đồng hồ (`CW` - chuẩn SRS + Wall Kick) |
| `Z` hoặc `Ctrl` | Xoay ngược chiều kim đồng hồ (`CCW` - chuẩn SRS + Wall Kick) |
| `↓` (hoặc `S`) | Rơi mềm (`Soft Drop` nhanh gấp 10 lần + 1 điểm/ô) |
| `Space` | Thả rơi cứng (`Hard Drop` tiếp đất tức thì + 2 điểm/ô) |
| `C` hoặc `Shift` | Giữ/Đổi khối (`Hold Piece` - tối đa 1 lần mỗi lượt) |
| `P` hoặc `Esc` | Tạm dừng (`Pause`) / Quay lại |
| `M` | Bật / Tắt nhanh âm thanh (SFX & BGM) |
| `R` | Chơi lại ván mới nhanh |
| `H` | Mở nhanh bảng xếp hạng `High Score` từ Menu |

---

## 3. Hướng dẫn biên dịch & Chạy kiểm thử

Yêu cầu: **Visual Studio 2022/2026 (C++ Desktop Workload)** và **CMake >= 3.20**.

```powershell
# Biên dịch toàn bộ Game & Bộ kiểm thử tự động (25 Test Cases)
powershell -ExecutionPolicy Bypass -File scripts/build_all.ps1
```

Hoặc biên dịch thủ công bằng CMake:

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
.\build\TetrisTests.exe
.\build\TetrisOOP.exe
```

---

## 4. Biên dịch Slide thuyết trình (`pdfLaTeX`)

Yêu cầu: **MiKTeX** hoặc **TeX Live** (có `pdflatex` và gói tiếng Việt `vntex`).

```bat
cd slides
build_slides.bat
```
