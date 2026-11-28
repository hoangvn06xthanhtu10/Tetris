#pragma once

#include <filesystem>
#include <string>
#include "core/Types.h"

struct ID2D1Factory;
struct ID2D1HwndRenderTarget;
struct ID2D1RenderTarget;
struct ID2D1SolidColorBrush;
struct IDWriteFactory;
struct IDWriteTextFormat;
struct IWICImagingFactory;

namespace tetris {

class GameEngine;

class D2DRenderer {
private:
    void* hwnd_ = nullptr; // HWND
    ID2D1Factory* d2dFactory_ = nullptr;
    ID2D1HwndRenderTarget* hwndRT_ = nullptr;
    IDWriteFactory* dwriteFactory_ = nullptr;
    IWICImagingFactory* wicFactory_ = nullptr;

    IDWriteTextFormat* fmtTitle_ = nullptr;
    IDWriteTextFormat* fmtHeader_ = nullptr;
    IDWriteTextFormat* fmtPanelLabel_ = nullptr;
    IDWriteTextFormat* fmtStatValue_ = nullptr;
    IDWriteTextFormat* fmtStatSub_ = nullptr;
    IDWriteTextFormat* fmtMonoCount_ = nullptr;
    IDWriteTextFormat* fmtFooter_ = nullptr;
    IDWriteTextFormat* fmtMenuBtn_ = nullptr;
    IDWriteTextFormat* fmtBanner_ = nullptr;

    bool comInitialized_ = false;
    bool initialized_ = false;

    bool createTextFormats();
    bool ensureHwndTarget();
    void discardHwndTarget();

    // Shared scene drawing onto any ID2D1RenderTarget (Window GPU or WIC PNG Bitmap)
    void drawScene(ID2D1RenderTarget* rt, GameEngine& engine, float width, float height);
    void drawGameplayLayout(ID2D1RenderTarget* rt, GameEngine& engine);
    void drawMenuOverlay(ID2D1RenderTarget* rt, GameEngine& engine, int selectedIndex);
    void drawPauseOverlay(ID2D1RenderTarget* rt, GameEngine& engine, int selectedIndex);
    void drawHighScoresOverlay(ID2D1RenderTarget* rt, GameEngine& engine);
    void drawGameOverOverlay(ID2D1RenderTarget* rt, GameEngine& engine, int selectedIndex);

    void drawNeonBlock(ID2D1RenderTarget* rt, float x, float y, float size, Color color, bool isGhost = false);
    void drawMiniPieceCentered(ID2D1RenderTarget* rt, PieceType type, float boxX, float boxY, float boxW, float boxH, float cellPx, bool dimmed = false);

public:
    D2DRenderer();
    ~D2DRenderer();

    bool initialize(void* hwnd = nullptr);
    void shutdown();
    void onResize(unsigned int width, unsigned int height);

    void renderWindow(GameEngine& engine);
    bool renderToPNG(GameEngine& engine, const std::filesystem::path& outputPath,
                     unsigned int width = 920, unsigned int height = 768);
};

} // namespace tetris
