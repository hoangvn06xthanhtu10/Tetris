# Báo Cáo Kiểm Thử Tự Động Game Tetris OOP

- **Tổng số Test Cases**: 25
- **Số lượng Đạt (PASS)**: 25 / 25 (100.0%)

| Mã TC | Nhóm kiểm thử | Hạng mục | Trạng thái | Thời gian (ms) | Chi tiết kiểm chứng |
| :--- | :--- | :--- | :---: | ---: | :--- |
| **TC-01** | Group 1: Movement & Drop | Di chuyen Trai/Phai & Tuong bien | PASS | 2.09 | Verified exact 1-cell movement and strict [0..9] wall clamping. |
| **TC-02** | Group 1: Movement & Drop | Roi mem (Soft Drop 10x) | PASS | 2.14 | Soft Drop verified at exact 10x normal speed (+10 rows vs +1 row). |
| **TC-03** | Group 1: Movement & Drop | Roi cung (Hard Drop 0 delay) | PASS | 1.08 | Hard Drop landed instantly at y=18 and locked with 0ms delay. |
| **TC-04** | Group 1: Movement & Drop | Gia toc roi theo Level | PASS | 0.01 | Drop interval monotonically accelerates from 1.000s (Lv1) down to 0.000s (Lv20). |
| **TC-05** | Group 2: SRS Rotation & Collision | Xoay co ban CW/CCW quanh tam SRS | PASS | 0.00 | Verified 90-degree CW/CCW SRS rotation for 3x3, 4x4, and 2x2 pieces. |
| **TC-06** | Group 2: SRS Rotation & Collision | Xoay sat tuong trai/phai (SRS I_KICK_TABLE) | PASS | 0.03 | Verified 3x3 & 4x4 I_KICK_TABLE Wall Kicks (1-cell & 2-cell offsets) at both walls. |
| **TC-07** | Group 2: SRS Rotation & Collision | Xoay ap day (Floor Kick) | PASS | 0.02 | Floor Kick lifted rotating piece cleanly above row 19 boundary. |
| **TC-08** | Group 2: SRS Rotation & Collision | Va cham khoi co dinh | PASS | 0.02 | Active piece strictly blocked from penetrating fixed matrix cells. |
| **TC-09** | Group 2: SRS Rotation & Collision | Thoi gian cho khoa (Lock Delay 500ms) | PASS | 0.01 | Verified 500ms Lock Delay timer and slide-reset behavior. |
| **TC-10** | Group 3: Line Clear & Matrix | Xoa 1, 2, 3 hang & don hang | PASS | 1.20 | Verified 1-3 line clear and exact downward row compaction. |
| **TC-11** | Group 3: Line Clear & Matrix | Xoa 4 hang (Tetris! 800 x Level) | PASS | 1.09 | 4-line Tetris! cleared cleanly with +800*Level bonus and celebration banner. |
| **TC-12** | Group 3: Line Clear & Matrix | Xoa cac hang ngat quang (Gravity Fall) | PASS | 0.02 | Non-contiguous rows cleared and upper blocks compacted accurately. |
| **TC-19** | Group 3: Line Clear & Matrix | Tinh diem chuoi Combo & ngat chuoi | PASS | 1.20 | Combo streak multiplier (+50 * combo * Level) and reset verified. |
| **TC-13** | Group 4: Hold, Next & Ghost | Doi khoi (Hold Piece) & Anti-spam | PASS | 0.02 | Hold swap and 1-per-turn anti-spam lock verified. |
| **TC-14** | Group 4: Hold, Next & Ghost | Hang doi xem truoc Next (3) FIFO | PASS | 0.00 | Next-3 queue matches exact FIFO spawn sequence across bag refills. |
| **TC-15** | Group 4: Hold, Next & Ghost | Khoi chieu bong Ghost Piece (0-frame lag) | PASS | 0.01 | Ghost Piece synchronized immediately inside onPieceMoved() with zero frame lag. |
| **TC-20** | Group 4: Hold, Next & Ghost | Cong bang tui 7-Bag & Bo dem Thong Ke | PASS | 0.09 | 700 pieces tested (100 bags): 100% unique bags, max I-drought = 12 (<= 12). |
| **TC-16** | Group 5: Score, Level & File I/O | Tang cap do Level Up moi 10 hang | PASS | 1.07 | Level progression accurately increments every 10 cleared lines. |
| **TC-17** | Group 5: Score, Level & File I/O | Luu & tai bang diem ky luc High Score | PASS | 20.09 | High Score leaderboard serialized to JSON and reloaded in sorted order. |
| **TC-21** | Group 5: Score, Level & File I/O | Cong thuc diem B2B Tetris & Drop Points | PASS | 1.05 | Verified standard Tetris (800*Lv), B2B Tetris (1200*Lv), and drop points. |
| **TC-22** | Group 5: Score, Level & File I/O | Luu tru 100% du lieu trong thu muc Project | PASS | 5.61 | All config, highscores, stats, and 12 WAV assets confirmed inside project data/ folder. |
| **TC-18** | Group 6: Game States & Lifecycle | Xu ly Game Over khi nghen dinh (Block Out) | PASS | 18.10 | Block-out at spawn cleanly triggered GameOverState transition. |
| **TC-23** | Group 6: Game States & Lifecycle | Chuyen doi da hinh 5 trang thai State Pattern | PASS | 4.20 | Verified Menu <-> HighScores, Playing <-> Pause freeze, and Restart flows. |
| **TC-24** | Group 6: Game States & Lifecycle | Audio Pool 8 kenh khong ngat am thanh Tetris Clear | PASS | 1.75 | 6 simultaneous SFX routed across distinct pool channels; TetrisClear uninterrupted. |
| **TC-25** | Group 6: Game States & Lifecycle | Hieu nang 60 FPS & Xuat anh chup UI thuc te | PASS | 123.77 | 600 frames executed in 0.070ms; exported 4 Direct2D PNG screenshots. |
