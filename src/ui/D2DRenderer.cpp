#include "ui/D2DRenderer.h"

#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <vector>

#include "core/GameEngine.h"
#include "factory/TetrominoFactory.h"
#include "states/GameOverState.h"
#include "states/MenuState.h"
#include "states/PauseState.h"
#include "ui/Theme.h"

namespace tetris {

namespace {

template <typename T>
void SafeRelease(T*& ptr) {
    if (ptr) {
        ptr->Release();
        ptr = nullptr;
    }
}

D2D1_COLOR_F toD2DColor(Color c, float alphaOverride = -1.0f) {
    const float a = (alphaOverride >= 0.0f) ? alphaOverride : (static_cast<float>(c.a) / 255.0f);
    return D2D1::ColorF(
        static_cast<float>(c.r) / 255.0f,
        static_cast<float>(c.g) / 255.0f,
        static_cast<float>(c.b) / 255.0f,
        a
    );
}

std::wstring formatScoreSixDigits(int value) {
    if (value < 0) value = 0;
    std::wostringstream oss;
    oss << std::setw(6) << std::setfill(L'0') << value;
    std::wstring raw = oss.str();
    std::wstring result;
    int count = 0;
    for (int i = static_cast<int>(raw.size()) - 1; i >= 0; --i) {
        if (count > 0 && count % 3 == 0) {
            result.insert(result.begin(), L',');
        }
        result.insert(result.begin(), raw[i]);
        ++count;
    }
    return result;
}

std::wstring formatTwoDigits(int value) {
    std::wostringstream oss;
    oss << std::setw(2) << std::setfill(L'0') << value;
    return oss.str();
}

std::wstring utf8ToWide(const std::string& str) {
    if (str.empty()) return L"";
    int needed = MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), nullptr, 0);
    if (needed <= 0) return L"";
    std::wstring out(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), out.data(), needed);
    return out;
}

void drawText(ID2D1RenderTarget* rt, IDWriteTextFormat* fmt, const std::wstring& text,
              D2D1_RECT_F rect, Color col,
              DWRITE_TEXT_ALIGNMENT hAlign = DWRITE_TEXT_ALIGNMENT_LEADING,
              DWRITE_PARAGRAPH_ALIGNMENT vAlign = DWRITE_PARAGRAPH_ALIGNMENT_NEAR) {
    if (!rt || !fmt) return;
    fmt->SetTextAlignment(hAlign);
    fmt->SetParagraphAlignment(vAlign);
    ID2D1SolidColorBrush* brush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(col), &brush))) {
        rt->DrawTextW(text.c_str(), static_cast<UINT32>(text.size()), fmt, rect, brush);
        SafeRelease(brush);
    }
}

void drawRoundedPanel(ID2D1RenderTarget* rt, float x, float y, float w, float h,
                      float radius, Color fillCol, Color borderCol, float strokeWidth = 1.6f) {
    D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), radius, radius);
    ID2D1SolidColorBrush* fillBrush = nullptr;
    ID2D1SolidColorBrush* borderBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(fillCol), &fillBrush))) {
        rt->FillRoundedRectangle(rr, fillBrush);
        SafeRelease(fillBrush);
    }
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(borderCol), &borderBrush))) {
        rt->DrawRoundedRectangle(rr, borderBrush, strokeWidth);
        SafeRelease(borderBrush);
    }
}

} // namespace

D2DRenderer::D2DRenderer() = default;

D2DRenderer::~D2DRenderer() {
    shutdown();
}

bool D2DRenderer::initialize(void* hwnd) {
    hwnd_ = hwnd;
    if (initialized_) {
        return true;
    }

    HRESULT hrCo = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(hrCo)) {
        comInitialized_ = true;
    }

    HRESULT hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &d2dFactory_);
    if (FAILED(hr)) return false;

    hr = DWriteCreateFactory(
        DWRITE_FACTORY_TYPE_SHARED,
        __uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown**>(&dwriteFactory_)
    );
    if (FAILED(hr)) return false;

    hr = CoCreateInstance(
        CLSID_WICImagingFactory,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&wicFactory_)
    );
    if (FAILED(hr)) return false;

    if (!createTextFormats()) {
        return false;
    }

    if (hwnd_) {
        ensureHwndTarget();
    }

    initialized_ = true;
    return true;
}

bool D2DRenderer::createTextFormats() {
    auto makeFmt = [&](const wchar_t* family, DWRITE_FONT_WEIGHT weight, float size, IDWriteTextFormat** outFmt) {
        return SUCCEEDED(dwriteFactory_->CreateTextFormat(
            family, nullptr, weight, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
            size, L"vi-VN", outFmt
        ));
    };

    return makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_BLACK, 34.0f, &fmtTitle_) &&
           makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD, 16.0f, &fmtHeader_) &&
           makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD, 13.5f, &fmtPanelLabel_) &&
           makeFmt(L"Consolas", DWRITE_FONT_WEIGHT_BOLD, 27.0f, &fmtStatValue_) &&
           makeFmt(L"Consolas", DWRITE_FONT_WEIGHT_BOLD, 21.0f, &fmtStatSub_) &&
           makeFmt(L"Consolas", DWRITE_FONT_WEIGHT_SEMI_BOLD, 17.0f, &fmtMonoCount_) &&
           makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_MEDIUM, 13.0f, &fmtFooter_) &&
           makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD, 18.0f, &fmtMenuBtn_) &&
           makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_BLACK, 28.0f, &fmtBanner_);
}

bool D2DRenderer::ensureHwndTarget() {
    if (!hwnd_ || !d2dFactory_) return false;
    if (hwndRT_) return true;

    RECT rc{};
    GetClientRect(static_cast<HWND>(hwnd_), &rc);
    D2D1_SIZE_U size = D2D1::SizeU(
        std::max<UINT32>(1, static_cast<UINT32>(rc.right - rc.left)),
        std::max<UINT32>(1, static_cast<UINT32>(rc.bottom - rc.top))
    );

    D2D1_RENDER_TARGET_PROPERTIES rtProps = D2D1::RenderTargetProperties();
    rtProps.dpiX = 96.0f;
    rtProps.dpiY = 96.0f;

    HRESULT hr = d2dFactory_->CreateHwndRenderTarget(
        rtProps,
        D2D1::HwndRenderTargetProperties(static_cast<HWND>(hwnd_), size),
        &hwndRT_
    );
    return SUCCEEDED(hr);
}

void D2DRenderer::discardHwndTarget() {
    SafeRelease(hwndRT_);
}

void D2DRenderer::onResize(unsigned int width, unsigned int height) {
    if (hwndRT_ && width > 0 && height > 0) {
        hwndRT_->Resize(D2D1::SizeU(width, height));
    }
}

void D2DRenderer::shutdown() {
    SafeRelease(fmtTitle_);
    SafeRelease(fmtHeader_);
    SafeRelease(fmtPanelLabel_);
    SafeRelease(fmtStatValue_);
    SafeRelease(fmtStatSub_);
    SafeRelease(fmtMonoCount_);
    SafeRelease(fmtFooter_);
    SafeRelease(fmtMenuBtn_);
    SafeRelease(fmtBanner_);
    discardHwndTarget();
    SafeRelease(wicFactory_);
    SafeRelease(dwriteFactory_);
    SafeRelease(d2dFactory_);
    if (comInitialized_) {
        CoUninitialize();
        comInitialized_ = false;
    }
    initialized_ = false;
}

void D2DRenderer::drawNeonBlock(ID2D1RenderTarget* rt, float x, float y, float size, Color color, bool isGhost) {
    const float pad = 1.2f;
    D2D1_ROUNDED_RECT outerRect = D2D1::RoundedRect(
        D2D1::RectF(x + pad, y + pad, x + size - pad, y + size - pad), 3.5f, 3.5f
    );

    if (isGhost) {
        ID2D1SolidColorBrush* ghostFill = nullptr;
        ID2D1SolidColorBrush* ghostStroke = nullptr;
        if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(color, 0.16f), &ghostFill))) {
            rt->FillRoundedRectangle(outerRect, ghostFill);
            SafeRelease(ghostFill);
        }
        if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(color, 0.80f), &ghostStroke))) {
            rt->DrawRoundedRectangle(outerRect, ghostStroke, 1.8f);
            SafeRelease(ghostStroke);
        }
        return;
    }

    ID2D1SolidColorBrush* baseBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(color, 0.96f), &baseBrush))) {
        rt->FillRoundedRectangle(outerRect, baseBrush);
        SafeRelease(baseBrush);
    }

    // Subtle glossy top-left highlight for modern neon depth
    ID2D1SolidColorBrush* hiBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.26f), &hiBrush))) {
        D2D1_ROUNDED_RECT innerHi = D2D1::RoundedRect(
            D2D1::RectF(x + 3.5f, y + 3.5f, x + size - 3.5f, y + size * 0.44f), 2.0f, 2.0f
        );
        rt->FillRoundedRectangle(innerHi, hiBrush);
        SafeRelease(hiBrush);
    }

    ID2D1SolidColorBrush* rimBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.35f), &rimBrush))) {
        rt->DrawRoundedRectangle(outerRect, rimBrush, 1.0f);
        SafeRelease(rimBrush);
    }
}

void D2DRenderer::drawMiniPieceCentered(ID2D1RenderTarget* rt, PieceType type,
                                        float boxX, float boxY, float boxW, float boxH,
                                        float cellPx, bool dimmed) {
    if (type == PieceType::None) return;
    auto sample = TetrominoFactory::createPiece(type);
    const auto cells = sample->getOccupiedCellsAt(0, 0);
    if (cells.empty()) return;

    int minX = 99, maxX = -99, minY = 99, maxY = -99;
    for (const auto& c : cells) {
        minX = std::min(minX, c.x);
        maxX = std::max(maxX, c.x);
        minY = std::min(minY, c.y);
        maxY = std::max(maxY, c.y);
    }
    const float pieceW = static_cast<float>(maxX - minX + 1) * cellPx;
    const float pieceH = static_cast<float>(maxY - minY + 1) * cellPx;
    const float startX = boxX + (boxW - pieceW) * 0.5f;
    const float startY = boxY + (boxH - pieceH) * 0.5f;

    Color col = sample->getColor();
    if (dimmed) {
        col.r = static_cast<uint8_t>(col.r / 2);
        col.g = static_cast<uint8_t>(col.g / 2);
        col.b = static_cast<uint8_t>(col.b / 2);
    }

    for (const auto& c : cells) {
        const float px = startX + static_cast<float>(c.x - minX) * cellPx;
        const float py = startY + static_cast<float>(c.y - minY) * cellPx;
        drawNeonBlock(rt, px, py, cellPx, col, false);
    }
}

void D2DRenderer::drawGameplayLayout(ID2D1RenderTarget* rt, GameEngine& engine) {
    using namespace theme;
    const auto& board = engine.getBoard();
    const auto& scoreMgr = engine.getScoreManager();

    // Outer rounded frame matching Slide 14
    drawRoundedPanel(rt, 12.0f, 10.0f, VIRTUAL_WIDTH - 24.0f, VIRTUAL_HEIGHT - 20.0f,
                     14.0f, BG_OUTER, BORDER_OUTER, 3.0f);

    // Multi-colored TETRIS Title matching Slide 14 letter colors (T-E-T-R-I-S)
    struct TitleLetter { wchar_t ch; Color col; };
    const TitleLetter letters[6] = {
        {L'T', getGuidelineColor(PieceType::I)}, // Cyan
        {L'E', getGuidelineColor(PieceType::J)}, // Blue
        {L'T', getGuidelineColor(PieceType::L)}, // Orange
        {L'R', getGuidelineColor(PieceType::O)}, // Yellow
        {L'I', getGuidelineColor(PieceType::S)}, // Green
        {L'S', getGuidelineColor(PieceType::Z)}  // Red
    };
    const float letterSpacing = 28.0f;
    const float titleStartX = (VIRTUAL_WIDTH - 6.0f * letterSpacing) * 0.5f;
    for (int i = 0; i < 6; ++i) {
        std::wstring chStr(1, letters[i].ch);
        float lx = titleStartX + i * letterSpacing;
        drawText(rt, fmtTitle_, chStr, D2D1::RectF(lx, 16.0f, lx + letterSpacing, 66.0f),
                 letters[i].col, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    // ==================== LEFT COLUMN ====================
    // 1. HOLD (C) Panel
    drawRoundedPanel(rt, LEFT_COL_X, HOLD_PANEL_Y, LEFT_COL_W, HOLD_PANEL_H, 10.0f, BG_PANEL, BORDER_NEON, 1.5f);
    drawText(rt, fmtHeader_, L"HOLD (C)",
             D2D1::RectF(LEFT_COL_X, HOLD_PANEL_Y + 12.0f, LEFT_COL_X + LEFT_COL_W, HOLD_PANEL_Y + 38.0f),
             LABEL_CYAN, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    if (const Tetromino* held = board.getHoldPiece()) {
        drawMiniPieceCentered(rt, held->getType(),
                              LEFT_COL_X + 16.0f, HOLD_PANEL_Y + 42.0f,
                              LEFT_COL_W - 32.0f, HOLD_PANEL_H - 54.0f,
                              28.0f, !board.canHold());
    } else {
        drawText(rt, fmtFooter_, L"Trống (Nhấn C)",
                 D2D1::RectF(LEFT_COL_X, HOLD_PANEL_Y + 50.0f, LEFT_COL_X + LEFT_COL_W, HOLD_PANEL_Y + HOLD_PANEL_H - 12.0f),
                 TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    // 2. THONG KE (Piece Statistics) Panel
    drawRoundedPanel(rt, LEFT_COL_X, STATS_PANEL_Y, LEFT_COL_W, STATS_PANEL_H, 10.0f, BG_PANEL, BORDER_NEON, 1.5f);
    drawText(rt, fmtHeader_, L"THỐNG KÊ",
             D2D1::RectF(LEFT_COL_X, STATS_PANEL_Y + 14.0f, LEFT_COL_X + LEFT_COL_W, STATS_PANEL_Y + 42.0f),
             LABEL_ORANGE, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    for (size_t i = 0; i < STATS_DISPLAY_ORDER.size(); ++i) {
        const PieceType pt = STATS_DISPLAY_ORDER[i];
        const float rowY = STATS_PANEL_Y + 62.0f + static_cast<float>(i) * 44.0f;
        drawNeonBlock(rt, LEFT_COL_X + 34.0f, rowY, 22.0f, getGuidelineColor(pt), false);

        std::wostringstream statLine;
        statLine << utf8ToWide(getPieceName(pt)) << L": " << board.getPieceStat(pt);
        drawText(rt, fmtMonoCount_, statLine.str(),
                 D2D1::RectF(LEFT_COL_X + 68.0f, rowY - 2.0f, LEFT_COL_X + LEFT_COL_W - 16.0f, rowY + 24.0f),
                 TEXT_PRIMARY, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    // Audio & FPS Badge at bottom of Statistics Panel
    std::wostringstream sysLine;
    sysLine << L"Âm thanh: " << ((engine.getSoundManager().isSFXEnabled() || engine.getSoundManager().isBGMEnabled()) ? L"BẬT (M)" : L"TẮT (M)")
            << L"  |  " << static_cast<int>(std::round(engine.getCurrentFps())) << L" FPS";
    drawText(rt, fmtFooter_, sysLine.str(),
             D2D1::RectF(LEFT_COL_X + 8.0f, STATS_PANEL_Y + STATS_PANEL_H - 36.0f, LEFT_COL_X + LEFT_COL_W - 8.0f, STATS_PANEL_Y + STATS_PANEL_H - 8.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    // ==================== CENTER COLUMN (10x20 MATRIX) ====================
    const float bx = static_cast<float>(BOARD_ORIGIN_X);
    const float by = static_cast<float>(BOARD_ORIGIN_Y);
    const float bw = static_cast<float>(BOARD_PIXEL_W);
    const float bh = static_cast<float>(BOARD_PIXEL_H);

    // Board dark background
    ID2D1SolidColorBrush* boardBgBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(BG_BOARD), &boardBgBrush))) {
        rt->FillRectangle(D2D1::RectF(bx, by, bx + bw, by + bh), boardBgBrush);
        SafeRelease(boardBgBrush);
    }

    // Subtle matrix grid lines
    ID2D1SolidColorBrush* gridBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(GRID_LINE), &gridBrush))) {
        for (int c = 1; c < BOARD_COLS; ++c) {
            float gx = bx + static_cast<float>(c * CELL_SIZE);
            rt->DrawLine(D2D1::Point2F(gx, by), D2D1::Point2F(gx, by + bh), gridBrush, 1.0f);
        }
        for (int r = 1; r < BOARD_ROWS; ++r) {
            float gy = by + static_cast<float>(r * CELL_SIZE);
            rt->DrawLine(D2D1::Point2F(bx, gy), D2D1::Point2F(bx + bw, gy), gridBrush, 1.0f);
        }
        SafeRelease(gridBrush);
    }

    // Locked matrix blocks
    for (int r = 0; r < BOARD_ROWS; ++r) {
        for (int c = 0; c < BOARD_COLS; ++c) {
            int val = board.getCell(r, c);
            if (val != 0) {
                PieceType pt = static_cast<PieceType>(val);
                drawNeonBlock(rt,
                              bx + static_cast<float>(c * CELL_SIZE),
                              by + static_cast<float>(r * CELL_SIZE),
                              static_cast<float>(CELL_SIZE),
                              getGuidelineColor(pt), false);
            }
        }
    }

    // Ghost Piece & Active Falling Piece
    if (const Tetromino* active = board.getCurrentPiece()) {
        const int ghostY = board.getGhostY();
        if (ghostY > active->getY()) {
            for (const auto& cell : active->getOccupiedCellsAt(active->getX(), ghostY)) {
                if (cell.y >= 0 && cell.y < BOARD_ROWS && cell.x >= 0 && cell.x < BOARD_COLS) {
                    drawNeonBlock(rt,
                                  bx + static_cast<float>(cell.x * CELL_SIZE),
                                  by + static_cast<float>(cell.y * CELL_SIZE),
                                  static_cast<float>(CELL_SIZE),
                                  active->getColor(), true);
                }
            }
        }

        for (const auto& cell : active->getOccupiedCells()) {
            if (cell.y >= 0 && cell.y < BOARD_ROWS && cell.x >= 0 && cell.x < BOARD_COLS) {
                drawNeonBlock(rt,
                              bx + static_cast<float>(cell.x * CELL_SIZE),
                              by + static_cast<float>(cell.y * CELL_SIZE),
                              static_cast<float>(CELL_SIZE),
                              active->getColor(), false);
            }
        }
    }

    // Bright Cyan Playfield Outer Border
    ID2D1SolidColorBrush* boardBorderBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(BORDER_NEON), &boardBorderBrush))) {
        rt->DrawRectangle(D2D1::RectF(bx, by, bx + bw, by + bh), boardBorderBrush, 2.2f);
        SafeRelease(boardBorderBrush);
    }

    // Special 4-Line "TETRIS!" Celebration Banner (TC-11)
    if (board.getTetrisBannerTimer() > 0.0f) {
        drawRoundedPanel(rt, bx + 28.0f, by + 110.0f, bw - 56.0f, 64.0f, 10.0f,
                         Color{0x0F, 0x17, 0x2A, 235}, LABEL_GOLD, 2.4f);
        drawText(rt, fmtBanner_, L"TETRIS! +800×LV",
                 D2D1::RectF(bx + 28.0f, by + 110.0f, bx + bw - 28.0f, by + 174.0f),
                 LABEL_GOLD, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    // ==================== RIGHT COLUMN ====================
    // 1. NEXT (3) Queue Panel
    drawRoundedPanel(rt, RIGHT_COL_X, NEXT_PANEL_Y, RIGHT_COL_W, NEXT_PANEL_H, 10.0f, BG_PANEL, BORDER_NEON, 1.5f);
    drawText(rt, fmtHeader_, L"NEXT (3)",
             D2D1::RectF(RIGHT_COL_X, NEXT_PANEL_Y + 12.0f, RIGHT_COL_X + RIGHT_COL_W, NEXT_PANEL_Y + 38.0f),
             LABEL_CYAN, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    const auto nextThree = const_cast<Board&>(board).getNextQueue(NEXT_QUEUE_SIZE);
    for (size_t i = 0; i < nextThree.size(); ++i) {
        const float slotY = NEXT_PANEL_Y + 46.0f + static_cast<float>(i) * 78.0f;
        const float cellPx = (i == 0) ? 25.0f : 21.0f;
        drawMiniPieceCentered(rt, nextThree[i],
                              RIGHT_COL_X + 18.0f, slotY,
                              RIGHT_COL_W - 36.0f, 70.0f, cellPx, false);
    }

    // 2. SCORE / LEVEL / LINES / TOP SCORE Panel (matching Slide 14 typography & colors)
    drawRoundedPanel(rt, RIGHT_COL_X, SCORE_PANEL_Y, RIGHT_COL_W, SCORE_PANEL_H, 10.0f, BG_PANEL, BORDER_NEON, 1.5f);

    const float padX = RIGHT_COL_X + 20.0f;
    const float rightEdge = RIGHT_COL_X + RIGHT_COL_W - 16.0f;

    // SCORE
    drawText(rt, fmtPanelLabel_, L"SCORE",
             D2D1::RectF(padX, SCORE_PANEL_Y + 18.0f, rightEdge, SCORE_PANEL_Y + 38.0f), LABEL_ORANGE);
    drawText(rt, fmtStatValue_, formatScoreSixDigits(scoreMgr.getScore()),
             D2D1::RectF(padX, SCORE_PANEL_Y + 38.0f, rightEdge, SCORE_PANEL_Y + 74.0f), TEXT_PRIMARY);

    // LEVEL
    drawText(rt, fmtPanelLabel_, L"LEVEL",
             D2D1::RectF(padX, SCORE_PANEL_Y + 92.0f, rightEdge, SCORE_PANEL_Y + 112.0f), LABEL_CYAN);
    drawText(rt, fmtStatValue_, formatTwoDigits(scoreMgr.getCurrentLevel()),
             D2D1::RectF(padX, SCORE_PANEL_Y + 112.0f, rightEdge, SCORE_PANEL_Y + 148.0f), TEXT_PRIMARY);

    // LINES
    drawText(rt, fmtPanelLabel_, L"LINES",
             D2D1::RectF(padX, SCORE_PANEL_Y + 166.0f, rightEdge, SCORE_PANEL_Y + 186.0f), LABEL_GREEN);
    drawText(rt, fmtStatValue_, std::to_wstring(scoreMgr.getLinesCleared()),
             D2D1::RectF(padX, SCORE_PANEL_Y + 186.0f, rightEdge, SCORE_PANEL_Y + 222.0f), TEXT_PRIMARY);

    // TOP SCORE
    drawText(rt, fmtPanelLabel_, L"TOP SCORE",
             D2D1::RectF(padX, SCORE_PANEL_Y + 242.0f, rightEdge, SCORE_PANEL_Y + 262.0f), LABEL_GOLD);
    drawText(rt, fmtStatSub_, formatScoreSixDigits(scoreMgr.getHighScore()),
             D2D1::RectF(padX, SCORE_PANEL_Y + 264.0f, rightEdge, SCORE_PANEL_Y + 300.0f), TEXT_PRIMARY);

    if (scoreMgr.getCombo() > 0) {
        std::wstring comboStr = L"COMBO ×" + std::to_wstring(scoreMgr.getCombo());
        drawText(rt, fmtPanelLabel_, comboStr,
                 D2D1::RectF(padX, SCORE_PANEL_Y + 300.0f, rightEdge, SCORE_PANEL_Y + 322.0f), LABEL_RED);
    }

    // ==================== BOTTOM CONTROL BAR ====================
    drawText(rt, fmtFooter_,
             L"Phím: ←→ Di chuyển  |  ↑/X Xoay CW  |  Z Xoay CCW  |  ↓ Rơi mềm  |  Space Thả rơi cứng  |  C Hold  |  P Tạm dừng",
             D2D1::RectF(24.0f, 722.0f, VIRTUAL_WIDTH - 24.0f, 754.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

void D2DRenderer::drawMenuOverlay(ID2D1RenderTarget* rt, GameEngine& engine, int selectedIndex) {
    using namespace theme;
    ID2D1SolidColorBrush* dimBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(0.03f, 0.05f, 0.10f, 0.82f), &dimBrush))) {
        rt->FillRectangle(D2D1::RectF(14.0f, 12.0f, VIRTUAL_WIDTH - 14.0f, VIRTUAL_HEIGHT - 12.0f), dimBrush);
        SafeRelease(dimBrush);
    }

    const float cardW = 460.0f;
    const float cardH = 440.0f;
    const float cardX = (VIRTUAL_WIDTH - cardW) * 0.5f;
    const float cardY = (VIRTUAL_HEIGHT - cardH) * 0.5f;
    drawRoundedPanel(rt, cardX, cardY, cardW, cardH, 16.0f, BG_PANEL, BORDER_NEON, 2.2f);

    drawText(rt, fmtBanner_, L"GAME TETRIS OOP",
             D2D1::RectF(cardX, cardY + 24.0f, cardX + cardW, cardY + 66.0f),
             LABEL_CYAN, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtFooter_, L"Chuẩn Tetris Guideline • 7-Bag • SRS Wall Kick • Nhóm 81",
             D2D1::RectF(cardX, cardY + 68.0f, cardX + cardW, cardY + 94.0f),
             LABEL_ORANGE, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    const bool soundOn = engine.getSoundManager().isSFXEnabled() || engine.getSoundManager().isBGMEnabled();
    const std::wstring items[4] = {
        L"▶  BẮT ĐẦU CHƠI (PLAY)",
        L"★  BẢNG XẾP HẠNG HIGH SCORE",
        soundOn ? L"♪  ÂM THANH: ĐANG BẬT" : L"♪  ÂM THANH: ĐANG TẮT",
        L"✕  THOÁT TRÒ CHƠI"
    };

    for (int i = 0; i < 4; ++i) {
        const bool active = (i == selectedIndex);
        const float btnY = cardY + 122.0f + i * 62.0f;
        drawRoundedPanel(rt, cardX + 46.0f, btnY, cardW - 92.0f, 48.0f, 9.0f,
                         active ? Color{0x1E, 0x3A, 0x5F, 255} : Color{0x0D, 0x15, 0x26, 255},
                         active ? LABEL_CYAN : GRID_LINE, active ? 2.2f : 1.2f);
        drawText(rt, fmtMenuBtn_, items[i],
                 D2D1::RectF(cardX + 46.0f, btnY, cardX + cardW - 46.0f, btnY + 48.0f),
                 active ? TEXT_PRIMARY : TEXT_SECONDARY,
                 DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    drawText(rt, fmtFooter_, L"Dùng phím ↑/↓ để chọn  •  Nhấn Enter hoặc Space để xác nhận",
             D2D1::RectF(cardX, cardY + cardH - 46.0f, cardX + cardW, cardY + cardH - 14.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

void D2DRenderer::drawPauseOverlay(ID2D1RenderTarget* rt, GameEngine& /*engine*/, int selectedIndex) {
    using namespace theme;
    ID2D1SolidColorBrush* dimBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(0.03f, 0.05f, 0.10f, 0.78f), &dimBrush))) {
        rt->FillRectangle(D2D1::RectF(14.0f, 12.0f, VIRTUAL_WIDTH - 14.0f, VIRTUAL_HEIGHT - 12.0f), dimBrush);
        SafeRelease(dimBrush);
    }

    const float cardW = 400.0f;
    const float cardH = 330.0f;
    const float cardX = (VIRTUAL_WIDTH - cardW) * 0.5f;
    const float cardY = (VIRTUAL_HEIGHT - cardH) * 0.5f;
    drawRoundedPanel(rt, cardX, cardY, cardW, cardH, 14.0f, BG_PANEL, LABEL_GOLD, 2.2f);

    drawText(rt, fmtBanner_, L"TẠM DỪNG (PAUSED)",
             D2D1::RectF(cardX, cardY + 24.0f, cardX + cardW, cardY + 68.0f),
             LABEL_GOLD, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    const std::wstring items[3] = {
        L"TIẾP TỤC CHƠI (P)",
        L"CHƠI LẠI TỪ ĐẦU",
        L"VỀ MENU CHÍNH"
    };

    for (int i = 0; i < 3; ++i) {
        const bool active = (i == selectedIndex);
        const float btnY = cardY + 94.0f + i * 62.0f;
        drawRoundedPanel(rt, cardX + 44.0f, btnY, cardW - 88.0f, 46.0f, 8.0f,
                         active ? Color{0x1E, 0x3A, 0x5F, 255} : Color{0x0D, 0x15, 0x26, 255},
                         active ? LABEL_GOLD : GRID_LINE, active ? 2.0f : 1.2f);
        drawText(rt, fmtMenuBtn_, items[i],
                 D2D1::RectF(cardX + 44.0f, btnY, cardX + cardW - 44.0f, btnY + 46.0f),
                 active ? TEXT_PRIMARY : TEXT_SECONDARY,
                 DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }
}

void D2DRenderer::drawHighScoresOverlay(ID2D1RenderTarget* rt, GameEngine& engine) {
    using namespace theme;
    ID2D1SolidColorBrush* dimBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(0.03f, 0.05f, 0.10f, 0.88f), &dimBrush))) {
        rt->FillRectangle(D2D1::RectF(14.0f, 12.0f, VIRTUAL_WIDTH - 14.0f, VIRTUAL_HEIGHT - 12.0f), dimBrush);
        SafeRelease(dimBrush);
    }

    const float cardW = 600.0f;
    const float cardH = 520.0f;
    const float cardX = (VIRTUAL_WIDTH - cardW) * 0.5f;
    const float cardY = (VIRTUAL_HEIGHT - cardH) * 0.5f;
    drawRoundedPanel(rt, cardX, cardY, cardW, cardH, 16.0f, BG_PANEL, LABEL_GOLD, 2.2f);

    drawText(rt, fmtBanner_, L"BẢNG XẾP HẠNG HIGH SCORE",
             D2D1::RectF(cardX, cardY + 20.0f, cardX + cardW, cardY + 62.0f),
             LABEL_GOLD, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtFooter_, L"Dữ liệu lưu cục bộ tại: data/highscores.json",
             D2D1::RectF(cardX, cardY + 62.0f, cardX + cardW, cardY + 88.0f),
             LABEL_CYAN, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    const auto& list = engine.getScoreManager().getLeaderboard();
    const float colRankX = cardX + 28.0f;
    const float colNameX = cardX + 86.0f;
    const float colScoreX = cardX + 278.0f;
    const float colLvX = cardX + 388.0f;
    const float colLinesX = cardX + 432.0f;
    const float colDateX = cardX + 486.0f;
    const float hdrY = cardY + 102.0f;

    drawText(rt, fmtPanelLabel_, L"HẠNG", D2D1::RectF(colRankX, hdrY, colNameX, hdrY + 24.0f), LABEL_ORANGE);
    drawText(rt, fmtPanelLabel_, L"NGƯỜI CHƠI", D2D1::RectF(colNameX, hdrY, colScoreX, hdrY + 24.0f), LABEL_ORANGE);
    drawText(rt, fmtPanelLabel_, L"ĐIỂM SỐ", D2D1::RectF(colScoreX, hdrY, colLvX - 8.0f, hdrY + 24.0f), LABEL_ORANGE);
    drawText(rt, fmtPanelLabel_, L"LV", D2D1::RectF(colLvX, hdrY, colLinesX, hdrY + 24.0f), LABEL_ORANGE);
    drawText(rt, fmtPanelLabel_, L"LINES", D2D1::RectF(colLinesX, hdrY, colDateX, hdrY + 24.0f), LABEL_ORANGE);
    drawText(rt, fmtPanelLabel_, L"THỜI GIAN", D2D1::RectF(colDateX, hdrY, cardX + cardW - 20.0f, hdrY + 24.0f), LABEL_ORANGE);

    if (list.empty()) {
        drawText(rt, fmtMenuBtn_, L"Chưa có kỷ lục nào — Hãy bắt đầu ván chơi đầu tiên!",
                 D2D1::RectF(cardX + 36.0f, cardY + 210.0f, cardX + cardW - 36.0f, cardY + 260.0f),
                 TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    } else {
        const size_t maxRows = std::min<size_t>(8, list.size());
        for (size_t i = 0; i < maxRows; ++i) {
            const auto& e = list[i];
            const float ry = cardY + 138.0f + static_cast<float>(i) * 38.0f;
            const Color rowCol = (i == 0) ? LABEL_GOLD : TEXT_PRIMARY;

            drawText(rt, fmtFooter_, L"#" + formatTwoDigits(static_cast<int>(i + 1)),
                     D2D1::RectF(colRankX, ry, colNameX, ry + 30.0f), rowCol);
            drawText(rt, fmtFooter_, utf8ToWide(e.playerName.substr(0, 20)),
                     D2D1::RectF(colNameX, ry, colScoreX - 6.0f, ry + 30.0f), rowCol);
            drawText(rt, fmtFooter_, formatScoreSixDigits(e.score),
                     D2D1::RectF(colScoreX, ry, colLvX - 8.0f, ry + 30.0f), rowCol);
            drawText(rt, fmtFooter_, formatTwoDigits(e.level),
                     D2D1::RectF(colLvX, ry, colLinesX, ry + 30.0f), rowCol);
            drawText(rt, fmtFooter_, std::to_wstring(e.lines),
                     D2D1::RectF(colLinesX, ry, colDateX, ry + 30.0f), rowCol);
            drawText(rt, fmtFooter_, utf8ToWide(e.timestamp),
                     D2D1::RectF(colDateX, ry, cardX + cardW - 18.0f, ry + 30.0f), rowCol);
        }
    }

    drawText(rt, fmtFooter_, L"Nhấn Enter / Esc để quay lại Menu  •  Nhấn Space để chơi ngay",
             D2D1::RectF(cardX, cardY + cardH - 46.0f, cardX + cardW, cardY + cardH - 16.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

void D2DRenderer::drawGameOverOverlay(ID2D1RenderTarget* rt, GameEngine& engine, int selectedIndex) {
    using namespace theme;
    ID2D1SolidColorBrush* dimBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(0.05f, 0.02f, 0.06f, 0.84f), &dimBrush))) {
        rt->FillRectangle(D2D1::RectF(14.0f, 12.0f, VIRTUAL_WIDTH - 14.0f, VIRTUAL_HEIGHT - 12.0f), dimBrush);
        SafeRelease(dimBrush);
    }

    const float cardW = 430.0f;
    const float cardH = 390.0f;
    const float cardX = (VIRTUAL_WIDTH - cardW) * 0.5f;
    const float cardY = (VIRTUAL_HEIGHT - cardH) * 0.5f;
    drawRoundedPanel(rt, cardX, cardY, cardW, cardH, 16.0f, BG_PANEL, LABEL_RED, 2.4f);

    drawText(rt, fmtBanner_, L"GAME OVER",
             D2D1::RectF(cardX, cardY + 22.0f, cardX + cardW, cardY + 64.0f),
             LABEL_RED, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    const auto& sm = engine.getScoreManager();
    std::wstring summary = L"Điểm đạt được: " + formatScoreSixDigits(sm.getScore()) +
                           L"   |   Level: " + formatTwoDigits(sm.getCurrentLevel()) +
                           L"   |   Lines: " + std::to_wstring(sm.getLinesCleared());
    drawText(rt, fmtFooter_, summary,
             D2D1::RectF(cardX + 16.0f, cardY + 72.0f, cardX + cardW - 16.0f, cardY + 104.0f),
             LABEL_GOLD, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    const std::wstring items[3] = {
        L"↻  CHƠI LẠI NGAY (R / Enter)",
        L"★  XEM BẢNG XẾP HẠNG",
        L"⌂  VỀ MENU CHÍNH"
    };

    for (int i = 0; i < 3; ++i) {
        const bool active = (i == selectedIndex);
        const float btnY = cardY + 132.0f + i * 62.0f;
        drawRoundedPanel(rt, cardX + 46.0f, btnY, cardW - 92.0f, 46.0f, 8.0f,
                         active ? Color{0x3B, 0x18, 0x2E, 255} : Color{0x0D, 0x15, 0x26, 255},
                         active ? LABEL_RED : GRID_LINE, active ? 2.0f : 1.2f);
        drawText(rt, fmtMenuBtn_, items[i],
                 D2D1::RectF(cardX + 46.0f, btnY, cardX + cardW - 46.0f, btnY + 46.0f),
                 active ? TEXT_PRIMARY : TEXT_SECONDARY,
                 DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    drawText(rt, fmtFooter_, L"Điểm cao đã được tự động lưu vào data/highscores.json",
             D2D1::RectF(cardX, cardY + cardH - 42.0f, cardX + cardW, cardY + cardH - 14.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

void D2DRenderer::drawScene(ID2D1RenderTarget* rt, GameEngine& engine, float width, float height) {
    using namespace theme;
    rt->Clear(toD2DColor(Color{0x06, 0x0A, 0x13, 255}));

    // Uniform letterboxed scaling from virtual 920x768 canvas to target dimensions
    const float scaleX = width / static_cast<float>(VIRTUAL_WIDTH);
    const float scaleY = height / static_cast<float>(VIRTUAL_HEIGHT);
    const float scale = std::min(scaleX, scaleY);
    const float offsetX = (width - static_cast<float>(VIRTUAL_WIDTH) * scale) * 0.5f;
    const float offsetY = (height - static_cast<float>(VIRTUAL_HEIGHT) * scale) * 0.5f;

    rt->SetTransform(
        D2D1::Matrix3x2F::Scale(scale, scale) *
        D2D1::Matrix3x2F::Translation(offsetX, offsetY)
    );

    drawGameplayLayout(rt, engine);

    const StateId sid = engine.getCurrentStateId();
    if (sid == StateId::Menu) {
        const auto* ms = dynamic_cast<const MenuState*>(engine.getCurrentState());
        drawMenuOverlay(rt, engine, ms ? ms->getSelectedIndex() : 0);
    } else if (sid == StateId::Paused) {
        const auto* ps = dynamic_cast<const PauseState*>(engine.getCurrentState());
        drawPauseOverlay(rt, engine, ps ? ps->getSelectedIndex() : 0);
    } else if (sid == StateId::HighScores) {
        drawHighScoresOverlay(rt, engine);
    } else if (sid == StateId::GameOver) {
        const auto* gs = dynamic_cast<const GameOverState*>(engine.getCurrentState());
        drawGameOverOverlay(rt, engine, gs ? gs->getSelectedIndex() : 0);
    }

    rt->SetTransform(D2D1::Matrix3x2F::Identity());
}

void D2DRenderer::renderWindow(GameEngine& engine) {
    if (!hwnd_ || !ensureHwndTarget()) return;

    D2D1_SIZE_F sz = hwndRT_->GetSize();
    hwndRT_->BeginDraw();
    drawScene(hwndRT_, engine, sz.width, sz.height);
    HRESULT hr = hwndRT_->EndDraw();
    if (hr == D2DERR_RECREATE_TARGET) {
        discardHwndTarget();
    }
}

bool D2DRenderer::renderToPNG(GameEngine& engine, const std::filesystem::path& outputPath,
                              unsigned int width, unsigned int height) {
    if (!initialized_ && !initialize(nullptr)) {
        return false;
    }
    if (!wicFactory_ || !d2dFactory_) return false;

    std::error_code ec;
    if (outputPath.has_parent_path()) {
        std::filesystem::create_directories(outputPath.parent_path(), ec);
    }

    IWICBitmap* wicBitmap = nullptr;
    HRESULT hr = wicFactory_->CreateBitmap(
        width, height,
        GUID_WICPixelFormat32bppPBGRA,
        WICBitmapCacheOnLoad,
        &wicBitmap
    );
    if (FAILED(hr) || !wicBitmap) return false;

    D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_SOFTWARE,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
        96.0f, 96.0f
    );

    ID2D1RenderTarget* bitmapRT = nullptr;
    hr = d2dFactory_->CreateWicBitmapRenderTarget(wicBitmap, props, &bitmapRT);
    if (FAILED(hr) || !bitmapRT) {
        SafeRelease(wicBitmap);
        return false;
    }

    bitmapRT->BeginDraw();
    drawScene(bitmapRT, engine, static_cast<float>(width), static_cast<float>(height));
    hr = bitmapRT->EndDraw();
    SafeRelease(bitmapRT);
    if (FAILED(hr)) {
        SafeRelease(wicBitmap);
        return false;
    }

    IWICStream* stream = nullptr;
    IWICBitmapEncoder* encoder = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;
    IPropertyBag2* bag = nullptr;

    bool ok = false;
    if (SUCCEEDED(wicFactory_->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromFilename(outputPath.wstring().c_str(), GENERIC_WRITE)) &&
        SUCCEEDED(wicFactory_->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) &&
        SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) &&
        SUCCEEDED(encoder->CreateNewFrame(&frame, &bag)) &&
        SUCCEEDED(frame->Initialize(bag)) &&
        SUCCEEDED(frame->SetSize(width, height))) {
        WICPixelFormatGUID pf = GUID_WICPixelFormat32bppBGRA;
        if (SUCCEEDED(frame->SetPixelFormat(&pf)) &&
            SUCCEEDED(frame->WriteSource(wicBitmap, nullptr)) &&
            SUCCEEDED(frame->Commit()) &&
            SUCCEEDED(encoder->Commit())) {
            ok = true;
        }
    }

    SafeRelease(bag);
    SafeRelease(frame);
    SafeRelease(encoder);
    SafeRelease(stream);
    SafeRelease(wicBitmap);
    return ok;
}

} // namespace tetris
