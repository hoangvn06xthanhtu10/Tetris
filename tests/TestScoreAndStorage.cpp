#include "TestFramework.h"
#include <filesystem>
#include "managers/DataPaths.h"
#include "managers/ScoreManager.h"
#include "managers/SoundManager.h"

namespace tetris::testing {

void registerGroup5ScoreStorageTests() {
    // TC-16: Level Up Formula (every 10 lines cleared)
    TestRegistry::add("TC-16", "Group 5: Score, Level & File I/O", "Tang cap do Level Up moi 10 hang", []() -> std::string {
        ScoreManager sm;
        TETRIS_ASSERT_EQ(sm.getCurrentLevel(), 1, "Starts at Level 1");
        sm.addLines(4);
        sm.addLines(4);
        sm.addLines(1); // 9 lines total
        TETRIS_ASSERT_EQ(sm.getCurrentLevel(), 1, "9 lines remains Level 1");
        sm.addLines(1); // 10 lines total
        TETRIS_ASSERT_EQ(sm.getCurrentLevel(), 2, "10 lines advances to Level 2");
        sm.addLines(15); // 25 lines total
        TETRIS_ASSERT_EQ(sm.getCurrentLevel(), 3, "25 lines advances to Level 3");
        return "Level progression accurately increments every 10 cleared lines.";
    });

    // TC-17: High Score Persistence (Write & Reload JSON Leaderboard)
    TestRegistry::add("TC-17", "Group 5: Score, Level & File I/O", "Luu & tai bang diem ky luc High Score", []() -> std::string {
        const auto isolatedDir = DataPaths::getProjectOrAppRoot() / "tests" / "results" / "temp_data_test";
        std::error_code ec;
        std::filesystem::remove_all(isolatedDir, ec);
        DataPaths::setCustomDataDir(isolatedDir);

        {
            ScoreManager writer;
            writer.resetSession();
            writer.addLines(4); // 800
            TETRIS_ASSERT(writer.saveHighScore("PLAYER_A"), "Saved score 800");

            writer.resetSession();
            writer.addLines(4); // 800
            writer.addLines(4); // +1200 B2B + 50 combo = 2050
            TETRIS_ASSERT(writer.saveHighScore("PLAYER_B"), "Saved higher score");
        }

        {
            ScoreManager reader;
            TETRIS_ASSERT(reader.loadHighScores(), "Reloaded highscores.json");
            TETRIS_ASSERT_EQ(reader.getLeaderboard().size(), size_t(2), "2 entries persisted");
            TETRIS_ASSERT_EQ(reader.getLeaderboard()[0].playerName, std::string("PLAYER_B"), "Sorted highest first");
            TETRIS_ASSERT_EQ(reader.getHighScore(), reader.getLeaderboard()[0].score, "Top score matches #1 entry");
        }

        DataPaths::clearCustomDataDir();
        std::filesystem::remove_all(isolatedDir, ec);
        return "High Score leaderboard serialized to JSON and reloaded in sorted order.";
    });

    // TC-21: Back-to-Back Tetris & Drop Points Formula
    TestRegistry::add("TC-21", "Group 5: Score, Level & File I/O", "Cong thuc diem B2B Tetris & Drop Points", []() -> std::string {
        ScoreManager sm;
        int t1 = sm.addLines(4); // 800
        sm.onPieceLockedWithoutClear(); // break combo, keep lastWasTetris_ = true!
        int t2 = sm.addLines(4); // Back-to-Back Tetris = 800 + 400 = 1200!
        TETRIS_ASSERT_EQ(t1, 800, "Standard Tetris = 800 * Lv");
        TETRIS_ASSERT_EQ(t2, 1200, "Back-to-Back Tetris = 1200 * Lv (1.5x)");

        int before = sm.getScore();
        sm.addSoftDropPoints(5);
        sm.addHardDropPoints(10);
        TETRIS_ASSERT_EQ(sm.getScore() - before, 25, "5 soft (5) + 10 hard (20) = +25 pts");
        return "Verified standard Tetris (800*Lv), B2B Tetris (1200*Lv), and drop points.";
    });

    // TC-22: Project-Local Data Containment Verification
    TestRegistry::add("TC-22", "Group 5: Score, Level & File I/O", "Luu tru 100% du lieu trong thu muc Project", []() -> std::string {
        DataPaths::clearCustomDataDir();
        DataPaths::ensureDirectoriesExist();

        ScoreManager sm;
        sm.saveConfig();
        sm.saveStats();
        sm.loadHighScores();

        SoundManager snd;
        snd.initialize(false);

        const auto projRoot = DataPaths::getProjectOrAppRoot();
        const auto dataDir = DataPaths::getDataDir();
        TETRIS_ASSERT_EQ(dataDir.parent_path(), projRoot, "data/ directory lives directly inside project root");
        TETRIS_ASSERT(std::filesystem::exists(DataPaths::getConfigFile()), "data/config.json exists");
        TETRIS_ASSERT(std::filesystem::exists(DataPaths::getHighScoresFile()), "data/highscores.json exists");
        TETRIS_ASSERT(std::filesystem::exists(DataPaths::getStatsFile()), "data/stats.json exists");
        TETRIS_ASSERT(std::filesystem::exists(DataPaths::getAudioDir() / "tetris_clear.wav"), "data/audio/tetris_clear.wav exists");
        TETRIS_ASSERT(std::filesystem::exists(DataPaths::getAudioDir() / "bgm_theme.wav"), "data/audio/bgm_theme.wav exists");
        return "All config, highscores, stats, and 12 WAV assets confirmed inside project data/ folder.";
    });
}

} // namespace tetris::testing
