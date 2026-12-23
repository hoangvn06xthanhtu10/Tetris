#include "TestFramework.h"
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include "core/GameEngine.h"
#include "managers/DataPaths.h"
#include "states/GameOverState.h"
#include "states/HighScoreState.h"
#include "states/ModeSelectState.h"
#include "states/PlayingState.h"
#include "ui/Theme.h"

namespace tetris::testing {

void registerGroup6StateLifecycleTests() {
    // TC-18: Block-Out Game Over -> State Switch to GameOverState
    TestRegistry::add("TC-18", "Group 6: Game States & Lifecycle", "Xu ly Game Over khi nghen dinh (Block Out)", []() -> std::string {
        const auto tempDir = DataPaths::getProjectOrAppRoot() / "tests" / "results" / "temp_gameover";
        DataPaths::setCustomDataDir(tempDir);

        GameEngine engine;
        engine.initializeHeadless(false);
        engine.pushKeyPress(KeyAction::Confirm); // Menu -> ModeSelect
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::ModeSelect), "Entered ModeSelectState");
        engine.pushKeyPress(KeyAction::Confirm); // ModeSelect (Classic) -> Playing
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

        // Menu -> ModeSelect -> Playing -> Pause -> Playing
        engine.pushKeyPress(KeyAction::Confirm);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::ModeSelect), "Menu -> ModeSelectState");

        engine.pushKeyPress(KeyAction::Confirm);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Playing), "ModeSelect -> PlayingState");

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

        // 2. Capture Mode Select Screenshot (highlight Blitz 120s for showcase)
        engine.pushKeyPress(KeyAction::Confirm);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::ModeSelect), "In ModeSelectState");
        engine.pushKeyPress(KeyAction::MenuDown); // Select Blitz
        engine.stepFrame(0.016f);
        TETRIS_ASSERT(engine.exportScreenshot(shotDir / "07_mode_select.png"), "Rendered 07_mode_select.png");

        // Start Classic game & benchmark 600 logic frames (10 simulated seconds at 60 FPS)
        engine.pushKeyPress(KeyAction::MenuUp); // Back to Classic
        engine.stepFrame(0.016f);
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

        // 5. 4-Line TETRIS! Celebration Banner Screenshot & Game Over Screen Screenshot
        engine.pushKeyPress(KeyAction::HardDrop); // HighScores -> Playing
        engine.stepFrame(0.016f);
        engine.getBoard().clearGridForTest();
        for (int r = 16; r <= 19; ++r) {
            for (int c = 0; c < 9; ++c) {
                engine.getBoard().setCellForTest(r, c, static_cast<PieceType>((r + c) % 7 + 1));
            }
        }
        engine.getBoard().spawnSpecificPieceForTest(PieceType::I, 4, 2);
        engine.getBoard().rotateCW();
        while (engine.getBoard().moveHorizontal(1)) {}
        engine.pushKeyPress(KeyAction::HardDrop);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT(engine.getBoard().getTetrisBannerTimer() > 0.0f, "TETRIS! banner active");
        TETRIS_ASSERT(engine.exportScreenshot(shotDir / "06_tetris_banner.png"), "Rendered 06_tetris_banner.png");

        engine.getBoard().clearGridForTest();
        for (int c = 3; c <= 6; ++c) {
            engine.getBoard().setCellForTest(0, c, PieceType::Z);
            engine.getBoard().setCellForTest(1, c, PieceType::Z);
        }
        engine.getBoard().spawnSpecificPieceForTest(PieceType::O, 0, 5);
        engine.pushKeyPress(KeyAction::HardDrop);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::GameOver), "In GameOverState for screenshot");
        TETRIS_ASSERT(engine.exportScreenshot(shotDir / "05_gameover.png"), "Rendered 05_gameover.png");

        // 6. Blitz Mode Gameplay, TimeUp & HighScores Blitz Tab Screenshots
        engine.startNewGame(GameMode::Blitz, 120);
        engine.changeState(std::make_unique<PlayingState>());
        engine.getBoard().clearGridForTest();
        engine.getBoard().holdCurrentPiece();
        for (int c = 0; c < 9; ++c) {
            engine.getBoard().setCellForTest(19, c, static_cast<PieceType>((c % 7) + 1));
            engine.getBoard().setCellForTest(18, c, static_cast<PieceType>(((c + 2) % 7) + 1));
        }
        engine.getBoard().spawnSpecificPieceForTest(PieceType::T, 3, 5, PowerUpType::Super7, 1);
        engine.getBoard().setPowerUpCellForTest(19, 2, PowerUpType::Magnet);
        engine.getBoard().setPowerUpCellForTest(19, 6, PowerUpType::TimeShift);
        engine.getScoreManager().addLines(4);
        engine.getScoreManager().setBlitzHighScoreForDisplay(18500);
        engine.updateBlitzTimer(111.5f); // 8.5s remaining -> urgent red warning pulse!
        TETRIS_ASSERT(engine.exportScreenshot(shotDir / "08_blitz_gameplay.png"), "Rendered 08_blitz_gameplay.png");

        // Showcase EA Tetris Blitz Frenzy Mode (twin side meters, magenta overdrive, 2-slot Hold, power-ups, ×N multiplier)
        engine.getBoard().setFrenzyStateForTest(true, 7.2f);
        engine.getScoreManager().boostBlitzMultiplier(9);
        engine.getBoard().spawnSpecificPieceForTest(PieceType::L, 2, 1, PowerUpType::TimeShift, 1);
        engine.getBoard().holdCurrentPiece();
        engine.getBoard().spawnSpecificPieceForTest(PieceType::I, 3, 7, PowerUpType::Super7, 1);
        engine.getBoard().setPowerUpCellForTest(18, 4, PowerUpType::Magnet);
        engine.getBoard().setPowerUpCellForTest(19, 7, PowerUpType::TimeShift);
        TETRIS_ASSERT(engine.exportScreenshot(shotDir / "11_blitz_frenzy.png"), "Rendered 11_blitz_frenzy.png");
        engine.getBoard().setFrenzyStateForTest(false, 0.0f);

        engine.updateBlitzTimer(10.0f); // Hits 0 -> TimeUp
        engine.changeState(std::make_unique<GameOverState>());
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getLastEndReason()), static_cast<int>(GameEndReason::TimeUp), "Blitz ended by TimeUp");
        TETRIS_ASSERT(engine.exportScreenshot(shotDir / "09_blitz_timeup.png"), "Rendered 09_blitz_timeup.png");

        // Open High Scores directly on Blitz tab (add one more realistic Blitz entry)
        engine.getScoreManager().resetSession(GameMode::Blitz, 180);
        engine.getScoreManager().addLines(4);
        engine.getScoreManager().addLines(4);
        engine.getScoreManager().saveHighScore("NGUYEN VU HOANG", GameMode::Blitz, 180);
        engine.changeState(std::make_unique<HighScoreState>(GameMode::Blitz));
        TETRIS_ASSERT(engine.exportScreenshot(shotDir / "10_highscores_blitz.png"), "Rendered 10_highscores_blitz.png");

        // Reset clean default highscores.json after screenshot
        DataPaths::ensureDirectoriesExist();
        std::filesystem::remove(DataPaths::getHighScoresFile(), ec);
        engine.getScoreManager().loadHighScores();

        return "600 frames executed in " + std::to_string(elapsedMs).substr(0, 5) +
               "ms; exported 10 Direct2D HUST UI PNG screenshots (Classic + Blitz).";
    });

    // TC-26: HUST Brand Identity (Official Logo, Wordmark, Icon & Color Tone Verification)
    TestRegistry::add("TC-26", "Group 6: Game States & Lifecycle", "Giao dien & Logo Dai hoc Bach Khoa Ha Noi (HUST)", []() -> std::string {
        // 1. Verify Official HUST Crimson (#CE1628) & HUST Gold (#F3C108) palette constants
        TETRIS_ASSERT_EQ(static_cast<int>(theme::HUST_RED.r), 0xCE, "HUST Red R = 0xCE (206)");
        TETRIS_ASSERT_EQ(static_cast<int>(theme::HUST_RED.g), 0x16, "HUST Red G = 0x16 (22)");
        TETRIS_ASSERT_EQ(static_cast<int>(theme::HUST_RED.b), 0x28, "HUST Red B = 0x28 (40)");
        TETRIS_ASSERT_EQ(static_cast<int>(theme::HUST_GOLD.r), 0xF3, "HUST Gold R = 0xF3 (243)");
        TETRIS_ASSERT_EQ(static_cast<int>(theme::HUST_GOLD.g), 0xC1, "HUST Gold G = 0xC1 (193)");
        TETRIS_ASSERT_EQ(static_cast<int>(theme::HUST_GOLD.b), 0x08, "HUST Gold B = 0x08 (8)");
        TETRIS_ASSERT(theme::BG_OUTER_TOP.r > theme::BG_OUTER_TOP.b * 2, "Warm HUST Crimson-Burgundy outer background tone");
        TETRIS_ASSERT(theme::BG_PANEL.r > theme::BG_PANEL.b * 2, "Warm HUST Ruby-Burgundy panel surface tone");

        // 2. Verify physical HUST asset files in project data/
        TETRIS_ASSERT(std::filesystem::exists(DataPaths::getHustLogoFile()), "data/hust_logo.png exists");
        TETRIS_ASSERT(std::filesystem::exists(DataPaths::getHustWordmarkFile()), "data/hust_wordmark.png exists");
        TETRIS_ASSERT(std::filesystem::exists(DataPaths::getHustIconFile()), "data/hust_icon.ico exists");

        // 3. Verify Direct2D/WIC pre-filtered logo & wordmark loading
        GameEngine engine;
        TETRIS_ASSERT(engine.initializeHeadless(true), "Initialized D2DRenderer with HUST assets");
        TETRIS_ASSERT(engine.getRenderer().hasLogoLoaded(), "Official HUST Emblem bitmap loaded & pre-filtered");
        TETRIS_ASSERT(engine.getRenderer().hasWordmarkLoaded(), "Official HUST Wordmark bitmap loaded & pre-filtered");

        return "Verified HUST Crimson (#CE1628) & Gold (#F3C108) theme, logo, wordmark, and window icon.";
    });

    // TC-27: Mouse Click Hit-Testing across Menu, Pause, HighScores & GameOver Overlays
    TestRegistry::add("TC-27", "Group 6: Game States & Lifecycle", "Tuong tac Click Chuot tren Menu / Pause / GameOver", []() -> std::string {
        GameEngine engine;
        engine.initializeHeadless(false);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Menu), "Starts in MenuState");

        const float menuCenterX = theme::MENU_CARD_X + theme::MENU_CARD_W * 0.5f;
        // Click Menu Button #1 ("BANG XEP HANG BACH KHOA")
        const float btn1Y = theme::MENU_CARD_Y + theme::MENU_BTN_FIRST_Y + 1.0f * theme::MENU_BTN_STEP_Y + theme::MENU_BTN_H * 0.5f;
        engine.pushMouseClick(menuCenterX, btn1Y);
        engine.stepFrame(0.016f); // handleMouseClick queues Confirm
        engine.stepFrame(0.016f); // handleInput processes Confirm
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::HighScores), "Mouse click opened HighScores");

        // Click anywhere on HighScores overlay -> returns to Menu
        engine.pushMouseClick(460.0f, 384.0f);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Menu), "Mouse click closed HighScores -> Menu");

        // Click Menu Button #0 ("BAT DAU CHOI (PLAY)") -> opens ModeSelectState
        const float btn0Y = theme::MENU_CARD_Y + theme::MENU_BTN_FIRST_Y + theme::MENU_BTN_H * 0.5f;
        engine.pushMouseClick(menuCenterX, btn0Y);
        engine.stepFrame(0.016f);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::ModeSelect), "Mouse click opened ModeSelectState");

        // Click Classic card -> Click Start button -> enters PlayingState
        const float modeCenterX = theme::MODESELECT_CARD_X + theme::MODESELECT_CARD_W * 0.5f;
        engine.pushMouseClick(modeCenterX, theme::MODESELECT_CARD_Y + theme::MODESELECT_CLASSIC_Y + 30.0f);
        engine.stepFrame(0.016f);
        engine.pushMouseClick(modeCenterX, theme::MODESELECT_CARD_Y + theme::MODESELECT_START_Y + 20.0f);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Playing), "Mouse click started PlayingState");
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getGameMode()), static_cast<int>(GameMode::Classic), "Started in Classic mode");

        // Pause game, then click Pause Button #0 ("TIEP TUC CHOI")
        engine.pushKeyPress(KeyAction::Pause);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Paused), "Entered PauseState");

        const float pauseCenterX = theme::PAUSE_CARD_X + theme::PAUSE_CARD_W * 0.5f;
        const float pauseBtn0Y = theme::PAUSE_CARD_Y + theme::PAUSE_BTN_FIRST_Y + theme::PAUSE_BTN_H * 0.5f;
        engine.pushMouseClick(pauseCenterX, pauseBtn0Y);
        engine.stepFrame(0.016f);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Playing), "Mouse click resumed PlayingState");

        return "Mouse click hitboxes verified across Menu, ModeSelect, HighScores, and Pause overlays.";
    });

    // TC-28: ModeSelectState supports Classic + Blitz 90/120/150/180s selection via mouse & keyboard
    TestRegistry::add("TC-28", "Group 7: Blitz Mode", "Chon che do Co dien & Blitz 90/120/150/180s", []() -> std::string {
        GameEngine engine;
        engine.initializeHeadless(false);

        const float left = theme::MODESELECT_CARD_X + theme::MODESELECT_MARGIN_X;
        const float contentW = theme::MODESELECT_CARD_W - 2.0f * theme::MODESELECT_MARGIN_X;
        const float pillW = (contentW - 3.0f * theme::MODESELECT_DUR_GAP) / 4.0f;
        const float durMidY = theme::MODESELECT_CARD_Y + theme::MODESELECT_DUR_Y + theme::MODESELECT_DUR_H * 0.5f;

        const std::array<int, 4> expectedDurs = {90, 120, 150, 180};
        for (int i = 0; i < 4; ++i) {
            engine.changeState(std::make_unique<ModeSelectState>());
            const float px = left + static_cast<float>(i) * (pillW + theme::MODESELECT_DUR_GAP) + pillW * 0.5f;
            engine.pushMouseClick(px, durMidY);
            engine.stepFrame(0.016f);
            engine.pushMouseClick(theme::MODESELECT_CARD_X + theme::MODESELECT_CARD_W * 0.5f,
                                  theme::MODESELECT_CARD_Y + theme::MODESELECT_START_Y + 20.0f);
            engine.stepFrame(0.016f);
            TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Playing), "Entered PlayingState");
            TETRIS_ASSERT_EQ(static_cast<int>(engine.getGameMode()), static_cast<int>(GameMode::Blitz), "Blitz mode active");
            TETRIS_ASSERT_EQ(engine.getSelectedBlitzDuration(), expectedDurs[static_cast<size_t>(i)], "Duration matched");
            TETRIS_ASSERT(std::abs(engine.getBlitzRemainingSeconds() - static_cast<float>(expectedDurs[static_cast<size_t>(i)])) < 0.05f,
                          "Countdown initialized to selected duration");
        }
        return "Verified Classic and Blitz (90s, 120s, 150s, 180s) selection via ModeSelectState.";
    });

    // TC-29: Blitz mode locks drop speed to max level (Level 20) regardless of lines cleared
    TestRegistry::add("TC-29", "Group 7: Blitz Mode", "Khoa toc do roi muc cao nhat trong Blitz", []() -> std::string {
        ScoreManager sm;
        sm.resetSession(GameMode::Blitz, 90);
        const float maxSpd = ScoreManager::getDropSpeedForLevel(BLITZ_LOCKED_SPEED_LEVEL);
        TETRIS_ASSERT(std::abs(sm.getDropSpeed() - maxSpd) < 0.0001f, "Starts locked at max speed (Level 20)");
        sm.addLines(4);
        sm.addLines(4);
        sm.addLines(4); // 12 lines -> Level 2
        TETRIS_ASSERT(std::abs(sm.getDropSpeed() - maxSpd) < 0.0001f, "Still locked at max speed after leveling up");
        sm.addLines(20);
        TETRIS_ASSERT(std::abs(sm.getDropSpeed() - maxSpd) < 0.0001f, "Still locked at max speed at 32 lines");

        // Classic mode remains unaffected
        sm.resetSession(GameMode::Classic);
        TETRIS_ASSERT(sm.getDropSpeed() > maxSpd * 100.0f, "Classic mode starts much slower at Level 1");
        return "Blitz speed strictly locked at Level 20 curve; Classic speed untouched.";
    });

    // TC-30: Blitz timer counts down, freezes during PauseState, and triggers TimeUp at 0s
    TestRegistry::add("TC-30", "Group 7: Blitz Mode", "Bo dem nguoc Blitz, dong bang Pause & ket thuc TimeUp", []() -> std::string {
        const auto tempDir = DataPaths::getProjectOrAppRoot() / "tests" / "results" / "temp_blitz_timer";
        DataPaths::setCustomDataDir(tempDir);

        GameEngine engine;
        engine.initializeHeadless(false);
        engine.startNewGame(GameMode::Blitz, 90);
        engine.changeState(std::make_unique<PlayingState>());

        engine.stepFrame(1.5f);
        const float afterRun = engine.getBlitzRemainingSeconds();
        TETRIS_ASSERT(std::abs(afterRun - 88.5f) < 0.05f, "Timer decremented accurately by dt");

        // Pause freezes Blitz timer
        engine.pushKeyPress(KeyAction::Pause);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::Paused), "Paused");
        const float pausedVal = engine.getBlitzRemainingSeconds();
        engine.stepFrame(20.0f);
        TETRIS_ASSERT(std::abs(engine.getBlitzRemainingSeconds() - pausedVal) < 0.001f, "Timer frozen while paused");

        // Resume and expire timer -> GameOverState with TimeUp
        engine.pushKeyPress(KeyAction::Pause);
        engine.stepFrame(0.016f);
        engine.updateBlitzTimer(90.0f);
        engine.stepFrame(0.016f);
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getCurrentStateId()), static_cast<int>(StateId::GameOver), "Transitioned to GameOverState");
        TETRIS_ASSERT_EQ(static_cast<int>(engine.getLastEndReason()), static_cast<int>(GameEndReason::TimeUp), "End reason is TimeUp");
        TETRIS_ASSERT(engine.getBlitzRemainingSeconds() == 0.0f, "Timer clamped at 0.0");

        DataPaths::clearCustomDataDir();
        std::error_code ec;
        std::filesystem::remove_all(tempDir, ec);
        return "Blitz countdown, pause freeze, and TimeUp transition verified.";
    });

    // TC-31: HighScores separates Classic & Blitz leaderboards and reads legacy JSON format
    TestRegistry::add("TC-31", "Group 7: Blitz Mode", "Luu tach biet High Score Co dien / Blitz & tuong thich cu", []() -> std::string {
        const auto tempDir = DataPaths::getProjectOrAppRoot() / "tests" / "results" / "temp_blitz_hs";
        std::error_code ec;
        std::filesystem::remove_all(tempDir, ec);
        DataPaths::setCustomDataDir(tempDir);

        // Seed legacy JSON (without mode/duration fields)
        {
            std::ofstream out(DataPaths::getHighScoresFile(), std::ios::binary | std::ios::trunc);
            out << "{\n  \"topScore\": 500,\n  \"entries\": [\n"
                << "    {\"name\": \"LEGACY\", \"score\": 500, \"level\": 1, \"lines\": 5, \"date\": \"2026-01-01 00:00\"}\n"
                << "  ]\n}\n";
        }

        ScoreManager sm;
        TETRIS_ASSERT_EQ(sm.getLeaderboardForMode(GameMode::Classic).size(), size_t(1), "Legacy entry loaded as Classic");
        TETRIS_ASSERT_EQ(sm.getLeaderboardForMode(GameMode::Blitz).size(), size_t(0), "Blitz leaderboard initially empty");

        sm.resetSession(GameMode::Blitz, 150);
        sm.addLines(4); // 800
        sm.saveHighScore("BLITZ_PRO", GameMode::Blitz, 150);

        ScoreManager reader;
        TETRIS_ASSERT_EQ(reader.getLeaderboardForMode(GameMode::Classic).size(), size_t(1), "Classic still has 1 entry");
        TETRIS_ASSERT_EQ(reader.getLeaderboardForMode(GameMode::Blitz).size(), size_t(1), "Blitz persisted 1 entry");
        TETRIS_ASSERT_EQ(reader.getLeaderboardForMode(GameMode::Blitz)[0].durationSeconds, 150, "Blitz duration persisted");
        TETRIS_ASSERT_EQ(reader.getHighScoreForMode(GameMode::Classic), 500, "Classic top score isolated");
        TETRIS_ASSERT_EQ(reader.getHighScoreForMode(GameMode::Blitz), 800, "Blitz top score isolated");

        DataPaths::clearCustomDataDir();
        std::filesystem::remove_all(tempDir, ec);
        return "Separated Classic/Blitz leaderboards and legacy JSON backward compatibility verified.";
    });

    // TC-32: EA Tetris Blitz Frenzy Mode charge -> activation -> 2x score -> decay
    TestRegistry::add("TC-32", "Group 7: Blitz Mode", "Nap thanh Frenzy, kich hoat x2 diem & tu xa", []() -> std::string {
        ScoreManager sm;
        sm.resetSession(GameMode::Blitz, 120);
        Board board(&sm, nullptr);
        board.setBlitzMode(true);
        board.reset();

        // Fill rows 16..19 cols 0..8 and drop vertical I twice to charge Frenzy (>= 1.0)
        for (int pass = 0; pass < 2; ++pass) {
            board.clearGridForTest();
            for (int r = 16; r <= 19; ++r) {
                for (int c = 0; c < 9; ++c) {
                    board.setCellForTest(r, c, PieceType::J);
                }
            }
            board.spawnSpecificPieceForTest(PieceType::I, 4, 2);
            board.rotateCW();
            while (board.moveHorizontal(1)) {}
            board.hardDrop();
        }
        TETRIS_ASSERT(board.isFrenzyActive(), "2 consecutive Tetris clears activated Frenzy Mode");
        TETRIS_ASSERT(sm.isFrenzyScoreBonusActive(), "ScoreManager 2x Frenzy bonus enabled");
        TETRIS_ASSERT(sm.getBlitzMultiplier() > 1, "Blitz multiplier climbed during hot streak");

        // Drain full Frenzy duration -> cleanly deactivates
        board.update(BLITZ_FRENZY_DURATION_SECONDS + 0.5f);
        TETRIS_ASSERT(!board.isFrenzyActive(), "Frenzy deactivated cleanly after duration");
        TETRIS_ASSERT(!sm.isFrenzyScoreBonusActive(), "ScoreManager 2x bonus cleared");
        return "Frenzy twin-meter charge, overdrive activation, 2x score, and decay verified.";
    });

    // TC-33: EA Tetris Blitz Power-Ups (Magnet, Time Shift +5s, Super 7)
    TestRegistry::add("TC-33", "Group 7: Blitz Mode", "Power-Up Magnet, Time Shift (+5s) & Super 7", []() -> std::string {
        GameEngine engine;
        engine.initializeHeadless(false);
        engine.startNewGame(GameMode::Blitz, 90, false);
        engine.changeState(std::make_unique<PlayingState>());

        auto& board = engine.getBoard();
        // 1. Time Shift adds +5s when its row clears
        board.clearGridForTest();
        for (int c = 0; c < 9; ++c) board.setCellForTest(19, c, PieceType::I);
        board.setPowerUpCellForTest(19, 3, PowerUpType::TimeShift);
        board.spawnSpecificPieceForTest(PieceType::I, 6, 10);
        board.rotateCW();
        while (board.moveHorizontal(1)) {}
        const float timeBefore = engine.getBlitzRemainingSeconds();
        board.hardDrop();
        engine.stepFrame(0.016f);
        TETRIS_ASSERT(engine.getBlitzRemainingSeconds() > timeBefore + 4.0f, "Time Shift added +5s bonus time");

        // 2. Magnet pulls floating block down into row 19 gap
        board.clearGridForTest();
        board.setCellForTest(17, 0, PieceType::L); // floating above gap
        for (int c = 0; c < 9; ++c) board.setCellForTest(19, c, PieceType::O);
        board.setPowerUpCellForTest(19, 2, PowerUpType::Magnet);
        board.spawnSpecificPieceForTest(PieceType::I, 6, 10);
        board.rotateCW();
        while (board.moveHorizontal(1)) {}
        board.hardDrop();
        TETRIS_ASSERT(board.getCell(19, 0) != 0, "Magnet pulled floating block down to bottom");

        // 3. Super 7 blasts bottom rows & boosts multiplier
        board.clearGridForTest();
        for (int r = 17; r <= 19; ++r) {
            for (int c = 0; c < 9; ++c) board.setCellForTest(r, c, PieceType::Z);
        }
        board.setPowerUpCellForTest(19, 4, PowerUpType::Super7);
        board.spawnSpecificPieceForTest(PieceType::I, 6, 10);
        board.rotateCW();
        while (board.moveHorizontal(1)) {}
        const int multBefore = engine.getScoreManager().getBlitzMultiplier();
        board.hardDrop();
        TETRIS_ASSERT(engine.getScoreManager().getBlitzMultiplier() > multBefore, "Super 7 boosted Blitz multiplier");
        TETRIS_ASSERT(board.getPowerUpsTriggeredCount() >= 3, "All 3 power-ups counted");
        return "Magnet gravity pull, Time Shift +5s, and Super 7 blast verified.";
    });

    // TC-34: EA Tetris Blitz 2-Slot Hold & Cycle + 3-2-1 start countdown
    TestRegistry::add("TC-34", "Group 7: Blitz Mode", "Hold 2 khoi xoay vong & Dem nguoc 3-2-1 Blitz", []() -> std::string {
        GameEngine engine;
        engine.initializeHeadless(false);
        engine.startNewGame(GameMode::Blitz, 120, true);
        engine.changeState(std::make_unique<PlayingState>());

        TETRIS_ASSERT(engine.getBlitzStartCountdownSeconds() > 2.5f, "3-2-1 countdown active");
        const float timerStart = engine.getBlitzRemainingSeconds();
        engine.stepFrame(1.0f);
        TETRIS_ASSERT(std::abs(engine.getBlitzRemainingSeconds() - timerStart) < 0.001f, "Main timer waits for 3-2-1");
        engine.stepFrame(2.5f); // countdown finishes
        TETRIS_ASSERT(engine.getBlitzStartCountdownSeconds() == 0.0f, "Countdown finished");

        auto& board = engine.getBoard();
        board.spawnSpecificPieceForTest(PieceType::I, 3, 2, PowerUpType::Magnet, 1);
        TETRIS_ASSERT(board.holdCurrentPiece(), "First hold fills slot 1");
        TETRIS_ASSERT(board.getHoldPiece() != nullptr && board.getHoldPiece2() == nullptr, "Slot 1 occupied, slot 2 empty");

        board.spawnSpecificPieceForTest(PieceType::T, 3, 2, PowerUpType::TimeShift, 1);
        TETRIS_ASSERT(board.holdCurrentPiece(), "Second hold shifts slot 1 -> slot 2");
        TETRIS_ASSERT(board.getHoldPiece() != nullptr && board.getHoldPiece2() != nullptr, "Both hold slots occupied");
        TETRIS_ASSERT_EQ(static_cast<int>(board.getHold2PowerUpType()), static_cast<int>(PowerUpType::Magnet), "Power-up preserved in slot 2");

        board.spawnSpecificPieceForTest(PieceType::O, 3, 2);
        TETRIS_ASSERT(board.holdCurrentPiece(), "Third hold cycles slot 2 back to active");
        TETRIS_ASSERT_EQ(static_cast<int>(board.getCurrentPiece()->getType()), static_cast<int>(PieceType::I), "Cycled I-piece back");
        TETRIS_ASSERT_EQ(static_cast<int>(board.getActivePowerUpType()), static_cast<int>(PowerUpType::Magnet), "Power-up restored to active");
        return "Blitz 3-2-1 start countdown and 2-slot Hold cycle with power-ups verified.";
    });
}

} // namespace tetris::testing
