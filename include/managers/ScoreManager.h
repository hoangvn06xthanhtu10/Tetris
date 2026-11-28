#pragma once

#include <filesystem>
#include <string>
#include <vector>
#include "core/Types.h"

namespace tetris {

struct HighScoreEntry {
    std::string playerName = "PLAYER";
    int score = 0;
    int level = 1;
    int lines = 0;
    std::string timestamp;
};

struct GameConfig {
    bool sfxEnabled = true;
    bool bgmEnabled = true;
    float masterVolume = 0.80f;
    float dasSeconds = 0.15f;
    float arrSeconds = 0.035f;
};

class ScoreManager {
private:
    int score_ = 0;
    int linesCleared_ = 0;
    int currentLevel_ = 1;
    int combo_ = -1;
    bool lastWasTetris_ = false;
    int highScore_ = 0;
    int totalGamesPlayed_ = 0;
    int totalTetrisCount_ = 0;
    std::vector<HighScoreEntry> leaderboard_;
    GameConfig config_{};

public:
    ScoreManager();

    void resetSession();

    // Scoring & Level mechanics (FR-04, FR-06, TC-04, TC-10, TC-11, TC-16)
    int addLines(int lines);
    void onPieceLockedWithoutClear();
    void addSoftDropPoints(int cells);
    void addHardDropPoints(int cells);

    // Drop interval in seconds per row for current or given level
    float getDropSpeed() const;
    static float getDropSpeedForLevel(int level);

    // Persistence in local project data/ folder (FR-07, TC-17)
    bool saveHighScore(const std::string& playerName = "NHOM 81");
    bool loadHighScores();
    bool saveConfig() const;
    bool loadConfig();
    bool saveStats() const;
    bool loadStats();

    // Accessors
    int getScore() const { return score_; }
    int getLinesCleared() const { return linesCleared_; }
    int getCurrentLevel() const { return currentLevel_; }
    int getCombo() const { return combo_; }
    int getHighScore() const { return highScore_; }
    bool isLastClearTetris() const { return lastWasTetris_; }
    const std::vector<HighScoreEntry>& getLeaderboard() const { return leaderboard_; }

    GameConfig& getConfig() { return config_; }
    const GameConfig& getConfig() const { return config_; }

    void setHighScoreForDisplay(int topScore) { if (topScore > highScore_) highScore_ = topScore; }
};

} // namespace tetris
