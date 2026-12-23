# Báo Cáo Kiểm Thử Tự Động Game Tetris OOP

- **Tổng số Test Cases**: 34
- **Số lượng Đạt (PASS)**: 34 / 34 (100.0%)

| Mã TC | Nhóm kiểm thử | Hạng mục | Trạng thái | Thời gian (ms) | Chi tiết kiểm chứng |
| :--- | :--- | :--- | :---: | ---: | :--- |
| **TC-01** | Group 1: Movement & Drop | Di chuyen Trai/Phai & Tuong bien | PASS | 5.25 | Verified exact 1-cell movement and strict [0..9] wall clamping. |
| **TC-02** | Group 1: Movement & Drop | Roi mem (Soft Drop 10x) | PASS | 4.13 | Soft Drop verified at exact 10x normal speed (+10 rows vs +1 row). |
| **TC-03** | Group 1: Movement & Drop | Roi cung (Hard Drop 0 delay) | PASS | 3.49 | Hard Drop landed instantly at y=18 and locked with 0ms delay. |
| **TC-04** | Group 1: Movement & Drop | Gia toc roi theo Level | PASS | 0.04 | Drop interval monotonically accelerates from 1.000s (Lv1) down to 0.000s (Lv20). |
| **TC-05** | Group 2: SRS Rotation & Collision | Xoay co ban CW/CCW quanh tam SRS | PASS | 0.01 | Verified 90-degree CW/CCW SRS rotation for 3x3, 4x4, and 2x2 pieces. |
| **TC-06** | Group 2: SRS Rotation & Collision | Xoay sat tuong trai/phai (SRS I_KICK_TABLE) | PASS | 0.09 | Verified 3x3 & 4x4 I_KICK_TABLE Wall Kicks (1-cell & 2-cell offsets) at both walls. |
| **TC-07** | Group 2: SRS Rotation & Collision | Xoay ap day (Floor Kick) | PASS | 0.02 | Floor Kick lifted rotating piece cleanly above row 19 boundary. |
| **TC-08** | Group 2: SRS Rotation & Collision | Va cham khoi co dinh | PASS | 0.07 | Active piece strictly blocked from penetrating fixed matrix cells. |
| **TC-09** | Group 2: SRS Rotation & Collision | Thoi gian cho khoa (Lock Delay 500ms) | PASS | 0.02 | Verified 500ms Lock Delay timer and slide-reset behavior. |
| **TC-10** | Group 3: Line Clear & Matrix | Xoa 1, 2, 3 hang & don hang | PASS | 1.97 | Verified 1-3 line clear and exact downward row compaction. |
| **TC-11** | Group 3: Line Clear & Matrix | Xoa 4 hang (Tetris! 800 x Level) | PASS | 1.39 | 4-line Tetris! cleared cleanly with +800*Level bonus and celebration banner. |
| **TC-12** | Group 3: Line Clear & Matrix | Xoa cac hang ngat quang (Gravity Fall) | PASS | 0.05 | Non-contiguous rows cleared and upper blocks compacted accurately. |
| **TC-19** | Group 3: Line Clear & Matrix | Tinh diem chuoi Combo & ngat chuoi | PASS | 1.42 | Combo streak multiplier (+50 * combo * Level) and reset verified. |
| **TC-13** | Group 4: Hold, Next & Ghost | Doi khoi (Hold Piece) & Anti-spam | PASS | 0.05 | Hold swap and 1-per-turn anti-spam lock verified. |
| **TC-14** | Group 4: Hold, Next & Ghost | Hang doi xem truoc Next (3) FIFO | PASS | 0.01 | Next-3 queue matches exact FIFO spawn sequence across bag refills. |
| **TC-15** | Group 4: Hold, Next & Ghost | Khoi chieu bong Ghost Piece (0-frame lag) | PASS | 0.03 | Ghost Piece synchronized immediately inside onPieceMoved() with zero frame lag. |
| **TC-20** | Group 4: Hold, Next & Ghost | Cong bang tui 7-Bag & Bo dem Thong Ke | PASS | 0.17 | 700 pieces tested (100 bags): 100% unique bags, max I-drought = 12 (<= 12). |
| **TC-16** | Group 5: Score, Level & File I/O | Tang cap do Level Up moi 10 hang | PASS | 1.52 | Level progression accurately increments every 10 cleared lines. |
| **TC-17** | Group 5: Score, Level & File I/O | Luu & tai bang diem ky luc High Score | PASS | 30.25 | High Score leaderboard serialized to JSON and reloaded in sorted order. |
| **TC-21** | Group 5: Score, Level & File I/O | Cong thuc diem B2B Tetris & Drop Points | PASS | 5.29 | Verified standard Tetris (800*Lv), B2B Tetris (1200*Lv), and drop points. |
| **TC-22** | Group 5: Score, Level & File I/O | Luu tru 100% du lieu trong thu muc Project | PASS | 186.47 | All config, highscores, stats, and 12 WAV assets confirmed inside project data/ folder. |
| **TC-18** | Group 6: Game States & Lifecycle | Xu ly Game Over khi nghen dinh (Block Out) | PASS | 61.63 | Block-out at spawn cleanly triggered GameOverState transition. |
| **TC-23** | Group 6: Game States & Lifecycle | Chuyen doi da hinh 5 trang thai State Pattern | PASS | 142.72 | Verified Menu <-> HighScores, Playing <-> Pause freeze, and Restart flows. |
| **TC-24** | Group 6: Game States & Lifecycle | Audio Pool 8 kenh khong ngat am thanh Tetris Clear | PASS | 166.72 | 6 simultaneous SFX routed across distinct pool channels; TetrisClear uninterrupted. |
| **TC-25** | Group 6: Game States & Lifecycle | Hieu nang 60 FPS & Xuat anh chup UI thuc te | PASS | 1247.85 | 600 frames executed in 0.156ms; exported 10 Direct2D HUST UI PNG screenshots (Classic + Blitz). |
| **TC-26** | Group 6: Game States & Lifecycle | Giao dien & Logo Dai hoc Bach Khoa Ha Noi (HUST) | PASS | 240.09 | Verified HUST Crimson (#CE1628) & Gold (#F3C108) theme, logo, wordmark, and window icon. |
| **TC-27** | Group 6: Game States & Lifecycle | Tuong tac Click Chuot tren Menu / Pause / GameOver | PASS | 185.98 | Mouse click hitboxes verified across Menu, ModeSelect, HighScores, and Pause overlays. |
| **TC-28** | Group 7: Blitz Mode | Chon che do Co dien & Blitz 90/120/150/180s | PASS | 206.69 | Verified Classic and Blitz (90s, 120s, 150s, 180s) selection via ModeSelectState. |
| **TC-29** | Group 7: Blitz Mode | Khoa toc do roi muc cao nhat trong Blitz | PASS | 2.14 | Blitz speed strictly locked at Level 20 curve; Classic speed untouched. |
| **TC-30** | Group 7: Blitz Mode | Bo dem nguoc Blitz, dong bang Pause & ket thuc TimeUp | PASS | 56.50 | Blitz countdown, pause freeze, and TimeUp transition verified. |
| **TC-31** | Group 7: Blitz Mode | Luu tach biet High Score Co dien / Blitz & tuong thich cu | PASS | 39.60 | Separated Classic/Blitz leaderboards and legacy JSON backward compatibility verified. |
| **TC-32** | Group 7: Blitz Mode | Nap thanh Frenzy, kich hoat x2 diem & tu xa | PASS | 4.73 | Frenzy twin-meter charge, overdrive activation, 2x score, and decay verified. |
| **TC-33** | Group 7: Blitz Mode | Power-Up Magnet, Time Shift (+5s) & Super 7 | PASS | 199.84 | Magnet gravity pull, Time Shift +5s, and Super 7 blast verified. |
| **TC-34** | Group 7: Blitz Mode | Hold 2 khoi xoay vong & Dem nguoc 3-2-1 Blitz | PASS | 186.78 | Blitz 3-2-1 start countdown and 2-slot Hold cycle with power-ups verified. |
