#include "managers/DataPaths.h"
#include <windows.h>

namespace tetris {

std::filesystem::path DataPaths::customDataDir_{};

std::filesystem::path DataPaths::getExecutableDir() {
    wchar_t buffer[MAX_PATH]{};
    DWORD len = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return std::filesystem::current_path();
    }
    return std::filesystem::path(buffer).parent_path();
}

std::filesystem::path DataPaths::getProjectOrAppRoot() {
    const auto exeDir = getExecutableDir();
    // Installed mode: data/ sits directly next to TetrisOOP.exe
    if (std::filesystem::exists(exeDir / "data") && !std::filesystem::exists(exeDir / "CMakeLists.txt")) {
        return exeDir;
    }
    // Development/Test mode: walk up to 3 parent levels to locate project root containing CMakeLists.txt
    auto cursor = exeDir;
    for (int i = 0; i < 4; ++i) {
        if (std::filesystem::exists(cursor / "CMakeLists.txt")) {
            return cursor;
        }
        if (!cursor.has_parent_path() || cursor.parent_path() == cursor) {
            break;
        }
        cursor = cursor.parent_path();
    }
    return exeDir;
}

std::filesystem::path DataPaths::getDataDir() {
    if (!customDataDir_.empty()) {
        return customDataDir_;
    }
    return getProjectOrAppRoot() / "data";
}

std::filesystem::path DataPaths::getAudioDir() {
    return getDataDir() / "audio";
}

std::filesystem::path DataPaths::getConfigFile() {
    return getDataDir() / "config.json";
}

std::filesystem::path DataPaths::getHighScoresFile() {
    return getDataDir() / "highscores.json";
}

std::filesystem::path DataPaths::getStatsFile() {
    return getDataDir() / "stats.json";
}

std::filesystem::path DataPaths::getHustLogoFile() {
    const auto customCandidate = getDataDir() / "hust_logo.png";
    if (std::filesystem::exists(customCandidate)) {
        return customCandidate;
    }
    return getProjectOrAppRoot() / "data" / "hust_logo.png";
}

std::filesystem::path DataPaths::getHustWordmarkFile() {
    const auto customCandidate = getDataDir() / "hust_wordmark.png";
    if (std::filesystem::exists(customCandidate)) {
        return customCandidate;
    }
    return getProjectOrAppRoot() / "data" / "hust_wordmark.png";
}

std::filesystem::path DataPaths::getHustIconFile() {
    const auto customCandidate = getDataDir() / "hust_icon.ico";
    if (std::filesystem::exists(customCandidate)) {
        return customCandidate;
    }
    return getProjectOrAppRoot() / "data" / "hust_icon.ico";
}

void DataPaths::setCustomDataDir(const std::filesystem::path& dir) {
    customDataDir_ = dir;
    ensureDirectoriesExist();
}

void DataPaths::clearCustomDataDir() {
    customDataDir_.clear();
}

void DataPaths::ensureDirectoriesExist() {
    std::error_code ec;
    std::filesystem::create_directories(getDataDir(), ec);
    std::filesystem::create_directories(getAudioDir(), ec);
}

} // namespace tetris
