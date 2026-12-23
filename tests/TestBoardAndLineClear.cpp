#include "TestFramework.h"
#include "board/Board.h"
#include "managers/ScoreManager.h"

namespace tetris::testing {

void registerGroup3BoardLineTests() {
    // TC-10: Clear 1, 2, 3 Lines & Gravity Shift
    TestRegistry::add("TC-10", "Group 3: Line Clear & Matrix", "Xoa 1, 2, 3 hang & don hang", []() -> std::string {
        ScoreManager sm;
        Board board(&sm, nullptr);
        board.clearGridForTest();

        // Sentinel block at row 16, col 2; fill rows 17, 18, 19 completely
        board.setCellForTest(16, 2, PieceType::T);
        for (int r = 17; r <= 19; ++r) {
            for (int c = 0; c < BOARD_COLS; ++c) {
                board.setCellForTest(r, c, PieceType::S);
            }
        }
        int cleared = board.clearFullLines();
        TETRIS_ASSERT_EQ(cleared, 3, "Cleared 3 full rows simultaneously");
        TETRIS_ASSERT_EQ(board.getCell(19, 2), static_cast<int>(PieceType::T), "Sentinel row 16 shifted down 3 rows to 19");
        TETRIS_ASSERT_EQ(board.getCell(16, 2), 0, "Old row 16 cleared");

        int pts = sm.addLines(cleared);
        TETRIS_ASSERT_EQ(pts, 500, "Triple line clear at Lv1 awards 500 pts");
        return "Verified 1-3 line clear and exact downward row compaction.";
    });

    // TC-11: Clear 4 Lines (Tetris! Bonus 800 x Level + Banner)
    TestRegistry::add("TC-11", "Group 3: Line Clear & Matrix", "Xoa 4 hang (Tetris! 800 x Level)", []() -> std::string {
        ScoreManager sm;
        Board board(&sm, nullptr);
        board.clearGridForTest();

        // Fill cols 0..8 on rows 16..19, leaving col 9 open for vertical I-piece!
        for (int r = 16; r <= 19; ++r) {
            for (int c = 0; c < 9; ++c) {
                board.setCellForTest(r, c, PieceType::J);
            }
        }

        board.spawnSpecificPieceForTest(PieceType::I, 4, 2);
        board.rotateCW(); // Vertical on col x+2
        while (board.moveHorizontal(1)) {} // Flush right at col 9

        int scoreBefore = sm.getScore();
        int dropped = board.hardDrop();
        int expectedScore = scoreBefore + dropped * 2 + 800 * 1;

        TETRIS_ASSERT_EQ(board.getLastLinesClearedCount(), 4, "4 lines cleared simultaneously");
        TETRIS_ASSERT(board.getTetrisBannerTimer() > 0.0f, "TETRIS! visual celebration banner triggered");
        TETRIS_ASSERT_EQ(sm.getScore(), expectedScore, "Awarded exact 800 * Level Tetris bonus + hard drop points");
        return "4-line Tetris! cleared cleanly with +800*Level bonus and celebration banner.";
    });

    // TC-12: Non-Contiguous (Separated) Line Clears
    TestRegistry::add("TC-12", "Group 3: Line Clear & Matrix", "Xoa cac hang ngat quang (Gravity Fall)", []() -> std::string {
        Board board;
        board.clearGridForTest();

        // Row 15: marker at col 0 (Z)
        // Row 16: FULL
        // Row 17: partial marker at col 4 (O)
        // Row 18: FULL
        // Row 19: partial marker at col 8 (L)
        board.setCellForTest(15, 0, PieceType::Z);
        for (int c = 0; c < BOARD_COLS; ++c) board.setCellForTest(16, c, PieceType::I);
        board.setCellForTest(17, 4, PieceType::O);
        for (int c = 0; c < BOARD_COLS; ++c) board.setCellForTest(18, c, PieceType::I);
        board.setCellForTest(19, 8, PieceType::L);

        int cleared = board.clearFullLines();
        TETRIS_ASSERT_EQ(cleared, 2, "Cleared 2 non-adjacent rows (16 & 18)");
        TETRIS_ASSERT_EQ(board.getCell(19, 8), static_cast<int>(PieceType::L), "Row 19 stayed at row 19");
        TETRIS_ASSERT_EQ(board.getCell(18, 4), static_cast<int>(PieceType::O), "Row 17 dropped 1 row to 18");
        TETRIS_ASSERT_EQ(board.getCell(17, 0), static_cast<int>(PieceType::Z), "Row 15 dropped 2 rows to 17");
        return "Non-contiguous rows cleared and upper blocks compacted accurately.";
    });

    // TC-19: Consecutive Line Clear Combo System
    TestRegistry::add("TC-19", "Group 3: Line Clear & Matrix", "Tinh diem chuoi Combo & ngat chuoi", []() -> std::string {
        ScoreManager sm;
        int first = sm.addLines(1);  // combo = 0 -> 100
        int second = sm.addLines(1); // combo = 1 -> 100 + 50 = 150
        int third = sm.addLines(1);  // combo = 2 -> 100 + 100 = 200
        TETRIS_ASSERT_EQ(first, 100, "1st clear has 0 combo bonus");
        TETRIS_ASSERT_EQ(second, 150, "2nd consecutive clear adds +50*Lv combo");
        TETRIS_ASSERT_EQ(third, 200, "3rd consecutive clear adds +100*Lv combo");

        sm.onPieceLockedWithoutClear();
        TETRIS_ASSERT_EQ(sm.getCombo(), -1, "Non-clearing lock resets combo streak");
        return "Combo streak multiplier (+50 * combo * Level) and reset verified.";
    });
}

} // namespace tetris::testing
