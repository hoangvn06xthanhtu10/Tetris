#include "managers/ScoreManager.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <regex>
#include <sstream>
#include "managers/DataPaths.h"

namespace tetris {

namespace {
std::string currentTimestampString() {
    std::time_t now = std::time(nullptr);
    std::tm tmLocal{};
    localtime_s(&tmLocal, &now);
    std::ostringstream oss;
    oss << std::put_time(&tmLocal, "%Y-%m-%d %H:%M");
    return oss.str();
}

std::string escapeJson(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '"' || c == '\\') out.push_back('\\');
        if (c >= 32) out.push_back(c);
    }
    return out;
}
} // namespace

ScoreManager::ScoreManager() {
    DataPaths::ensureDirectoriesExist();
    loadConfig();
    loadHighScores();
    loadStats();
}

void ScoreManager::resetSession() {
    resetSession(GameMode::Classic, activeBlitzDurationSec_);
}

void ScoreManager::resetSession(GameMode mode, int blitzDurationSec) {
    score_ = 0;
    linesCleared_ = 0;
    currentLevel_ = 1;
    combo_ = -1;
    lastWasTetris_ = false;
    lastClearWasBackToBack_ = false;
    blitzMultiplier_ = 1;
    maxBlitzMultiplier_ = 1;
    frenzyActive_ = false;
    activeMode_ = mode;
    if (blitzDurationSec > 0) {
        activeBlitzDurationSec_ = blitzDurationSec;
    }
}

int ScoreManager::addLines(int lines) {
    if (lines <= 0) {
        return 0;
    }

    int basePoints = 0;
    switch (lines) {
        case 1: basePoints = 100; break;
        case 2: basePoints = 300; break;
        case 3: basePoints = 500; break;
        default: basePoints = 800; break; // 4-line Tetris! (800 x Level per TC-11)
    }

    const bool isBlitz = (activeMode_ == GameMode::Blitz);
    const int multFactor = isBlitz ? (blitzMultiplier_ * (frenzyActive_ ? 2 : 1)) : currentLevel_;
    int gained = basePoints * multFactor;
    lastClearWasBackToBack_ = false;

    // Back-to-Back 4-line Tetris bonus (+50% on consecutive Tetris clears)
    if (lines >= 4) {
        if (lastWasTetris_) {
            gained += 400 * multFactor;
            lastClearWasBackToBack_ = true;
        }
        lastWasTetris_ = true;
        ++totalTetrisCount_;
    } else {
        lastWasTetris_ = false;
    }

    // Combo streak bonus (FR-04)
    ++combo_;
    if (combo_ > 0) {
        gained += 50 * combo_ * multFactor;
    }

    // Escalate EA Tetris Blitz multiplier on clears (X1 -> X99)
    if (isBlitz) {
        int multGain = lines;
        if (lastClearWasBackToBack_) multGain += 2;
        if (frenzyActive_) multGain += 1;
        boostBlitzMultiplier(multGain);
    }

    score_ += gained;
    linesCleared_ += lines;
    currentLevel_ = 1 + (linesCleared_ / 10); // Level up every 10 lines (FR-06, TC-16)

    if (activeMode_ == GameMode::Blitz) {
        if (score_ > blitzHighScore_) blitzHighScore_ = score_;
    } else {
        if (score_ > highScore_) highScore_ = score_;
    }
    return gained;
}

void ScoreManager::onPieceLockedWithoutClear() {
    combo_ = -1;
}

void ScoreManager::addBonusPoints(int points) {
    if (points <= 0) return;
    score_ += points;
    if (activeMode_ == GameMode::Blitz) {
        if (score_ > blitzHighScore_) blitzHighScore_ = score_;
    } else {
        if (score_ > highScore_) highScore_ = score_;
    }
}

void ScoreManager::boostBlitzMultiplier(int delta) {
    if (delta <= 0) return;
    blitzMultiplier_ = std::min(BLITZ_MAX_MULTIPLIER, blitzMultiplier_ + delta);
    if (blitzMultiplier_ > maxBlitzMultiplier_) {
        maxBlitzMultiplier_ = blitzMultiplier_;
    }
}

void ScoreManager::addSoftDropPoints(int cells) {
    if (cells > 0) {
        score_ += cells;
        if (activeMode_ == GameMode::Blitz) {
            if (score_ > blitzHighScore_) blitzHighScore_ = score_;
        } else {
            if (score_ > highScore_) highScore_ = score_;
        }
    }
}

void ScoreManager::addHardDropPoints(int cells) {
    if (cells > 0) {
        score_ += cells * 2;
        if (activeMode_ == GameMode::Blitz) {
            if (score_ > blitzHighScore_) blitzHighScore_ = score_;
        } else {
            if (score_ > highScore_) highScore_ = score_;
        }
    }
}

float ScoreManager::getDropSpeed() const {
    if (activeMode_ == GameMode::Blitz) {
        return getDropSpeedForLevel(BLITZ_LOCKED_SPEED_LEVEL);
    }
    return getDropSpeedForLevel(currentLevel_);
}

float ScoreManager::getDropSpeedForLevel(int level) {
    if (level < 1) level = 1;
    if (level > 20) level = 20;
    // Official Tetris Guideline gravity curve: (0.8 - ((level - 1) * 0.007))^(level - 1)
    double base = 0.8 - ((level - 1) * 0.007);
    double interval = std::pow(base, static_cast<double>(level - 1));
    return static_cast<float>(std::max(0.0004, interval));
}

bool ScoreManager::saveHighScore(const std::string& playerName) {
    return saveHighScore(playerName, activeMode_, (activeMode_ == GameMode::Blitz) ? activeBlitzDurationSec_ : 0);
}

bool ScoreManager::saveHighScore(const std::string& playerName, GameMode mode, int durationSeconds) {
    DataPaths::ensureDirectoriesExist();
    ++totalGamesPlayed_;

    auto& targetBoard = (mode == GameMode::Blitz) ? blitzLeaderboard_ : leaderboard_;
    auto& targetTop = (mode == GameMode::Blitz) ? blitzHighScore_ : highScore_;

    if (score_ > 0) {
        HighScoreEntry entry;
        entry.playerName = playerName.empty() ? "NHOM 81" : playerName;
        entry.score = score_;
        entry.level = currentLevel_;
        entry.lines = linesCleared_;
        entry.mode = getGameModeKey(mode);
        entry.durationSeconds = (mode == GameMode::Blitz) ? durationSeconds : 0;
        entry.timestamp = currentTimestampString();
        targetBoard.push_back(entry);
    }

    auto sortEntries = [](std::vector<HighScoreEntry>& board) {
        std::sort(board.begin(), board.end(),
                  [](const HighScoreEntry& a, const HighScoreEntry& b) {
                      if (a.score != b.score) return a.score > b.score;
                      return a.lines > b.lines;
                  });
        if (board.size() > 10) {
            board.resize(10);
        }
    };

    sortEntries(leaderboard_);
    sortEntries(blitzLeaderboard_);

    if (!leaderboard_.empty() && leaderboard_.front().score > highScore_) {
        highScore_ = leaderboard_.front().score;
    }
    if (!blitzLeaderboard_.empty() && blitzLeaderboard_.front().score > blitzHighScore_) {
        blitzHighScore_ = blitzLeaderboard_.front().score;
    }
    if (score_ > targetTop) {
        targetTop = score_;
    }

    std::ofstream out(DataPaths::getHighScoresFile(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }

    std::vector<HighScoreEntry> allEntries;
    allEntries.reserve(leaderboard_.size() + blitzLeaderboard_.size());
    for (const auto& e : leaderboard_) allEntries.push_back(e);
    for (const auto& e : blitzLeaderboard_) allEntries.push_back(e);

    out << "{\n";
    out << "  \"topScore\": " << highScore_ << ",\n";
    out << "  \"blitzTopScore\": " << blitzHighScore_ << ",\n";
    out << "  \"entries\": [\n";
    for (size_t i = 0; i < allEntries.size(); ++i) {
        const auto& e = allEntries[i];
        out << "    {\"name\": \"" << escapeJson(e.playerName)
            << "\", \"score\": " << e.score
            << ", \"level\": " << e.level
            << ", \"lines\": " << e.lines
            << ", \"mode\": \"" << escapeJson(e.mode.empty() ? "classic" : e.mode)
            << "\", \"duration\": " << e.durationSeconds
            << ", \"date\": \"" << escapeJson(e.timestamp) << "\"}";
        if (i + 1 < allEntries.size()) out << ",";
        out << "\n";
    }
    out << "  ]\n}\n";
    out.close();

    saveStats();
    return true;
}

bool ScoreManager::loadHighScores() {
    const auto path = DataPaths::getHighScoresFile();
    if (!std::filesystem::exists(path)) {
        leaderboard_.clear();
        blitzLeaderboard_.clear();
        highScore_ = 0;
        blitzHighScore_ = 0;
        // Write initial clean file inside data/
        std::ofstream initOut(path, std::ios::binary | std::ios::trunc);
        if (initOut.is_open()) {
            initOut << "{\n  \"topScore\": 0,\n  \"blitzTopScore\": 0,\n  \"entries\": []\n}\n";
        }
        return true;
    }

    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) return false;

    std::ostringstream ss;
    ss << in.rdbuf();
    const std::string content = ss.str();

    leaderboard_.clear();
    blitzLeaderboard_.clear();
    highScore_ = 0;
    blitzHighScore_ = 0;

    std::smatch topMatch;
    if (std::regex_search(content, topMatch, std::regex("\"topScore\"\\s*:\\s*(\\d+)"))) {
        highScore_ = std::stoi(topMatch[1].str());
    }
    if (std::regex_search(content, topMatch, std::regex("\"blitzTopScore\"\\s*:\\s*(\\d+)"))) {
        blitzHighScore_ = std::stoi(topMatch[1].str());
    }

    // Flexible per-object parser supporting both legacy entries (no mode/duration) and new Blitz entries
    std::regex objRegex("\\{[^{}]*\\}");
    std::regex nameRx("\"name\"\\s*:\\s*\"([^\"]*)\"");
    std::regex scoreRx("\"score\"\\s*:\\s*(\\d+)");
    std::regex levelRx("\"level\"\\s*:\\s*(\\d+)");
    std::regex linesRx("\"lines\"\\s*:\\s*(\\d+)");
    std::regex modeRx("\"mode\"\\s*:\\s*\"([^\"]*)\"");
    std::regex durRx("\"duration\"\\s*:\\s*(\\d+)");
    std::regex dateRx("\"date\"\\s*:\\s*\"([^\"]*)\"");

    auto begin = std::sregex_iterator(content.begin(), content.end(), objRegex);
    auto end = std::sregex_iterator();
    for (auto it = begin; it != end; ++it) {
        const std::string obj = it->str();
        std::smatch mName, mScore, mLevel, mLines, mMode, mDur, mDate;
        if (!std::regex_search(obj, mName, nameRx) || !std::regex_search(obj, mScore, scoreRx)) {
            continue;
        }
        HighScoreEntry e;
        e.playerName = mName[1].str();
        e.score = std::stoi(mScore[1].str());
        e.level = std::regex_search(obj, mLevel, levelRx) ? std::stoi(mLevel[1].str()) : 1;
        e.lines = std::regex_search(obj, mLines, linesRx) ? std::stoi(mLines[1].str()) : 0;
        e.mode = std::regex_search(obj, mMode, modeRx) ? mMode[1].str() : "classic";
        e.durationSeconds = std::regex_search(obj, mDur, durRx) ? std::stoi(mDur[1].str()) : 0;
        e.timestamp = std::regex_search(obj, mDate, dateRx) ? mDate[1].str() : "";

        if (e.mode == "blitz") {
            blitzLeaderboard_.push_back(e);
            if (e.score > blitzHighScore_) blitzHighScore_ = e.score;
        } else {
            e.mode = "classic";
            leaderboard_.push_back(e);
            if (e.score > highScore_) highScore_ = e.score;
        }
    }

    auto sortEntries = [](std::vector<HighScoreEntry>& board) {
        std::sort(board.begin(), board.end(),
                  [](const HighScoreEntry& a, const HighScoreEntry& b) {
                      if (a.score != b.score) return a.score > b.score;
                      return a.lines > b.lines;
                  });
        if (board.size() > 10) {
            board.resize(10);
        }
    };
    sortEntries(leaderboard_);
    sortEntries(blitzLeaderboard_);
    return true;
}

bool ScoreManager::saveConfig() const {
    DataPaths::ensureDirectoriesExist();
    std::ofstream out(DataPaths::getConfigFile(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;
    out << "{\n"
        << "  \"sfxEnabled\": " << (config_.sfxEnabled ? "true" : "false") << ",\n"
        << "  \"bgmEnabled\": " << (config_.bgmEnabled ? "true" : "false") << ",\n"
        << "  \"masterVolume\": " << std::fixed << std::setprecision(2) << config_.masterVolume << ",\n"
        << "  \"dasSeconds\": " << std::fixed << std::setprecision(3) << config_.dasSeconds << ",\n"
        << "  \"arrSeconds\": " << std::fixed << std::setprecision(3) << config_.arrSeconds << "\n"
        << "}\n";
    return true;
}

bool ScoreManager::loadConfig() {
    const auto path = DataPaths::getConfigFile();
    if (!std::filesystem::exists(path)) {
        return saveConfig();
    }
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    const std::string c = ss.str();

    std::smatch m;
    if (std::regex_search(c, m, std::regex("\"sfxEnabled\"\\s*:\\s*(true|false)"))) {
        config_.sfxEnabled = (m[1].str() == "true");
    }
    if (std::regex_search(c, m, std::regex("\"bgmEnabled\"\\s*:\\s*(true|false)"))) {
        config_.bgmEnabled = (m[1].str() == "true");
    }
    if (std::regex_search(c, m, std::regex("\"masterVolume\"\\s*:\\s*([0-9.]+)"))) {
        config_.masterVolume = std::stof(m[1].str());
    }
    return true;
}

bool ScoreManager::saveStats() const {
    DataPaths::ensureDirectoriesExist();
    std::ofstream out(DataPaths::getStatsFile(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;
    out << "{\n"
        << "  \"totalGamesPlayed\": " << totalGamesPlayed_ << ",\n"
        << "  \"totalTetrisCount\": " << totalTetrisCount_ << ",\n"
        << "  \"allTimeHighScore\": " << highScore_ << "\n"
        << "}\n";
    return true;
}

bool ScoreManager::loadStats() {
    const auto path = DataPaths::getStatsFile();
    if (!std::filesystem::exists(path)) {
        return saveStats();
    }
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    const std::string c = ss.str();

    std::smatch m;
    if (std::regex_search(c, m, std::regex("\"totalGamesPlayed\"\\s*:\\s*(\\d+)"))) {
        totalGamesPlayed_ = std::stoi(m[1].str());
    }
    if (std::regex_search(c, m, std::regex("\"totalTetrisCount\"\\s*:\\s*(\\d+)"))) {
        totalTetrisCount_ = std::stoi(m[1].str());
    }
    return true;
}

} // namespace tetris
