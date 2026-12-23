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
constexpr int BOARD_ORIGIN_Y = 78; // Leaves room for HUST University Header Bar (y=14..69)

// Left Column Panels (Hold & Piece Statistics + HUST Campus Crest)
constexpr float LEFT_COL_X = 40.0f;
constexpr float LEFT_COL_W = 240.0f;
constexpr float HOLD_PANEL_Y = 78.0f;
constexpr float HOLD_PANEL_H = 178.0f;
constexpr float STATS_PANEL_Y = 270.0f;
constexpr float STATS_PANEL_H = 448.0f;

// Right Column Panels (Next 3 & Score/Level/Lines/Top Score)
constexpr float RIGHT_COL_X = 640.0f;
constexpr float RIGHT_COL_W = 240.0f;
constexpr float NEXT_PANEL_Y = 78.0f;
constexpr float NEXT_PANEL_H = 292.0f;
constexpr float SCORE_PANEL_Y = 384.0f;
constexpr float SCORE_PANEL_H = 334.0f;

// Shared Modal Overlay Geometry (used by both D2DRenderer and Mouse Hit-Testing)
constexpr float MENU_CARD_W = 500.0f;
constexpr float MENU_CARD_H = 524.0f;
constexpr float MENU_CARD_X = (VIRTUAL_WIDTH - MENU_CARD_W) * 0.5f;
constexpr float MENU_CARD_Y = (VIRTUAL_HEIGHT - MENU_CARD_H) * 0.5f + 10.0f;
constexpr float MENU_BTN_MARGIN_X = 48.0f;
constexpr float MENU_BTN_FIRST_Y = 208.0f;
constexpr float MENU_BTN_STEP_Y = 60.0f;
constexpr float MENU_BTN_H = 46.0f;

constexpr float PAUSE_CARD_W = 436.0f;
constexpr float PAUSE_CARD_H = 382.0f;
constexpr float PAUSE_CARD_X = (VIRTUAL_WIDTH - PAUSE_CARD_W) * 0.5f;
constexpr float PAUSE_CARD_Y = (VIRTUAL_HEIGHT - PAUSE_CARD_H) * 0.5f + 8.0f;
constexpr float PAUSE_BTN_MARGIN_X = 44.0f;
constexpr float PAUSE_BTN_FIRST_Y = 132.0f;
constexpr float PAUSE_BTN_STEP_Y = 62.0f;
constexpr float PAUSE_BTN_H = 46.0f;

constexpr float GAMEOVER_CARD_W = 456.0f;
constexpr float GAMEOVER_CARD_H = 424.0f;
constexpr float GAMEOVER_CARD_X = (VIRTUAL_WIDTH - GAMEOVER_CARD_W) * 0.5f;
constexpr float GAMEOVER_CARD_Y = (VIRTUAL_HEIGHT - GAMEOVER_CARD_H) * 0.5f + 8.0f;
constexpr float GAMEOVER_BTN_MARGIN_X = 46.0f;
constexpr float GAMEOVER_BTN_FIRST_Y = 166.0f;
constexpr float GAMEOVER_BTN_STEP_Y = 60.0f;
constexpr float GAMEOVER_BTN_H = 46.0f;

constexpr float HIGHSCORE_CARD_W = 640.0f;
constexpr float HIGHSCORE_CARD_H = 548.0f;
constexpr float HIGHSCORE_CARD_X = (VIRTUAL_WIDTH - HIGHSCORE_CARD_W) * 0.5f;
constexpr float HIGHSCORE_CARD_Y = (VIRTUAL_HEIGHT - HIGHSCORE_CARD_H) * 0.5f + 8.0f;
constexpr float HIGHSCORE_TAB_Y = 108.0f;
constexpr float HIGHSCORE_TAB_H = 34.0f;
constexpr float HIGHSCORE_TAB_W = 190.0f;
constexpr float HIGHSCORE_TAB_GAP = 16.0f;
constexpr float HIGHSCORE_TAB0_X = HIGHSCORE_CARD_X + (HIGHSCORE_CARD_W - (2.0f * HIGHSCORE_TAB_W + HIGHSCORE_TAB_GAP)) * 0.5f;
constexpr float HIGHSCORE_TAB1_X = HIGHSCORE_TAB0_X + HIGHSCORE_TAB_W + HIGHSCORE_TAB_GAP;

// Mode Select Modal Geometry (Classic vs Blitz + 90/120/150/180s)
constexpr float MODESELECT_CARD_W = 540.0f;
constexpr float MODESELECT_CARD_H = 548.0f;
constexpr float MODESELECT_CARD_X = (VIRTUAL_WIDTH - MODESELECT_CARD_W) * 0.5f;
constexpr float MODESELECT_CARD_Y = (VIRTUAL_HEIGHT - MODESELECT_CARD_H) * 0.5f + 8.0f;
constexpr float MODESELECT_MARGIN_X = 40.0f;
constexpr float MODESELECT_CLASSIC_Y = 128.0f;
constexpr float MODESELECT_CLASSIC_H = 82.0f;
constexpr float MODESELECT_BLITZ_Y = 224.0f;
constexpr float MODESELECT_BLITZ_H = 82.0f;
constexpr float MODESELECT_DUR_Y = 324.0f;
constexpr float MODESELECT_DUR_H = 44.0f;
constexpr float MODESELECT_DUR_GAP = 12.0f;
constexpr float MODESELECT_START_Y = 390.0f;
constexpr float MODESELECT_START_H = 48.0f;
constexpr float MODESELECT_BACK_Y = 450.0f;
constexpr float MODESELECT_BACK_H = 42.0f;

// ============================================================================
// HANOI UNIVERSITY OF SCIENCE AND TECHNOLOGY (HUST / ĐHBK HÀ NỘI) PALETTE
// Official Brand Guidelines: HUST Crimson Red (#CE1628) & HUST Gold (#F3C108)
// ============================================================================
constexpr Color HUST_RED            {0xCE, 0x16, 0x28, 255}; // Official HUST Red (RGB 206, 22, 40)
constexpr Color HUST_RED_BRIGHT     {0xE6, 0x22, 0x38, 255}; // Active Crimson Highlight
constexpr Color HUST_RED_DEEP       {0x8A, 0x0E, 0x1C, 255}; // Deep Royal Crimson
constexpr Color HUST_GOLD           {0xF3, 0xC1, 0x08, 255}; // Official HUST Gold (RGB 243, 193, 8)
constexpr Color HUST_GOLD_LIGHT     {0xFF, 0xDF, 0x73, 255}; // Soft Warm Gold Highlight
constexpr Color HUST_IVORY          {0xFF, 0xFA, 0xF2, 255}; // Academic Ivory White

// Layered Crimson-Burgundy UI Background Surfaces
constexpr Color BG_CANVAS           {0x18, 0x04, 0x08, 255}; // Window Clear Dark Garnet
constexpr Color BG_OUTER_TOP        {0x52, 0x0B, 0x17, 255}; // Outer Frame Top Crimson-Maroon
constexpr Color BG_OUTER            {0x2E, 0x07, 0x0F, 255}; // Outer Frame Mid Royal Burgundy
constexpr Color BG_OUTER_BOT        {0x19, 0x04, 0x08, 255}; // Outer Frame Bottom Deep Garnet
constexpr Color BG_HEADER_TOP       {0x98, 0x10, 0x20, 255}; // University Banner Top Crimson
constexpr Color BG_HEADER_BOT       {0x5C, 0x09, 0x14, 255}; // University Banner Bottom Crimson
constexpr Color BG_PANEL            {0x2B, 0x07, 0x10, 248}; // Side Panel Ruby-Burgundy Surface
constexpr Color BG_PANEL_HDR_TOP    {0x7C, 0x0E, 0x1C, 255}; // Panel Header Strip Top Crimson
constexpr Color BG_PANEL_HDR_BOT    {0x4E, 0x08, 0x12, 255}; // Panel Header Strip Bottom Crimson
constexpr Color BG_CARD_TOP         {0x36, 0x08, 0x13, 252}; // Modal Overlay Card Top
constexpr Color BG_CARD_BOT         {0x1F, 0x05, 0x0B, 252}; // Modal Overlay Card Bottom
constexpr Color BG_BOARD            {0x11, 0x03, 0x06, 255}; // High-Contrast Obsidian-Garnet Matrix

// Button Surfaces
constexpr Color BTN_ACTIVE_TOP      {0xCE, 0x16, 0x28, 255}; // HUST Red Active Top
constexpr Color BTN_ACTIVE_BOT      {0x8E, 0x0D, 0x1B, 255}; // HUST Red Active Bottom
constexpr Color BTN_IDLE_TOP        {0x3E, 0x0B, 0x15, 255}; // Idle Burgundy Top
constexpr Color BTN_IDLE_BOT        {0x28, 0x06, 0x0D, 255}; // Idle Burgundy Bottom
constexpr Color BTN_IDLE_BORDER     {0x70, 0x1B, 0x2A, 255}; // Subtle Ruby Button Border

// Borders, Grid & Accent Typography
constexpr Color BORDER_OUTER        {0xCE, 0x16, 0x28, 255}; // HUST Crimson Outer Frame
constexpr Color BORDER_GOLD         {0xF3, 0xC1, 0x08, 255}; // HUST Gold Trim & Active Border
constexpr Color BORDER_NEON         {0xD6, 0x28, 0x39, 255}; // Crimson Panel Border
constexpr Color GRID_LINE           {0x3B, 0x11, 0x1A, 255}; // Warm Ruby Matrix Grid Lines
constexpr Color TEXT_PRIMARY        {0xFF, 0xFA, 0xF5, 255}; // Crisp Warm Ivory-White
constexpr Color TEXT_SECONDARY      {0xE6, 0xBE, 0xC5, 255}; // Soft Rose-Ivory Secondary Text
constexpr Color LABEL_GOLD          {0xF3, 0xC1, 0x08, 255}; // HUST Gold Labels
constexpr Color LABEL_CYAN          {0xFF, 0xDF, 0x73, 255}; // Warm Gold Accent (replaces cold cyan)
constexpr Color LABEL_ORANGE        {0xFF, 0x9E, 0x40, 255}; // Warm Amber Accent
constexpr Color LABEL_GREEN         {0x4A, 0xDE, 0x80, 255}; // Emerald Stat Accent
constexpr Color LABEL_RED           {0xFF, 0x4D, 0x5E, 255}; // Bright Coral-Crimson Alert

} // namespace theme

} // namespace tetris
