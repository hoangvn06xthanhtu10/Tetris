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
    score_ = 0;
    linesCleared_ = 0;
    currentLevel_ = 1;
    combo_ = -1;
    lastWasTetris_ = false;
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

    int gained = basePoints * currentLevel_;

    // Back-to-Back 4-line Tetris bonus (+50% on consecutive Tetris clears)
    if (lines >= 4) {
        if (lastWasTetris_) {
            gained += 400 * currentLevel_;
        }
        lastWasTetris_ = true;
        ++totalTetrisCount_;
    } else {
        lastWasTetris_ = false;
    }

    // Combo streak bonus (FR-04)
    ++combo_;
    if (combo_ > 0) {
        gained += 50 * combo_ * currentLevel_;
    }

    score_ += gained;
    linesCleared_ += lines;
    currentLevel_ = 1 + (linesCleared_ / 10); // Level up every 10 lines (FR-06, TC-16)

    if (score_ > highScore_) {
        highScore_ = score_;
    }
    return gained;
}

void ScoreManager::onPieceLockedWithoutClear() {
    combo_ = -1;
}

void ScoreManager::addSoftDropPoints(int cells) {
    if (cells > 0) {
        score_ += cells;
        if (score_ > highScore_) highScore_ = score_;
    }
}

void ScoreManager::addHardDropPoints(int cells) {
    if (cells > 0) {
        score_ += cells * 2;
        if (score_ > highScore_) highScore_ = score_;
    }
}

float ScoreManager::getDropSpeed() const {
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
    DataPaths::ensureDirectoriesExist();
    ++totalGamesPlayed_;

    if (score_ > 0) {
        HighScoreEntry entry;
        entry.playerName = playerName.empty() ? "NHOM 81" : playerName;
        entry.score = score_;
        entry.level = currentLevel_;
        entry.lines = linesCleared_;
        entry.timestamp = currentTimestampString();
        leaderboard_.push_back(entry);
    }

    std::sort(leaderboard_.begin(), leaderboard_.end(),
              [](const HighScoreEntry& a, const HighScoreEntry& b) {
                  if (a.score != b.score) return a.score > b.score;
                  return a.lines > b.lines;
              });

    if (leaderboard_.size() > 10) {
        leaderboard_.resize(10);
    }
    if (!leaderboard_.empty() && leaderboard_.front().score > highScore_) {
        highScore_ = leaderboard_.front().score;
    }

    std::ofstream out(DataPaths::getHighScoresFile(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }

    out << "{\n";
    out << "  \"topScore\": " << highScore_ << ",\n";
    out << "  \"entries\": [\n";
    for (size_t i = 0; i < leaderboard_.size(); ++i) {
        const auto& e = leaderboard_[i];
        out << "    {\"name\": \"" << escapeJson(e.playerName)
            << "\", \"score\": " << e.score
            << ", \"level\": " << e.level
            << ", \"lines\": " << e.lines
            << ", \"date\": \"" << escapeJson(e.timestamp) << "\"}";
        if (i + 1 < leaderboard_.size()) out << ",";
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
        highScore_ = 0;
        // Write initial clean file inside data/
        std::ofstream initOut(path, std::ios::binary | std::ios::trunc);
        if (initOut.is_open()) {
            initOut << "{\n  \"topScore\": 0,\n  \"entries\": []\n}\n";
        }
        return true;
    }

    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) return false;

    std::ostringstream ss;
    ss << in.rdbuf();
    const std::string content = ss.str();

    leaderboard_.clear();
    highScore_ = 0;

    std::smatch topMatch;
    std::regex topRegex("\"topScore\"\\s*:\\s*(\\d+)");
    if (std::regex_search(content, topMatch, topRegex)) {
        highScore_ = std::stoi(topMatch[1].str());
    }

    std::regex entryRegex(
        "\\{\\s*\"name\"\\s*:\\s*\"([^\"]*)\"\\s*,\\s*\"score\"\\s*:\\s*(\\d+)\\s*,\\s*\"level\"\\s*:\\s*(\\d+)\\s*,\\s*\"lines\"\\s*:\\s*(\\d+)\\s*,\\s*\"date\"\\s*:\\s*\"([^\"]*)\"\\s*\\}"
    );
    auto begin = std::sregex_iterator(content.begin(), content.end(), entryRegex);
    auto end = std::sregex_iterator();
    for (auto it = begin; it != end; ++it) {
        HighScoreEntry e;
        e.playerName = (*it)[1].str();
        e.score = std::stoi((*it)[2].str());
        e.level = std::stoi((*it)[3].str());
        e.lines = std::stoi((*it)[4].str());
        e.timestamp = (*it)[5].str();
        leaderboard_.push_back(e);
        if (e.score > highScore_) highScore_ = e.score;
    }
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
