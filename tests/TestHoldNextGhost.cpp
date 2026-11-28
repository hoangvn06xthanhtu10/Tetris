#include "TestFramework.h"
#include <set>
#include "board/Board.h"
#include "factory/TetrominoFactory.h"

namespace tetris::testing {

void registerGroup4HoldNextGhostTests() {
    // TC-13: Hold Piece & Anti-Spam (max 1 hold per turn)
    TestRegistry::add("TC-13", "Group 4: Hold, Next & Ghost", "Doi khoi (Hold Piece) & Anti-spam", []() -> std::string {
        Board board;
        board.reseedFactory(42);
        board.reset();

        const PieceType firstActive = board.getCurrentPiece()->getType();
        const PieceType expectedNext = board.getNextQueue(1).front();

        TETRIS_ASSERT(board.holdCurrentPiece(), "First hold in turn succeeds");
        TETRIS_ASSERT(board.getHoldPiece() != nullptr, "Hold slot now occupied");
        TETRIS_ASSERT_EQ(board.getHoldPiece()->getType(), firstActive, "Hold slot stores original piece");
        TETRIS_ASSERT_EQ(board.getCurrentPiece()->getType(), expectedNext, "Next piece spawned after initial hold");

        // Attempt spam hold on the same turn -> MUST fail
        TETRIS_ASSERT(!board.holdCurrentPiece(), "Second hold in same turn blocked by anti-spam");

        // Lock current piece via hardDrop -> unlocks Hold for next turn
        board.hardDrop();
        TETRIS_ASSERT(board.canHold(), "Hold unlocked on new turn");
        TETRIS_ASSERT(board.holdCurrentPiece(), "Hold swap succeeds on next turn");
        TETRIS_ASSERT_EQ(board.getCurrentPiece()->getType(), firstActive, "Swapped original held piece back into play");
        return "Hold swap and 1-per-turn anti-spam lock verified.";
    });

    // TC-14: Next-3 Preview FIFO Queue Accuracy
    TestRegistry::add("TC-14", "Group 4: Hold, Next & Ghost", "Hang doi xem truoc Next (3) FIFO", []() -> std::string {
        TetrominoFactory factory(1337);
        for (int round = 0; round < 10; ++round) {
            auto preview = factory.peekNext(3);
            TETRIS_ASSERT_EQ(preview.size(), size_t(3), "Preview returns 3 upcoming pieces");
            auto p0 = factory.createNextPiece();
            TETRIS_ASSERT_EQ(p0->getType(), preview[0], "Spawned piece matches preview[0]");
            auto nextPreview = factory.peekNext(2);
            TETRIS_ASSERT_EQ(nextPreview[0], preview[1], "preview[1] shifts to preview[0]");
            TETRIS_ASSERT_EQ(nextPreview[1], preview[2], "preview[2] shifts to preview[1]");
        }
        return "Next-3 queue matches exact FIFO spawn sequence across bag refills.";
    });

    // TC-15: Real-time Ghost Piece Synchronization (0-frame lag, Round 1 Bug #2 Fix!)
    TestRegistry::add("TC-15", "Group 4: Hold, Next & Ghost", "Khoi chieu bong Ghost Piece (0-frame lag)", []() -> std::string {
        Board board;
        board.clearGridForTest();
        // Build uneven terrain: column 0..3 elevated up to row 14; column 6..9 empty down to row 19
        for (int c = 0; c <= 3; ++c) {
            board.setCellForTest(14, c, PieceType::Z);
        }

        board.spawnSpecificPieceForTest(PieceType::O, -1, 2); // cols 0..1 -> lands on row 12..13 above row 14!
        TETRIS_ASSERT_EQ(board.getGhostY(), 12, "Ghost immediately detects obstacle at row 14 (ghostY=12)");

        // Move right onto open columns (x=5 => cols 6..7) WITHOUT calling render() or update()!
        while (board.getCurrentPiece()->getX() < 5) {
            board.moveHorizontal(1);
        }
        // Must ALREADY be 18 on the exact same tick (0-frame lag)!
        TETRIS_ASSERT_EQ(board.getGhostY(), 18, "Ghost updated synchronously inside onPieceMoved() to y=18");
        return "Ghost Piece synchronized immediately inside onPieceMoved() with zero frame lag.";
    });

    // TC-20: 7-Bag Randomizer Fairness (Max I-Drought <= 12 over 700 pieces) & Stats Counter
    TestRegistry::add("TC-20", "Group 4: Hold, Next & Ghost", "Cong bang tui 7-Bag & Bo dem Thong Ke", []() -> std::string {
        TetrominoFactory factory(20261128);
        int maxIDrought = 0;
        int currentIDrought = 0;

        for (int bagIdx = 0; bagIdx < 100; ++bagIdx) {
            std::set<PieceType> seenInBag;
            for (int i = 0; i < 7; ++i) {
                auto p = factory.createNextPiece();
                seenInBag.insert(p->getType());
                if (p->getType() == PieceType::I) {
                    if (currentIDrought > maxIDrought) maxIDrought = currentIDrought;
                    currentIDrought = 0;
                } else {
                    ++currentIDrought;
                }
            }
            TETRIS_ASSERT_EQ(seenInBag.size(), size_t(7), "Every 7-bag contains all 7 unique Tetrominoes");
        }
        TETRIS_ASSERT(maxIDrought <= 12, "I-Piece drought never exceeds 12 pieces");
        return "700 pieces tested (100 bags): 100% unique bags, max I-drought = " + std::to_string(maxIDrought) + " (<= 12).";
    });
}

} // namespace tetris::testing
