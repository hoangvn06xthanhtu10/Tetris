#pragma once

#include "core/Types.h"

namespace tetris {

namespace theme {

constexpr int VIRTUAL_WIDTH = 920;
constexpr int VIRTUAL_HEIGHT = 768;

constexpr int CELL_SIZE = 32;
constexpr int BOARD_PIXEL_W = BOARD_COLS * CELL_SIZE; // 320
constexpr int BOARD_PIXEL_H = BOARD_ROWS * CELL_SIZE; // 640
constexpr int BOARD_ORIGIN_X = (VIRTUAL_WIDTH - BOARD_PIXEL_W) / 2; // 300
constexpr int BOARD_ORIGIN_Y = 74;

// Left Column Panels (Hold & Piece Statistics)
constexpr float LEFT_COL_X = 44.0f;
constexpr float LEFT_COL_W = 232.0f;
constexpr float HOLD_PANEL_Y = 74.0f;
constexpr float HOLD_PANEL_H = 178.0f;
constexpr float STATS_PANEL_Y = 274.0f;
constexpr float STATS_PANEL_H = 440.0f;

// Right Column Panels (Next 3 & Score/Level/Lines/Top Score)
constexpr float RIGHT_COL_X = 644.0f;
constexpr float RIGHT_COL_W = 232.0f;
constexpr float NEXT_PANEL_Y = 74.0f;
constexpr float NEXT_PANEL_H = 292.0f;
constexpr float SCORE_PANEL_Y = 386.0f;
constexpr float SCORE_PANEL_H = 328.0f;

// Deep Slate / Cyberpunk Neon UI Colors (matching Slide 14 & 15)
constexpr Color BG_OUTER        {0x0B, 0x12, 0x20, 255};
constexpr Color BG_PANEL        {0x12, 0x1D, 0x31, 255};
constexpr Color BG_BOARD        {0x08, 0x0D, 0x18, 255};
constexpr Color BORDER_OUTER    {0x64, 0x8B, 0xB2, 255};
constexpr Color BORDER_NEON     {0x38, 0xBD, 0xF8, 255};
constexpr Color GRID_LINE       {0x1E, 0x29, 0x3B, 255};
constexpr Color TEXT_PRIMARY    {0xF8, 0xFA, 0xFC, 255};
constexpr Color TEXT_SECONDARY  {0x94, 0xA3, 0xB8, 255};
constexpr Color LABEL_CYAN      {0x38, 0xBD, 0xF8, 255};
constexpr Color LABEL_ORANGE    {0xFF, 0x91, 0x00, 255};
constexpr Color LABEL_GREEN     {0x00, 0xE6, 0x76, 255};
constexpr Color LABEL_GOLD      {0xFF, 0xD6, 0x00, 255};
constexpr Color LABEL_RED       {0xFF, 0x17, 0x44, 255};

} // namespace theme

} // namespace tetris
