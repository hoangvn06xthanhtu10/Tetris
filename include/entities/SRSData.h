#pragma once

#include <array>
#include <utility>
#include "core/Types.h"

namespace tetris {

struct KickOffset {
    int dx = 0;
    int dy = 0; // Grid coordinates: +dx right, +dy down
};

using KickTestSeries = std::array<KickOffset, 5>;

// Transition index helper: maps (fromState, toState) to 0..7
// 0: 0->1, 1: 1->0, 2: 1->2, 3: 2->1, 4: 2->3, 5: 3->2, 6: 3->0, 7: 0->3
inline int getKickTransitionIndex(int fromState, int toState) {
    fromState = ((fromState % 4) + 4) % 4;
    toState   = ((toState % 4) + 4) % 4;
    if (fromState == 0 && toState == 1) return 0;
    if (fromState == 1 && toState == 0) return 1;
    if (fromState == 1 && toState == 2) return 2;
    if (fromState == 2 && toState == 1) return 3;
    if (fromState == 2 && toState == 3) return 4;
    if (fromState == 3 && toState == 2) return 5;
    if (fromState == 3 && toState == 0) return 6;
    if (fromState == 0 && toState == 3) return 7;
    return 0;
}

// Official SRS Kick Table for 3x3 pieces (J, L, S, T, Z) in screen grid coords (+dy = down)
constexpr KickOffset JLSTZ_KICK_TABLE[8][5] = {
    // 0 -> 1 (0 -> R)
    { {0, 0}, {-1, 0}, {-1, -1}, {0, +2}, {-1, +2} },
    // 1 -> 0 (R -> 0)
    { {0, 0}, {+1, 0}, {+1, +1}, {0, -2}, {+1, -2} },
    // 1 -> 2 (R -> 2)
    { {0, 0}, {+1, 0}, {+1, +1}, {0, -2}, {+1, -2} },
    // 2 -> 1 (2 -> R)
    { {0, 0}, {-1, 0}, {-1, -1}, {0, +2}, {-1, +2} },
    // 2 -> 3 (2 -> L)
    { {0, 0}, {+1, 0}, {+1, -1}, {0, +2}, {+1, +2} },
    // 3 -> 2 (L -> 2)
    { {0, 0}, {-1, 0}, {-1, +1}, {0, -2}, {-1, -2} },
    // 3 -> 0 (L -> 0)
    { {0, 0}, {-1, 0}, {-1, +1}, {0, -2}, {-1, -2} },
    // 0 -> 3 (0 -> L)
    { {0, 0}, {+1, 0}, {+1, -1}, {0, +2}, {+1, +2} }
};

// Official Tetris Guideline 2009 SRS Kick Table dedicated to 4x4 I-Piece (+dy = down)
constexpr KickOffset I_KICK_TABLE[8][5] = {
    // 0 -> 1 (0 -> R)
    { {0, 0}, {-2, 0}, {+1, 0}, {-2, +1}, {+1, -2} },
    // 1 -> 0 (R -> 0)
    { {0, 0}, {+2, 0}, {-1, 0}, {+2, -1}, {-1, +2} },
    // 1 -> 2 (R -> 2)
    { {0, 0}, {-1, 0}, {+2, 0}, {-1, -2}, {+2, +1} },
    // 2 -> 1 (2 -> R)
    { {0, 0}, {+1, 0}, {-2, 0}, {+1, +2}, {-2, -1} },
    // 2 -> 3 (2 -> L)
    { {0, 0}, {+2, 0}, {-1, 0}, {+2, -1}, {-1, +2} },
    // 3 -> 2 (L -> 2)
    { {0, 0}, {-2, 0}, {+1, 0}, {-2, +1}, {+1, -2} },
    // 3 -> 0 (L -> 0)
    { {0, 0}, {+1, 0}, {-2, 0}, {+1, +2}, {-2, -1} },
    // 0 -> 3 (0 -> L)
    { {0, 0}, {-1, 0}, {+2, 0}, {-1, -2}, {+2, +1} }
};

inline KickTestSeries getSRSKickOffsets(PieceType type, int fromState, int toState) {
    KickTestSeries result{};
    if (type == PieceType::O) {
        for (auto& k : result) k = {0, 0};
        return result;
    }
    const int idx = getKickTransitionIndex(fromState, toState);
    const auto& table = (type == PieceType::I) ? I_KICK_TABLE[idx] : JLSTZ_KICK_TABLE[idx];
    for (size_t i = 0; i < 5; ++i) {
        result[i] = table[i];
    }
    return result;
}

} // namespace tetris
