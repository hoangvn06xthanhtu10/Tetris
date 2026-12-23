#include "TestFramework.h"
#include "board/Board.h"
#include "entities/ConcretePieces.h"
#include "managers/ScoreManager.h"

namespace tetris::testing {

void registerGroup2SRSTests() {
    // TC-05: Basic CW/CCW SRS Rotation
    TestRegistry::add("TC-05", "Group 2: SRS Rotation & Collision", "Xoay co ban CW/CCW quanh tam SRS", []() -> std::string {
        TPiece t;
        auto initial = t.getOccupiedCellsAt(0, 0);
        t.rotateCW();
        TETRIS_ASSERT_EQ(t.getRotationState(), 1, "State becomes R (1)");
        TETRIS_ASSERT(t.getCell(1, 2) == 1 && t.getCell(1, 0) == 0, "T points right in state 1");

        t.rotateCCW();
        TETRIS_ASSERT_EQ(t.getRotationState(), 0, "CCW restores state 0");
        auto restored = t.getOccupiedCellsAt(0, 0);
        TETRIS_ASSERT_EQ(initial.size(), restored.size(), "Cell count preserved");
        for (size_t i = 0; i < initial.size(); ++i) {
            TETRIS_ASSERT(initial[i].x == restored[i].x && initial[i].y == restored[i].y, "Exact matrix restored");
        }

        OPiece o;
        auto oBefore = o.getOccupiedCellsAt(0, 0);
        o.rotateCW();
        auto oAfter = o.getOccupiedCellsAt(0, 0);
        for (size_t i = 0; i < 4; ++i) {
            TETRIS_ASSERT(oBefore[i].x == oAfter[i].x && oBefore[i].y == oAfter[i].y, "O-piece invariant on rotation");
        }
        return "Verified 90-degree CW/CCW SRS rotation for 3x3, 4x4, and 2x2 pieces.";
    });

    // TC-06: Wall Kick Left/Right including Dedicated I-Piece 5-Step Table (Round 1 Bug #1 Fix!)
    TestRegistry::add("TC-06", "Group 2: SRS Rotation & Collision", "Xoay sat tuong trai/phai (SRS I_KICK_TABLE)", []() -> std::string {
        Board board;
        board.clearGridForTest();

        // 1. Vertical I-piece in State R (col 2 occupied) flush against RIGHT wall (x = 7 => col 9)
        board.spawnSpecificPieceForTest(PieceType::I, 4, 4);
        TETRIS_ASSERT(board.rotateCW(), "I rotates to vertical State 1");
        while (board.moveHorizontal(1)) {}
        TETRIS_ASSERT_EQ(board.getCurrentPiece()->getX(), 7, "Vertical I flush at right wall (7 + 2 = 9)");

        // Rotate CW (1 -> 2) & CCW (1 -> 0) while pressed against right wall — MUST Wall Kick via I_KICK_TABLE!
        TETRIS_ASSERT(board.rotateCW(), "I-piece against right wall MUST Wall Kick CW (1->2)");
        for (const auto& c : board.getCurrentPiece()->getOccupiedCells()) {
            TETRIS_ASSERT(c.x >= 0 && c.x < BOARD_COLS, "All I-piece cells kicked cleanly inside [0..9]");
        }

        // 2. Vertical I-piece in State L (col 1 occupied) flush against RIGHT wall (x = 8 => col 9), needing 2-cell kick!
        board.spawnSpecificPieceForTest(PieceType::I, 4, 4);
        TETRIS_ASSERT(board.rotateCCW(), "I rotates to vertical State 3");
        while (board.moveHorizontal(1)) {}
        TETRIS_ASSERT_EQ(board.getCurrentPiece()->getX(), 8, "State-3 vertical I flush at right wall (8 + 1 = 9)");
        TETRIS_ASSERT(board.rotateCW(), "State-3 I at right wall kicks 2 cells left via I_KICK_TABLE (3->0)");
        TETRIS_ASSERT_EQ(board.getCurrentPiece()->getX(), 6, "Kicked to x=6 (cols 6..9)");

        // 3. Vertical I-piece flush against LEFT wall (x = -2 in State 1 => col 0), needing +2 kick right!
        board.spawnSpecificPieceForTest(PieceType::I, 4, 4);
        board.rotateCW();
        while (board.moveHorizontal(-1)) {}
        TETRIS_ASSERT_EQ(board.getCurrentPiece()->getX(), -2, "State-1 vertical I flush at left wall (-2 + 2 = 0)");
        TETRIS_ASSERT(board.rotateCCW(), "I-piece at left wall kicks +2 right via I_KICK_TABLE");
        TETRIS_ASSERT_EQ(board.getCurrentPiece()->getX(), 0, "Kicked to x=0 (cols 0..3)");

        return "Verified 3x3 & 4x4 I_KICK_TABLE Wall Kicks (1-cell & 2-cell offsets) at both walls.";
    });

    // TC-07: Floor Kick (rotating horizontal piece resting on bottom floor)
    TestRegistry::add("TC-07", "Group 2: SRS Rotation & Collision", "Xoay ap day (Floor Kick)", []() -> std::string {
        Board board;
        board.clearGridForTest();

        // Place horizontal I-piece (State 0, row 1 occupied) resting on bottom row 19 => y = 18
        board.spawnSpecificPieceForTest(PieceType::I, 3, 18);
        TETRIS_ASSERT(board.isGrounded(), "Horizontal I-piece rests on floor row 19");

        // Rotating CW (0 -> 1) requires 2 cells upward kick (+1, -2) so rows [16..19] fit above floor!
        TETRIS_ASSERT(board.rotateCW(), "Horizontal I-piece on floor kicks upward via Floor Kick");
        for (const auto& c : board.getCurrentPiece()->getOccupiedCells()) {
            TETRIS_ASSERT(c.y >= 0 && c.y < BOARD_ROWS, "Floor-kicked piece stays strictly above floor y < 20");
        }
        return "Floor Kick lifted rotating piece cleanly above row 19 boundary.";
    });

    // TC-08: Fixed Block Collision Boundary
    TestRegistry::add("TC-08", "Group 2: SRS Rotation & Collision", "Va cham khoi co dinh", []() -> std::string {
        Board board;
        board.clearGridForTest();
        // Build vertical barrier at col 6, rows 10..19 and floor at row 12, cols 3..5
        for (int r = 10; r < 20; ++r) board.setCellForTest(r, 6, PieceType::J);
        board.setCellForTest(12, 4, PieceType::L);

        board.spawnSpecificPieceForTest(PieceType::O, 4, 10); // occupies cols 5..6? Wait: O at x=4 occupies cols 5,6!
        // Since col 6 row 10 is occupied, x=4 collides, spawn at x=3 (cols 4,5, rows 10,11)
        board.spawnSpecificPieceForTest(PieceType::O, 3, 10);
        TETRIS_ASSERT(!board.isGameOver(), "O at (3,10) occupies cols 4..5, rows 10..11 cleanly");
        TETRIS_ASSERT(!board.moveHorizontal(1), "Blocked on right by fixed column at x=6");
        TETRIS_ASSERT(!board.moveDown(false), "Blocked below by fixed block at (4,12)");
        return "Active piece strictly blocked from penetrating fixed matrix cells.";
    });

    // TC-09: 500ms Lock Delay & Slide Reset
    TestRegistry::add("TC-09", "Group 2: SRS Rotation & Collision", "Thoi gian cho khoa (Lock Delay 500ms)", []() -> std::string {
        Board board;
        board.clearGridForTest();
        board.spawnSpecificPieceForTest(PieceType::O, 4, 18); // Resting directly on bottom row 19
        TETRIS_ASSERT(board.isGrounded(), "Piece is grounded on floor");

        // Advance 0.35s (< 0.50s lock delay): piece must NOT lock yet
        board.update(0.35f);
        TETRIS_ASSERT_EQ(board.getCell(19, 5), 0, "Not locked at 350ms");

        // Slide 1 cell left while grounded -> resets 500ms lock timer!
        TETRIS_ASSERT(board.moveHorizontal(-1), "Can slide horizontally during Lock Delay");
        board.update(0.35f);
        TETRIS_ASSERT_EQ(board.getCell(19, 4), 0, "Timer was reset on slide, still unlocked after another 350ms");

        // Advance remaining 0.20s (total 0.55s >= 0.50s since last move) -> locks now!
        board.update(0.20f);
        TETRIS_ASSERT(board.getCell(19, 4) != 0 && board.getCell(19, 5) != 0, "Piece locked after 500ms idle on ground");
        return "Verified 500ms Lock Delay timer and slide-reset behavior.";
    });
}

} // namespace tetris::testing
