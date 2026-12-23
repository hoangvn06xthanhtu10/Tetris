#pragma once

#include <array>
#include <cstdint>
#include <ostream>
#include <string>

namespace tetris {

constexpr int BOARD_COLS = 10;
constexpr int BOARD_ROWS = 20;
constexpr int MATRIX_SIZE = 4;
constexpr int NEXT_QUEUE_SIZE = 3;
constexpr float LOCK_DELAY_SECONDS = 0.50f;
constexpr int MAX_LOCK_RESETS = 15;
constexpr float SOFT_DROP_MULTIPLIER = 10.0f;

enum class PieceType : int {
    None = 0,
    I = 1,
    O = 2,
    T = 3,
    S = 4,
    Z = 5,
    J = 6,
    L = 7
};

constexpr std::array<PieceType, 7> ALL_PIECE_TYPES = {
    PieceType::I, PieceType::O, PieceType::T,
    PieceType::S, PieceType::Z, PieceType::J, PieceType::L
};

// Display order matching Slide 14 "THONG KE" panel: I, T, O, S, Z, J, L
constexpr std::array<PieceType, 7> STATS_DISPLAY_ORDER = {
    PieceType::I, PieceType::T, PieceType::O,
    PieceType::S, PieceType::Z, PieceType::J, PieceType::L
};

struct Color {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    uint8_t a = 255;

    constexpr Color() = default;
    constexpr Color(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255)
        : r(red), g(green), b(blue), a(alpha) {}
};

// Official Tetris Guideline Neon Palette (matching Slide 15 exact Hex codes)
inline constexpr Color getGuidelineColor(PieceType type) {
    switch (type) {
        case PieceType::I: return Color{0x00, 0xE5, 0xFF, 255}; // #00E5FF Cyan
        case PieceType::O: return Color{0xFF, 0xD6, 0x00, 255}; // #FFD600 Yellow
        case PieceType::T: return Color{0xAA, 0x00, 0xFF, 255}; // #AA00FF Purple
        case PieceType::S: return Color{0x00, 0xE6, 0x76, 255}; // #00E676 Green
        case PieceType::Z: return Color{0xFF, 0x17, 0x44, 255}; // #FF1744 Red
        case PieceType::J: return Color{0x29, 0x79, 0xFF, 255}; // #2979FF Blue
        case PieceType::L: return Color{0xFF, 0x91, 0x00, 255}; // #FF9100 Orange
        default:           return Color{0x1E, 0x29, 0x3B, 255};
    }
}

inline const char* getPieceName(PieceType type) {
    switch (type) {
        case PieceType::I: return "I";
        case PieceType::O: return "O";
        case PieceType::T: return "T";
        case PieceType::S: return "S";
        case PieceType::Z: return "Z";
        case PieceType::J: return "J";
        case PieceType::L: return "L";
        default:           return "-";
    }
}

inline std::ostream& operator<<(std::ostream& os, PieceType type) {
    return os << getPieceName(type);
}

enum class KeyAction {
    MoveLeft,
    MoveRight,
    SoftDrop,
    HardDrop,
    RotateCW,
    RotateCCW,
    Hold,
    Pause,
    Mute,
    MenuUp,
    MenuDown,
    Confirm,
    Back,
    Restart,
    ViewHighScores
};

enum class SoundEvent {
    Move,
    Rotate,
    SoftDrop,
    HardDrop,
    Lock,
    Hold,
    LineClear,
    TetrisClear,
    LevelUp,
    MenuSelect,
    GameOver
};

enum class StateId {
    Menu,
    ModeSelect,
    Playing,
    Paused,
    HighScores,
    GameOver
};

enum class GameMode {
    Classic,
    Blitz
};

enum class GameEndReason {
    None,
    BlockOut,
    TimeUp
};

enum class PowerUpType : uint8_t {
    None = 0,
    Magnet = 1,    // Gravity-pulls suspended blocks downward & auto-clears full rows
    TimeShift = 2, // Adds +5s to the Blitz countdown timer
    Super7 = 3     // Blasts bottom rows + massive bonus burst
};

constexpr std::array<int, 4> BLITZ_DURATION_OPTIONS = {90, 120, 150, 180};
constexpr int DEFAULT_BLITZ_DURATION_SECONDS = 120;
constexpr int BLITZ_LOCKED_SPEED_LEVEL = 20;
constexpr float BLITZ_FRENZY_DURATION_SECONDS = 10.0f;
constexpr float BLITZ_TIMESHIFT_BONUS_SECONDS = 5.0f;
constexpr int BLITZ_MAX_MULTIPLIER = 99;

inline std::string getGameModeKey(GameMode mode) {
    return (mode == GameMode::Blitz) ? "blitz" : "classic";
}

inline GameMode parseGameModeKey(const std::string& key) {
    return (key == "blitz") ? GameMode::Blitz : GameMode::Classic;
}

} // namespace tetris
