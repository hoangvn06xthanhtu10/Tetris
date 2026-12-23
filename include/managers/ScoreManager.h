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
    std::string mode = "classic"; // "classic" | "blitz"
    int durationSeconds = 0;      // 0 for classic; 90/120/150/180 for blitz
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
    bool lastClearWasBackToBack_ = false;
    int blitzMultiplier_ = 1;
    int maxBlitzMultiplier_ = 1;
    bool frenzyActive_ = false;
    int highScore_ = 0;
    int blitzHighScore_ = 0;
    int totalGamesPlayed_ = 0;
    int totalTetrisCount_ = 0;
    GameMode activeMode_ = GameMode::Classic;
    int activeBlitzDurationSec_ = DEFAULT_BLITZ_DURATION_SECONDS;
    std::vector<HighScoreEntry> leaderboard_;      // Classic top 10 (kept under getLeaderboard() for compatibility)
    std::vector<HighScoreEntry> blitzLeaderboard_; // Blitz top 10
    GameConfig config_{};

public:
    ScoreManager();

    void resetSession();
    void resetSession(GameMode mode, int blitzDurationSec = DEFAULT_BLITZ_DURATION_SECONDS);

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
    bool saveHighScore(const std::string& playerName, GameMode mode, int durationSeconds = 0);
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
    int getBlitzMultiplier() const { return blitzMultiplier_; }
    int getMaxBlitzMultiplier() const { return maxBlitzMultiplier_; }
    bool isFrenzyScoreBonusActive() const { return frenzyActive_; }
    bool isLastClearBackToBack() const { return lastClearWasBackToBack_; }
    void setFrenzyScoreBonus(bool active) { frenzyActive_ = active; }
    void addBonusPoints(int points);
    void boostBlitzMultiplier(int delta);
    int getHighScore() const { return highScore_; }
    int getBlitzHighScore() const { return blitzHighScore_; }
    int getHighScoreForMode(GameMode mode) const { return (mode == GameMode::Blitz) ? blitzHighScore_ : highScore_; }
    GameMode getActiveMode() const { return activeMode_; }
    int getActiveBlitzDuration() const { return activeBlitzDurationSec_; }
    bool isLastClearTetris() const { return lastWasTetris_; }
    const std::vector<HighScoreEntry>& getLeaderboard() const { return leaderboard_; }
    const std::vector<HighScoreEntry>& getLeaderboardForMode(GameMode mode) const {
        return (mode == GameMode::Blitz) ? blitzLeaderboard_ : leaderboard_;
    }

    GameConfig& getConfig() { return config_; }
    const GameConfig& getConfig() const { return config_; }

    void setHighScoreForDisplay(int topScore) { if (topScore > highScore_) highScore_ = topScore; }
    void setBlitzHighScoreForDisplay(int topScore) { if (topScore > blitzHighScore_) blitzHighScore_ = topScore; }
};

} // namespace tetris
