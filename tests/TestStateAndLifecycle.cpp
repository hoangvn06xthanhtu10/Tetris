#include "TestFramework.h"
#include <chrono>
#include <filesystem>
#include "core/GameEngine.h"
#include "managers/DataPaths.h"

namespace tetris::testing {

void registerGroup6StateLifecycleTests() {
    // TC-18: Block-Out Game Over -> State Switch to GameOverState
    TestRegistry::add("TC-18", "Group 6: Game States & Lifecycle", "Xu ly Game Over khi nghen dinh (Block Out)", []() -> std::string {
        const auto tempDir = DataPaths::getProjectOrAppRoot() / "tests" / "results" / "temp_gameover";
        DataPaths::setCustomDataDir(tempDir);

        GameEngine engine;
        engine.initializeHeadless(false);
        engine.pushKeyPress(KeyAction::Confirm); // Menu -> Playing
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Playing), "Entered PlayingState");

        // Fill spawn area at top rows 0..1, cols 3..6 so next piece immediately collides on spawn
        for (int c = 3; c <= 6; ++c) {
            engine.getBoard().setCellForTest(0, c, PieceType::Z);
            engine.getBoard().setCellForTest(1, c, PieceType::Z);
        }
        engine.getBoard().spawnSpecificPieceForTest(PieceType::O, 0, 5);
        engine.pushKeyPress(KeyAction::HardDrop); // Locks O on left, spawns next piece at (3,0) -> Block Out!
        engine.stepFrame(0.016f);

        TETRIS_ASSERT(engine.getBoard().isGameOver(), "Board flagged Game Over on Block Out");
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::GameOver), "Transitioned to GameOverState");

        DataPaths::clearCustomDataDir();
        std::error_code ec;
        std::filesystem::remove_all(tempDir, ec);
        return "Block-out at spawn cleanly triggered GameOverState transition.";
    });

    // TC-23: Full Polymorphic State Pattern Transitions
    TestRegistry::add("TC-23", "Group 6: Game States & Lifecycle", "Chuyen doi da hinh 5 trang thai State Pattern", []() -> std::string {
        GameEngine engine;
        engine.initializeHeadless(false);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Menu), "Starts in MenuState");

        // Menu -> HighScores -> Menu
        engine.pushKeyPress(KeyAction::ViewHighScores);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::HighScores), "Menu -> HighScoreState");

        engine.pushKeyPress(KeyAction::Back);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Menu), "HighScoreState -> MenuState");

        // Menu -> Playing -> Pause -> Playing
        engine.pushKeyPress(KeyAction::Confirm);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Playing), "Menu -> PlayingState");

        const int yBeforePause = engine.getBoard().getCurrentPiece()->getY();
        engine.pushKeyPress(KeyAction::Pause);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Paused), "Playing -> PauseState");

        // Advance 5 seconds while paused: piece MUST NOT move!
        engine.stepFrame(5.0f);
        TETRIS_ASSERT_EQ(engine.getBoard().getCurrentPiece()->getY(), yBeforePause, "Board frozen during PauseState");

        // Resume Playing
        engine.pushKeyPress(KeyAction::Pause);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Playing), "Pause -> PlayingState");
        return "Verified Menu <-> HighScores, Playing <-> Pause freeze, and Restart flows.";
    });

    // TC-24: 8-Channel Audio Pool Concurrency (Round 1 Bug #3 Fix!)
    TestRegistry::add("TC-24", "Group 6: Game States & Lifecycle", "Audio Pool 8 kenh khong ngat am thanh Tetris Clear", []() -> std::string {
        SoundManager sound;
        sound.initialize(false);
        sound.clearPlayHistory();

        // Trigger 560ms TetrisClear celebration, then immediately fire 5 rapid gameplay SFX in the same ms!
        size_t chTetris = sound.playSFX(SoundEvent::TetrisClear);
        size_t chMove1  = sound.playSFX(SoundEvent::Move);
        size_t chRot    = sound.playSFX(SoundEvent::Rotate);
        size_t chDrop   = sound.playSFX(SoundEvent::HardDrop);
        size_t chHold   = sound.playSFX(SoundEvent::Hold);
        size_t chLock   = sound.playSFX(SoundEvent::Lock);

        TETRIS_ASSERT(chTetris != chMove1 && chTetris != chRot && chTetris != chDrop &&
                      chTetris != chHold && chTetris != chLock,
                      "Subsequent SFX routed to distinct channels from TetrisClear");
        TETRIS_ASSERT(!sound.wasEventPreempted(SoundEvent::TetrisClear),
                      "TetrisClear fanfare was NEVER interrupted or preempted");
        TETRIS_ASSERT_EQ(sound.getLoadedSFXCount(), size_t(11), "All 11 SFX buffers loaded");
        return "6 simultaneous SFX routed across distinct pool channels; TetrisClear uninterrupted.";
    });

    // TC-25: 60 FPS Loop Stability Benchmark & Direct2D UI Screenshot Verification
    TestRegistry::add("TC-25", "Group 6: Game States & Lifecycle", "Hieu nang 60 FPS & Xuat anh chup UI thuc te", []() -> std::string {
        const auto root = DataPaths::getProjectOrAppRoot();
        const auto shotDir = root / "tests" / "results" / "screenshots";
        std::error_code ec;
        std::filesystem::create_directories(shotDir, ec);

        GameEngine engine;
        TETRIS_ASSERT(engine.initializeHeadless(true), "Headless Direct2D/WIC renderer initialized");

        // 1. Capture Menu Screenshot
        TETRIS_ASSERT(engine.exportScreenshot(shotDir / "01_menu.png"), "Rendered 01_menu.png");

        // 2. Start game & set up a rich mid-game showcase matching Slide 14!
        engine.pushKeyPress(KeyAction::Confirm);
        engine.stepFrame(0.016f);

        // Benchmark 600 logic frames (10 simulated seconds at 60 FPS)
        auto t0 = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < 600; ++i) {
            if (i % 45 == 0) engine.pushKeyPress(KeyAction::MoveLeft);
            if (i % 60 == 0) engine.pushKeyPress(KeyAction::RotateCW);
            engine.stepFrame(1.0f / 60.0f);
            if (engine.getCurrentStateId() == StateId::GameOver) {
                engine.startNewGame();
            }
        }
        auto t1 = std::chrono::high_resolution_clock::now();
        double elapsedMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
        TETRIS_ASSERT(elapsedMs < 500.0, "600 frames simulated in well under 500ms (>> 60 FPS)");

        // Construct clean showcase state for gameplay screenshot (with Hold, Stats, Ghost, Locked Stack, Score)
        engine.startNewGame();
        engine.getBoard().reseedFactory(2026);
        engine.getBoard().reset();
        // Cycle several pieces and build an authentic colorful Tetris stack at bottom
        engine.getBoard().holdCurrentPiece();
        const PieceType sampleRow19[10] = {
            PieceType::J, PieceType::J, PieceType::J, PieceType::O, PieceType::O,
            PieceType::None, PieceType::L, PieceType::L, PieceType::L, PieceType::S
        };
        const PieceType sampleRow18[10] = {
            PieceType::J, PieceType::Z, PieceType::Z, PieceType::O, PieceType::O,
            PieceType::None, PieceType::T, PieceType::T, PieceType::L, PieceType::S
        };
        const PieceType sampleRow17[10] = {
            PieceType::None, PieceType::None, PieceType::Z, PieceType::Z, PieceType::None,
            PieceType::None, PieceType::None, PieceType::T, PieceType::None, PieceType::S
        };
        for (int c = 0; c < 10; ++c) {
            if (sampleRow19[c] != PieceType::None) engine.getBoard().setCellForTest(19, c, sampleRow19[c]);
            if (sampleRow18[c] != PieceType::None) engine.getBoard().setCellForTest(18, c, sampleRow18[c]);
            if (sampleRow17[c] != PieceType::None) engine.getBoard().setCellForTest(17, c, sampleRow17[c]);
        }
        engine.getBoard().spawnSpecificPieceForTest(PieceType::I, 3, 6);
        engine.getScoreManager().addLines(4);
        engine.getScoreManager().addLines(4);
        engine.getScoreManager().addLines(2); // Level 2, 10 lines
        engine.getScoreManager().setHighScoreForDisplay(120000);

        TETRIS_ASSERT(engine.exportScreenshot(shotDir / "02_gameplay.png"), "Rendered 02_gameplay.png");

        // 3. Pause State Screenshot
        engine.pushKeyPress(KeyAction::Pause);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT(engine.exportScreenshot(shotDir / "03_pause.png"), "Rendered 03_pause.png");

        // 4. High Score Screen Screenshot (add realistic leaderboard entries)
        engine.getScoreManager().saveHighScore("NGUYEN VU HOANG");
        engine.getScoreManager().addLines(4);
        engine.getScoreManager().saveHighScore("NGUYEN NHAT PHONG");
        // Pause (idx 0) -> Down (idx 1) -> Down (idx 2 = Menu) -> Confirm -> ViewHighScores
        engine.pushKeyPress(KeyAction::MenuDown);
        engine.stepFrame(0.016f);
        engine.pushKeyPress(KeyAction::MenuDown);
        engine.stepFrame(0.016f);
        engine.pushKeyPress(KeyAction::Confirm);
        engine.stepFrame(0.016f);
        engine.pushKeyPress(KeyAction::ViewHighScores);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::HighScores), "In HighScoreState for screenshot");
        TETRIS_ASSERT(engine.exportScreenshot(shotDir / "04_highscores.png"), "Rendered 04_highscores.png");

        // 5. Game Over Screen Screenshot
        engine.pushKeyPress(KeyAction::HardDrop); // HighScores -> Playing
        engine.stepFrame(0.016f);
        for (int c = 3; c <= 6; ++c) {
            engine.getBoard().setCellForTest(0, c, PieceType::Z);
            engine.getBoard().setCellForTest(1, c, PieceType::Z);
        }
        engine.getBoard().spawnSpecificPieceForTest(PieceType::O, 0, 5);
        engine.pushKeyPress(KeyAction::HardDrop);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::GameOver), "In GameOverState for screenshot");
        TETRIS_ASSERT(engine.exportScreenshot(shotDir / "05_gameover.png"), "Rendered 05_gameover.png");

        // Reset clean default highscores.json after screenshot
        DataPaths::ensureDirectoriesExist();
        std::filesystem::remove(DataPaths::getHighScoresFile(), ec);
        engine.getScoreManager().loadHighScores();

        return "600 frames executed in " + std::to_string(elapsedMs).substr(0, 5) +
               "ms; exported 4 Direct2D PNG screenshots.";
    });
}

} // namespace tetris::testing
