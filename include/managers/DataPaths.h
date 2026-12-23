#pragma once

#include <filesystem>
#include <string>

namespace tetris {

class DataPaths {
private:
    static std::filesystem::path customDataDir_;

public:
    static std::filesystem::path getExecutableDir();
    static std::filesystem::path getProjectOrAppRoot();
    static std::filesystem::path getDataDir();
    static std::filesystem::path getAudioDir();
    static std::filesystem::path getConfigFile();
    static std::filesystem::path getHighScoresFile();
    static std::filesystem::path getStatsFile();
    static std::filesystem::path getHustLogoFile();
    static std::filesystem::path getHustWordmarkFile();
    static std::filesystem::path getHustIconFile();

    static void setCustomDataDir(const std::filesystem::path& dir);
    static void clearCustomDataDir();
    static void ensureDirectoriesExist();
};

} // namespace tetris
