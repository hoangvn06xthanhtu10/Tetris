#include "TestFramework.h"
#include "board/Board.h"
#include "managers/ScoreManager.h"

namespace tetris::testing {

void registerGroup1MovementTests() {
    // TC-01: Move Left/Right & Wall Boundaries
    TestRegistry::add("TC-01", "Group 1: Movement & Drop", "Di chuyen Trai/Phai & Tuong bien", []() -> std::string {
        ScoreManager sm;
        Board board(&sm, nullptr);
        board.clearGridForTest();
        board.spawnSpecificPieceForTest(PieceType::T, 3, 2);

        TETRIS_ASSERT(board.moveHorizontal(-1), "Move left 1 cell should succeed");
        TETRIS_ASSERT_EQ(board.getCurrentPiece()->getX(), 2, "X should be 2");
        TETRIS_ASSERT(board.moveHorizontal(1), "Move right 1 cell should succeed");
        TETRIS_ASSERT_EQ(board.getCurrentPiece()->getX(), 3, "X should return to 3");

        // Move all the way to left wall (x = 0 for T in state 0)
        int stepsLeft = 0;
        while (board.moveHorizontal(-1)) ++stepsLeft;
        TETRIS_ASSERT_EQ(board.getCurrentPiece()->getX(), 0, "T piece stops flush at left wall x=0");
        TETRIS_ASSERT(!board.moveHorizontal(-1), "Cannot cross left boundary");

        // Move all the way to right wall (x = 7 -> cols 7,8,9)
        while (board.moveHorizontal(1)) {}
        TETRIS_ASSERT_EQ(board.getCurrentPiece()->getX(), 7, "T piece stops flush at right wall x=7");
        TETRIS_ASSERT(!board.moveHorizontal(1), "Cannot cross right boundary");
        return "Verified exact 1-cell movement and strict [0..9] wall clamping.";
    });

    // TC-02: Soft Drop (10x gravity speed + 1pt/cell)
    TestRegistry::add("TC-02", "Group 1: Movement & Drop", "Roi mem (Soft Drop 10x)", []() -> std::string {
        ScoreManager sm;
        Board normalBoard(&sm, nullptr);
        normalBoard.clearGridForTest();
        normalBoard.spawnSpecificPieceForTest(PieceType::O, 4, 0);

        ScoreManager smSoft;
        Board softBoard(&smSoft, nullptr);
        softBoard.clearGridForTest();
        softBoard.spawnSpecificPieceForTest(PieceType::O, 4, 0);
        softBoard.setSoftDrop(true);

        // Level 1 official Guideline interval = 1.00s -> Soft drop interval = 0.10s (exact 10x faster)
        const float lv1Interval = sm.getDropSpeed();
        normalBoard.update(lv1Interval + 0.001f);
        softBoard.update(lv1Interval + 0.001f);

        TETRIS_ASSERT_EQ(normalBoard.getCurrentPiece()->getY(), 1, "Normal drop falls 1 cell in 1 base interval");
        TETRIS_ASSERT_EQ(softBoard.getCurrentPiece()->getY(), 10, "Soft drop falls 10 cells in 1 base interval (10x)");
        TETRIS_ASSERT_EQ(smSoft.getScore(), 10, "Soft drop awards 1pt per cell");
        return "Soft Drop verified at exact 10x normal speed (+10 rows vs +1 row).";
    });

    // TC-03: Hard Drop (instant landing + 0 delay lock)
    TestRegistry::add("TC-03", "Group 1: Movement & Drop", "Roi cung (Hard Drop 0 delay)", []() -> std::string {
        ScoreManager sm;
        Board board(&sm, nullptr);
        board.clearGridForTest();
        board.spawnSpecificPieceForTest(PieceType::O, 4, 0);

        const int expectedGhostY = board.getGhostY();
        TETRIS_ASSERT_EQ(expectedGhostY, 18, "2x2 O-piece ghost lands at y=18 (rows 18..19)");

        int dropped = board.hardDrop();
        TETRIS_ASSERT_EQ(dropped, 18, "Hard drop distance is 18 cells");
        TETRIS_ASSERT(board.getCell(18, 5) != 0 && board.getCell(19, 6) != 0, "Piece locked immediately into bottom rows");
        TETRIS_ASSERT_EQ(sm.getScore(), 36, "Hard drop awards 2pts per cell (36 pts)");
        return "Hard Drop landed instantly at y=18 and locked with 0ms delay.";
    });

    // TC-04: Level Gravity Acceleration Curve
    TestRegistry::add("TC-04", "Group 1: Movement & Drop", "Gia toc roi theo Level", []() -> std::string {
        float prevInterval = ScoreManager::getDropSpeedForLevel(1);
        TETRIS_ASSERT(std::abs(prevInterval - 1.00f) < 0.001f, "Official Guideline Level 1 interval starts at 1.00s");

        for (int lv = 2; lv <= 20; ++lv) {
            float cur = ScoreManager::getDropSpeedForLevel(lv);
            TETRIS_ASSERT(cur < prevInterval, "Higher level must fall strictly faster");
            prevInterval = cur;
        }
        return "Drop interval monotonically accelerates from 1.000s (Lv1) down to " +
               std::to_string(prevInterval).substr(0, 5) + "s (Lv20).";
    });
}

} // namespace tetris::testing
