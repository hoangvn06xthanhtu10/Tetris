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
#include "managers/DataPaths.h"
#include "states/GameOverState.h"
#include "states/HighScoreState.h"
#include "states/MenuState.h"
#include "states/ModeSelectState.h"
#include "states/PauseState.h"
#include "ui/HustLogoData.h"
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

std::wstring formatCountdownMMSS(float remainingSeconds) {
    const int totalSec = std::max(0, static_cast<int>(std::ceil(remainingSeconds)));
    const int mins = totalSec / 60;
    const int secs = totalSec % 60;
    return formatTwoDigits(mins) + L":" + formatTwoDigits(secs);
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
        rt->DrawText(text.c_str(), static_cast<UINT32>(text.size()), fmt, rect, brush);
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
    if (strokeWidth > 0.0f && SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(borderCol), &borderBrush))) {
        rt->DrawRoundedRectangle(rr, borderBrush, strokeWidth);
        SafeRelease(borderBrush);
    }
}

void drawGradientRoundedPanel(ID2D1RenderTarget* rt, float x, float y, float w, float h,
                              float radius, Color topCol, Color botCol,
                              Color borderCol, float strokeWidth = 1.6f) {
    D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), radius, radius);

    D2D1_GRADIENT_STOP stops[2]{};
    stops[0].position = 0.0f;
    stops[0].color = toD2DColor(topCol);
    stops[1].position = 1.0f;
    stops[1].color = toD2DColor(botCol);

    ID2D1GradientStopCollection* stopCollection = nullptr;
    if (SUCCEEDED(rt->CreateGradientStopCollection(stops, 2, D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, &stopCollection))) {
        ID2D1LinearGradientBrush* gradBrush = nullptr;
        D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES props = D2D1::LinearGradientBrushProperties(
            D2D1::Point2F(x, y), D2D1::Point2F(x, y + h)
        );
        if (SUCCEEDED(rt->CreateLinearGradientBrush(props, stopCollection, &gradBrush))) {
            rt->FillRoundedRectangle(rr, gradBrush);
            SafeRelease(gradBrush);
        }
        SafeRelease(stopCollection);
    }

    if (strokeWidth > 0.0f) {
        ID2D1SolidColorBrush* borderBrush = nullptr;
        if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(borderCol), &borderBrush))) {
            rt->DrawRoundedRectangle(rr, borderBrush, strokeWidth);
            SafeRelease(borderBrush);
        }
    }
}

void drawHustSidePanel(ID2D1RenderTarget* rt, float x, float y, float w, float h,
                       IDWriteTextFormat* hdrFmt, const std::wstring& title) {
    using namespace theme;
    // Main panel body
    drawRoundedPanel(rt, x, y, w, h, 10.0f, BG_PANEL, BORDER_NEON, 1.6f);

    // Top HUST Crimson header ribbon inside panel
    constexpr float hdrH = 34.0f;
    drawGradientRoundedPanel(rt, x + 2.0f, y + 2.0f, w - 4.0f, hdrH, 8.0f,
                             BG_PANEL_HDR_TOP, BG_PANEL_HDR_BOT, Color{0, 0, 0, 0}, 0.0f);

    // Gold divider line below panel header
    ID2D1SolidColorBrush* goldBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(HUST_GOLD, 0.72f), &goldBrush))) {
        rt->DrawLine(D2D1::Point2F(x + 10.0f, y + hdrH + 2.0f),
                     D2D1::Point2F(x + w - 10.0f, y + hdrH + 2.0f), goldBrush, 1.3f);
        SafeRelease(goldBrush);
    }

    // Header title with subtle gold star accents
    drawText(rt, hdrFmt, title,
             D2D1::RectF(x + 8.0f, y + 2.0f, x + w - 8.0f, y + hdrH + 2.0f),
             HUST_GOLD, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

void drawDecorativeEngineeringGrid(ID2D1RenderTarget* rt, float x, float y, float w, float h) {
    using namespace theme;
    ID2D1SolidColorBrush* lineBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(HUST_GOLD, 0.045f), &lineBrush))) {
        const float step = 44.0f;
        for (float gx = x + step; gx < x + w; gx += step) {
            rt->DrawLine(D2D1::Point2F(gx, y + 4.0f), D2D1::Point2F(gx, y + h - 4.0f), lineBrush, 0.8f);
        }
        for (float gy = y + step; gy < y + h; gy += step) {
            rt->DrawLine(D2D1::Point2F(x + 4.0f, gy), D2D1::Point2F(x + w - 4.0f, gy), lineBrush, 0.8f);
        }
        SafeRelease(lineBrush);
    }

    // Golden architectural corner brackets inside the outer frame
    ID2D1SolidColorBrush* cornerBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(HUST_GOLD, 0.65f), &cornerBrush))) {
        const float m = 6.0f;
        const float len = 22.0f;
        // Top-left
        rt->DrawLine(D2D1::Point2F(x + m, y + m), D2D1::Point2F(x + m + len, y + m), cornerBrush, 2.0f);
        rt->DrawLine(D2D1::Point2F(x + m, y + m), D2D1::Point2F(x + m, y + m + len), cornerBrush, 2.0f);
        // Top-right
        rt->DrawLine(D2D1::Point2F(x + w - m - len, y + m), D2D1::Point2F(x + w - m, y + m), cornerBrush, 2.0f);
        rt->DrawLine(D2D1::Point2F(x + w - m, y + m), D2D1::Point2F(x + w - m, y + m + len), cornerBrush, 2.0f);
        // Bottom-left
        rt->DrawLine(D2D1::Point2F(x + m, y + h - m), D2D1::Point2F(x + m + len, y + h - m), cornerBrush, 2.0f);
        rt->DrawLine(D2D1::Point2F(x + m, y + h - m - len), D2D1::Point2F(x + m, y + h - m), cornerBrush, 2.0f);
        // Bottom-right
        rt->DrawLine(D2D1::Point2F(x + w - m - len, y + h - m), D2D1::Point2F(x + w - m, y + h - m), cornerBrush, 2.0f);
        rt->DrawLine(D2D1::Point2F(x + w - m, y + h - m - len), D2D1::Point2F(x + w - m, y + h - m), cornerBrush, 2.0f);
        SafeRelease(cornerBrush);
    }
}

void drawHustButton(ID2D1RenderTarget* rt, IDWriteTextFormat* fmt,
                    float x, float y, float w, float h,
                    const std::wstring& label, bool active) {
    using namespace theme;
    if (active) {
        // Outer golden glow
        drawRoundedPanel(rt, x - 2.0f, y - 2.0f, w + 4.0f, h + 4.0f, 10.0f,
                         Color{0xF3, 0xC1, 0x08, 36}, Color{0xF3, 0xC1, 0x08, 95}, 1.2f);
        drawGradientRoundedPanel(rt, x, y, w, h, 9.0f,
                                 BTN_ACTIVE_TOP, BTN_ACTIVE_BOT, HUST_GOLD, 2.2f);
    } else {
        drawGradientRoundedPanel(rt, x, y, w, h, 9.0f,
                                 BTN_IDLE_TOP, BTN_IDLE_BOT, BTN_IDLE_BORDER, 1.3f);
    }
    drawText(rt, fmt, label, D2D1::RectF(x + 8.0f, y, x + w - 8.0f, y + h),
             active ? TEXT_PRIMARY : TEXT_SECONDARY,
             DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

void drawPowerUpBadge(ID2D1RenderTarget* rt, IDWriteTextFormat* fmt,
                      float x, float y, float size, PowerUpType pu) {
    if (pu == PowerUpType::None) return;
    Color fillCol{0xCE, 0x16, 0x28, 255};
    Color ringCol{0xFF, 0xDF, 0x73, 255};
    std::wstring glyph = L"";
    if (pu == PowerUpType::Magnet) {
        fillCol = Color{0xD8, 0x1B, 0x60, 255}; // Hot crimson-magenta magnet
        ringCol = Color{0xFF, 0xD6, 0xE0, 255};
        glyph = L"M";
    } else if (pu == PowerUpType::TimeShift) {
        fillCol = Color{0x00, 0x89, 0x7B, 255}; // Deep cyan-teal hourglass
        ringCol = Color{0x64, 0xFF, 0xDA, 255};
        glyph = L"+5";
    } else if (pu == PowerUpType::Super7) {
        fillCol = Color{0x8E, 0x24, 0xAA, 255}; // Royal iridescent violet Super 7
        ringCol = Color{0xF3, 0xC1, 0x08, 255};
        glyph = L"7";
    }
    const float pad = 1.5f;
    D2D1_ROUNDED_RECT outer = D2D1::RoundedRect(
        D2D1::RectF(x + pad, y + pad, x + size - pad, y + size - pad), 4.0f, 4.0f
    );
    ID2D1SolidColorBrush* fb = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(fillCol, 0.96f), &fb))) {
        rt->FillRoundedRectangle(outer, fb);
        SafeRelease(fb);
    }
    ID2D1SolidColorBrush* rb = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(ringCol, 0.98f), &rb))) {
        rt->DrawRoundedRectangle(outer, rb, 2.0f);
        SafeRelease(rb);
    }
    drawText(rt, fmt, glyph, D2D1::RectF(x, y, x + size, y + size),
             Color{0xFF, 0xFF, 0xFF, 255},
             DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

} // namespace

D2DRenderer::D2DRenderer() = default;

D2DRenderer::~D2DRenderer() {
    shutdown();
}

bool D2DRenderer::initialize(void* hwnd) {
    hwnd_ = hwnd;
    if (initialized_) {
        if (hwnd_) {
            ensureHwndTarget();
        }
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

    loadBrandAssets();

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

    return makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_BLACK, 30.0f, &fmtTitle_) &&
           makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD, 15.0f, &fmtHeader_) &&
           makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD, 13.0f, &fmtPanelLabel_) &&
           makeFmt(L"Consolas", DWRITE_FONT_WEIGHT_BOLD, 26.0f, &fmtStatValue_) &&
           makeFmt(L"Consolas", DWRITE_FONT_WEIGHT_BOLD, 20.5f, &fmtStatSub_) &&
           makeFmt(L"Consolas", DWRITE_FONT_WEIGHT_SEMI_BOLD, 16.5f, &fmtMonoCount_) &&
           makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_MEDIUM, 12.5f, &fmtFooter_) &&
           makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD, 17.0f, &fmtMenuBtn_) &&
           makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_BLACK, 25.5f, &fmtBanner_) &&
           makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_EXTRA_BOLD, 13.5f, &fmtBrandTitle_) &&
           makeFmt(L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, 10.8f, &fmtBrandSub_);
}

bool D2DRenderer::loadScaledWicAsset(const std::filesystem::path& filePath,
                                     const unsigned char* fallbackBytes, size_t fallbackSize,
                                     unsigned int targetW, unsigned int targetH,
                                     IWICBitmap** outBitmap) {
    if (!wicFactory_ || !outBitmap) return false;
    SafeRelease(*outBitmap);

    IWICBitmapDecoder* decoder = nullptr;
    IWICStream* memStream = nullptr;

    HRESULT hr = E_FAIL;
    std::error_code ec;
    if (!filePath.empty() && std::filesystem::exists(filePath, ec)) {
        hr = wicFactory_->CreateDecoderFromFilename(
            filePath.wstring().c_str(),
            nullptr,
            GENERIC_READ,
            WICDecodeMetadataCacheOnLoad,
            &decoder
        );
    }
    if (FAILED(hr) && fallbackBytes && fallbackSize > 0) {
        if (SUCCEEDED(wicFactory_->CreateStream(&memStream)) &&
            SUCCEEDED(memStream->InitializeFromMemory(
                const_cast<BYTE*>(reinterpret_cast<const BYTE*>(fallbackBytes)),
                static_cast<DWORD>(fallbackSize)))) {
            hr = wicFactory_->CreateDecoderFromStream(
                memStream, nullptr, WICDecodeMetadataCacheOnLoad, &decoder
            );
        }
    }
    if (FAILED(hr) || !decoder) {
        SafeRelease(memStream);
        return false;
    }

    IWICBitmapFrameDecode* frame = nullptr;
    IWICBitmapScaler* scaler = nullptr;
    IWICFormatConverter* converter = nullptr;
    bool ok = false;

    if (SUCCEEDED(decoder->GetFrame(0, &frame)) &&
        SUCCEEDED(wicFactory_->CreateBitmapScaler(&scaler)) &&
        SUCCEEDED(scaler->Initialize(frame, targetW, targetH, WICBitmapInterpolationModeFant)) &&
        SUCCEEDED(wicFactory_->CreateFormatConverter(&converter)) &&
        SUCCEEDED(converter->Initialize(
            scaler,
            GUID_WICPixelFormat32bppPBGRA,
            WICBitmapDitherTypeNone,
            nullptr,
            0.0,
            WICBitmapPaletteTypeMedianCut))) {
        if (SUCCEEDED(wicFactory_->CreateBitmapFromSource(converter, WICBitmapCacheOnLoad, outBitmap))) {
            ok = (*outBitmap != nullptr);
        }
    }

    SafeRelease(converter);
    SafeRelease(scaler);
    SafeRelease(frame);
    SafeRelease(decoder);
    SafeRelease(memStream);
    return ok;
}

bool D2DRenderer::loadBrandAssets() {
    const auto logoPath = DataPaths::getHustLogoFile();
    const auto wordPath = DataPaths::getHustWordmarkFile();

    const bool okSmall = loadScaledWicAsset(
        logoPath, assets::HUST_LOGO_PNG, assets::HUST_LOGO_PNG_SIZE,
        96, 144, &wicLogoSmall_
    );
    const bool okLarge = loadScaledWicAsset(
        logoPath, assets::HUST_LOGO_PNG, assets::HUST_LOGO_PNG_SIZE,
        180, 270, &wicLogoLarge_
    );
    const bool okWord = loadScaledWicAsset(
        wordPath, assets::HUST_WORDMARK_PNG, assets::HUST_WORDMARK_PNG_SIZE,
        240, 48, &wicWordmark_
    );
    return okSmall && okLarge && okWord;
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
    SafeRelease(hwndLogoSmall_);
    SafeRelease(hwndLogoLarge_);
    SafeRelease(hwndWordmark_);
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
    SafeRelease(fmtBrandTitle_);
    SafeRelease(fmtBrandSub_);
    discardHwndTarget();
    SafeRelease(wicLogoSmall_);
    SafeRelease(wicLogoLarge_);
    SafeRelease(wicWordmark_);
    SafeRelease(wicFactory_);
    SafeRelease(dwriteFactory_);
    SafeRelease(d2dFactory_);
    if (comInitialized_) {
        CoUninitialize();
        comInitialized_ = false;
    }
    initialized_ = false;
}

void D2DRenderer::drawWicBitmap(ID2D1RenderTarget* rt, IWICBitmap* wicSrc, ID2D1Bitmap*& hwndCache,
                                float x, float y, float w, float h, float opacity) {
    if (!rt || !wicSrc) return;
    D2D1_RECT_F dest = D2D1::RectF(x, y, x + w, y + h);

    if (hwndRT_ && rt == static_cast<ID2D1RenderTarget*>(hwndRT_)) {
        if (!hwndCache) {
            rt->CreateBitmapFromWicBitmap(wicSrc, nullptr, &hwndCache);
        }
        if (hwndCache) {
            rt->DrawBitmap(hwndCache, dest, opacity, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        }
        return;
    }

    ID2D1Bitmap* tempBmp = nullptr;
    if (SUCCEEDED(rt->CreateBitmapFromWicBitmap(wicSrc, nullptr, &tempBmp)) && tempBmp) {
        rt->DrawBitmap(tempBmp, dest, opacity, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        SafeRelease(tempBmp);
    }
}

void D2DRenderer::drawHustEmblem(ID2D1RenderTarget* rt, float x, float y, float w, float h,
                                 bool withPlaque, float opacity) {
    using namespace theme;
    if (withPlaque) {
        // Subtle golden glow & ivory crest mounting frame so the 2:3 red-white emblem pops cleanly
        drawRoundedPanel(rt, x - 3.5f, y - 3.5f, w + 7.0f, h + 7.0f, 5.0f,
                         Color{0x1A, 0x04, 0x08, 180}, Color{0xF3, 0xC1, 0x08, 110}, 1.0f);
        drawRoundedPanel(rt, x - 2.0f, y - 2.0f, w + 4.0f, h + 4.0f, 3.8f,
                         HUST_IVORY, HUST_GOLD, 1.5f);
    }

    const bool useLarge = (w >= 90.0f || h >= 135.0f);
    if (useLarge && wicLogoLarge_) {
        drawWicBitmap(rt, wicLogoLarge_, hwndLogoLarge_, x, y, w, h, opacity);
    } else if (wicLogoSmall_) {
        drawWicBitmap(rt, wicLogoSmall_, hwndLogoSmall_, x, y, w, h, opacity);
    }
}

void D2DRenderer::drawHustWordmarkBadge(ID2D1RenderTarget* rt, float x, float y, float w, float h) {
    using namespace theme;
    drawRoundedPanel(rt, x, y, w, h, 5.5f, HUST_IVORY, HUST_GOLD, 1.4f);
    if (wicWordmark_) {
        const float padX = 5.5f;
        const float innerW = w - padX * 2.0f;
        const float innerH = innerW * (48.0f / 240.0f);
        const float iy = y + (h - innerH) * 0.5f;
        drawWicBitmap(rt, wicWordmark_, hwndWordmark_, x + padX, iy, innerW, innerH, 1.0f);
    } else {
        drawText(rt, fmtBrandTitle_, L"HUST", D2D1::RectF(x, y, x + w, y + h),
                 HUST_RED, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }
}

void D2DRenderer::drawNeonBlock(ID2D1RenderTarget* rt, float x, float y, float size, Color color, bool isGhost) {
    const float pad = 1.2f;
    D2D1_ROUNDED_RECT outerRect = D2D1::RoundedRect(
        D2D1::RectF(x + pad, y + pad, x + size - pad, y + size - pad), 3.5f, 3.5f
    );

    if (isGhost) {
        ID2D1SolidColorBrush* ghostFill = nullptr;
        ID2D1SolidColorBrush* ghostStroke = nullptr;
        if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(color, 0.18f), &ghostFill))) {
            rt->FillRoundedRectangle(outerRect, ghostFill);
            SafeRelease(ghostFill);
        }
        if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(color, 0.85f), &ghostStroke))) {
            rt->DrawRoundedRectangle(outerRect, ghostStroke, 1.8f);
            SafeRelease(ghostStroke);
        }
        return;
    }

    ID2D1SolidColorBrush* baseBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(color, 0.97f), &baseBrush))) {
        rt->FillRoundedRectangle(outerRect, baseBrush);
        SafeRelease(baseBrush);
    }

    // Glossy top-left bevel highlight
    ID2D1SolidColorBrush* hiBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.28f), &hiBrush))) {
        D2D1_ROUNDED_RECT innerHi = D2D1::RoundedRect(
            D2D1::RectF(x + 3.5f, y + 3.5f, x + size - 3.5f, y + size * 0.44f), 2.0f, 2.0f
        );
        rt->FillRoundedRectangle(innerHi, hiBrush);
        SafeRelease(hiBrush);
    }

    ID2D1SolidColorBrush* rimBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.38f), &rimBrush))) {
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

    // 1. Rich HUST Crimson-Burgundy Gradient Outer Frame + Golden Trim
    drawGradientRoundedPanel(rt, 10.0f, 8.0f, VIRTUAL_WIDTH - 20.0f, VIRTUAL_HEIGHT - 16.0f,
                             14.0f, BG_OUTER_TOP, BG_OUTER_BOT, HUST_RED, 2.8f);
    drawRoundedPanel(rt, 13.5f, 11.5f, VIRTUAL_WIDTH - 27.0f, VIRTUAL_HEIGHT - 23.0f,
                     12.0f, Color{0, 0, 0, 0}, Color{0xF3, 0xC1, 0x08, 120}, 1.2f);
    drawDecorativeEngineeringGrid(rt, 14.0f, 12.0f, VIRTUAL_WIDTH - 28.0f, VIRTUAL_HEIGHT - 24.0f);

    // 2. Top University Header Banner (ĐẠI HỌC BÁCH KHOA HÀ NỘI • HUST)
    drawGradientRoundedPanel(rt, 24.0f, 15.0f, VIRTUAL_WIDTH - 48.0f, 54.0f,
                             10.0f, BG_HEADER_TOP, BG_HEADER_BOT, HUST_GOLD, 1.6f);

    // Left Header: Official Bách Khoa Emblem + University Name & Motto
    drawHustEmblem(rt, 36.0f, 21.0f, 28.0f, 42.0f, true, 1.0f);
    drawText(rt, fmtBrandTitle_, L"ĐẠI HỌC BÁCH KHOA HÀ NỘI",
             D2D1::RectF(75.0f, 20.0f, 342.0f, 43.0f),
             HUST_GOLD, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtBrandSub_, L"HUST • ONE LOVE, ONE FUTURE",
             D2D1::RectF(75.0f, 42.0f, 342.0f, 63.0f),
             HUST_IVORY, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    // Center Header: Dark Garnet Nameplate Pill with Multi-Colored TETRIS Title
    drawRoundedPanel(rt, 346.0f, 21.0f, 228.0f, 42.0f, 9.0f, BG_BOARD, HUST_GOLD, 1.5f);
    struct TitleLetter { wchar_t ch; Color col; };
    const TitleLetter letters[6] = {
        {L'T', getGuidelineColor(PieceType::I)},
        {L'E', HUST_GOLD},
        {L'T', getGuidelineColor(PieceType::L)},
        {L'R', getGuidelineColor(PieceType::O)},
        {L'I', getGuidelineColor(PieceType::S)},
        {L'S', HUST_RED_BRIGHT}
    };
    const float letterSpacing = 27.0f;
    const float titleStartX = (VIRTUAL_WIDTH - 6.0f * letterSpacing) * 0.5f;
    for (int i = 0; i < 6; ++i) {
        std::wstring chStr(1, letters[i].ch);
        float lx = titleStartX + i * letterSpacing;
        drawText(rt, fmtTitle_, chStr, D2D1::RectF(lx, 20.0f, lx + letterSpacing, 63.0f),
                 letters[i].col, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    // Right Header: Group Info + Official HUST Wordmark Pill
    drawText(rt, fmtBrandTitle_, L"NHÓM 81",
             D2D1::RectF(582.0f, 20.0f, 816.0f, 43.0f),
             HUST_GOLD, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtBrandSub_, L"BÁCH KHOA EDITION • C++20",
             D2D1::RectF(582.0f, 42.0f, 816.0f, 62.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawHustWordmarkBadge(rt, 826.0f, 28.0f, 58.0f, 28.0f);

    // ==================== LEFT COLUMN ====================
    const bool isBlitz = (engine.getGameMode() == GameMode::Blitz);
    const bool isFrenzy = isBlitz && board.isFrenzyActive();

    // 1. HOLD Panel (Single slot in Classic; EA Tetris Blitz 2-Slot Hold & Cycle in Blitz)
    drawHustSidePanel(rt, LEFT_COL_X, HOLD_PANEL_Y, LEFT_COL_W, HOLD_PANEL_H, fmtHeader_,
                      isBlitz ? L"★  HOLD ×2 (C)" : L"★  HOLD (C)");

    if (isBlitz) {
        if (const Tetromino* held1 = board.getHoldPiece()) {
            drawMiniPieceCentered(rt, held1->getType(),
                                  LEFT_COL_X + 14.0f, HOLD_PANEL_Y + 42.0f,
                                  LEFT_COL_W * 0.5f - 18.0f, HOLD_PANEL_H - 64.0f,
                                  20.0f, !board.canHold());
            if (board.getHoldPowerUpType() != PowerUpType::None) {
                drawPowerUpBadge(rt, fmtBrandSub_, LEFT_COL_X + 16.0f, HOLD_PANEL_Y + 44.0f, 22.0f, board.getHoldPowerUpType());
            }
        } else {
            drawText(rt, fmtBrandSub_, L"Slot 1",
                     D2D1::RectF(LEFT_COL_X + 12.0f, HOLD_PANEL_Y + 52.0f, LEFT_COL_X + LEFT_COL_W * 0.5f - 4.0f, HOLD_PANEL_Y + HOLD_PANEL_H - 22.0f),
                     TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
        // Subtle divider between Slot 1 and Slot 2
        ID2D1SolidColorBrush* divBrush = nullptr;
        if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(HUST_GOLD, 0.35f), &divBrush))) {
            const float midX = LEFT_COL_X + LEFT_COL_W * 0.5f;
            rt->DrawLine(D2D1::Point2F(midX, HOLD_PANEL_Y + 48.0f),
                         D2D1::Point2F(midX, HOLD_PANEL_Y + HOLD_PANEL_H - 28.0f), divBrush, 1.0f);
            SafeRelease(divBrush);
        }
        if (const Tetromino* held2 = board.getHoldPiece2()) {
            drawMiniPieceCentered(rt, held2->getType(),
                                  LEFT_COL_X + LEFT_COL_W * 0.5f + 4.0f, HOLD_PANEL_Y + 42.0f,
                                  LEFT_COL_W * 0.5f - 18.0f, HOLD_PANEL_H - 64.0f,
                                  18.0f, !board.canHold());
            if (board.getHold2PowerUpType() != PowerUpType::None) {
                drawPowerUpBadge(rt, fmtBrandSub_, LEFT_COL_X + LEFT_COL_W * 0.5f + 6.0f, HOLD_PANEL_Y + 44.0f, 22.0f, board.getHold2PowerUpType());
            }
        } else {
            drawText(rt, fmtBrandSub_, L"Slot 2",
                     D2D1::RectF(LEFT_COL_X + LEFT_COL_W * 0.5f + 4.0f, HOLD_PANEL_Y + 52.0f, LEFT_COL_X + LEFT_COL_W - 12.0f, HOLD_PANEL_Y + HOLD_PANEL_H - 22.0f),
                     TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
        drawText(rt, fmtBrandSub_, L"↻ Nhấn C để luân chuyển 2 khối",
                 D2D1::RectF(LEFT_COL_X + 8.0f, HOLD_PANEL_Y + HOLD_PANEL_H - 26.0f, LEFT_COL_X + LEFT_COL_W - 8.0f, HOLD_PANEL_Y + HOLD_PANEL_H - 6.0f),
                 HUST_GOLD_LIGHT, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    } else {
        if (const Tetromino* held = board.getHoldPiece()) {
            drawMiniPieceCentered(rt, held->getType(),
                                  LEFT_COL_X + 16.0f, HOLD_PANEL_Y + 44.0f,
                                  LEFT_COL_W - 32.0f, HOLD_PANEL_H - 54.0f,
                                  28.0f, !board.canHold());
        } else {
            drawText(rt, fmtFooter_, L"Trống (Nhấn C để giữ khối)",
                     D2D1::RectF(LEFT_COL_X + 8.0f, HOLD_PANEL_Y + 48.0f, LEFT_COL_X + LEFT_COL_W - 8.0f, HOLD_PANEL_Y + HOLD_PANEL_H - 10.0f),
                     TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
    }

    // 2. THONG KE KHOI + HUST Campus Crest Panel
    drawHustSidePanel(rt, LEFT_COL_X, STATS_PANEL_Y, LEFT_COL_W, STATS_PANEL_H, fmtHeader_, L"★  THỐNG KÊ KHỐI");

    for (size_t i = 0; i < STATS_DISPLAY_ORDER.size(); ++i) {
        const PieceType pt = STATS_DISPLAY_ORDER[i];
        const float rowY = STATS_PANEL_Y + 50.0f + static_cast<float>(i) * 41.0f;
        drawNeonBlock(rt, LEFT_COL_X + 34.0f, rowY, 21.0f, getGuidelineColor(pt), false);

        std::wostringstream statLine;
        statLine << L"Khối " << utf8ToWide(getPieceName(pt)) << L" : " << board.getPieceStat(pt);
        drawText(rt, fmtMonoCount_, statLine.str(),
                 D2D1::RectF(LEFT_COL_X + 68.0f, rowY - 2.0f, LEFT_COL_X + LEFT_COL_W - 14.0f, rowY + 23.0f),
                 TEXT_PRIMARY, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    // Mini HUST Identity Plaque inside Statistics Panel
    const float crestY = STATS_PANEL_Y + 344.0f;
    drawGradientRoundedPanel(rt, LEFT_COL_X + 14.0f, crestY, LEFT_COL_W - 28.0f, 56.0f, 8.0f,
                             Color{0x4A, 0x09, 0x15, 255}, Color{0x26, 0x05, 0x0B, 255},
                             Color{0xF3, 0xC1, 0x08, 130}, 1.1f);
    drawHustEmblem(rt, LEFT_COL_X + 24.0f, crestY + 8.0f, 26.0f, 39.0f, true, 1.0f);
    drawText(rt, fmtBrandSub_, L"ĐẠI HỌC BÁCH KHOA HÀ NỘI",
             D2D1::RectF(LEFT_COL_X + 60.0f, crestY + 8.0f, LEFT_COL_X + LEFT_COL_W - 18.0f, crestY + 30.0f),
             HUST_GOLD, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtBrandSub_, L"EST. 1956  •  BÁCH KHOA",
             D2D1::RectF(LEFT_COL_X + 60.0f, crestY + 29.0f, LEFT_COL_X + LEFT_COL_W - 18.0f, crestY + 49.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    // Audio & FPS Badge at bottom of Statistics Panel
    std::wostringstream sysLine;
    sysLine << L"Âm thanh: " << ((engine.getSoundManager().isSFXEnabled() || engine.getSoundManager().isBGMEnabled()) ? L"BẬT (M)" : L"TẮT (M)")
            << L"  |  " << static_cast<int>(std::round(engine.getCurrentFps())) << L" FPS";
    drawText(rt, fmtFooter_, sysLine.str(),
             D2D1::RectF(LEFT_COL_X + 8.0f, STATS_PANEL_Y + STATS_PANEL_H - 36.0f, LEFT_COL_X + LEFT_COL_W - 8.0f, STATS_PANEL_Y + STATS_PANEL_H - 8.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    // ==================== CENTER COLUMN (10x20 MATRIX) ====================
    float shakeX = 0.0f;
    float shakeY = 0.0f;
    if (board.getBoardShakeTimer() > 0.0f && board.getBoardShakeDuration() > 0.0f) {
        const float shakeNorm = board.getBoardShakeTimer() / board.getBoardShakeDuration();
        const float mag = board.getBoardShakeIntensity() * shakeNorm * shakeNorm;
        const float phase = (1.0f - shakeNorm) * 42.0f;
        shakeX = std::sin(phase) * mag;
        shakeY = std::cos(phase * 1.37f) * mag * 0.65f;
    }

    const float bx = static_cast<float>(BOARD_ORIGIN_X) + shakeX;
    const float by = static_cast<float>(BOARD_ORIGIN_Y) + shakeY;
    const float bw = static_cast<float>(BOARD_PIXEL_W);
    const float bh = static_cast<float>(BOARD_PIXEL_H);

    // Line-clear flash intensity (0..1)
    float flashStrength = 0.0f;
    float clearProgress = 1.0f;
    if (board.getLineClearFlashTimer() > 0.0f && board.getLineClearFlashDuration() > 0.0f) {
        const float rem = board.getLineClearFlashTimer() / board.getLineClearFlashDuration();
        flashStrength = std::clamp(rem, 0.0f, 1.0f);
        clearProgress = 1.0f - flashStrength;
    }

    // Outer crimson/gold/frenzy glow behind playfield
    const Color glowCol = isFrenzy
        ? Color{0xFF, 0x3D, 0xA8, 225}
        : ((flashStrength > 0.01f)
            ? Color{0xF3, 0xC1, 0x08, static_cast<uint8_t>(std::min(255.0f, 140.0f + 115.0f * flashStrength))}
            : Color{0xCE, 0x16, 0x28, 175});
    drawRoundedPanel(rt, bx - 3.0f, by - 3.0f, bw + 6.0f, bh + 6.0f, 3.0f,
                     Color{0, 0, 0, 0}, glowCol, isFrenzy ? 5.2f : ((flashStrength > 0.01f) ? (3.5f + 4.0f * flashStrength) : 3.5f));

    // Twin Glowing EA Tetris Blitz Frenzy Charge Meters flanking the left & right edges
    if (isBlitz) {
        const float charge = std::clamp(board.getFrenzyCharge(), 0.0f, 1.0f);
        const float meterW = 8.0f;
        const float leftMeterX = bx - meterW - 6.0f;
        const float rightMeterX = bx + bw + 6.0f;
        const float fillH = bh * charge;
        const float fillY = by + bh - fillH;
        const Color trackBg{0x22, 0x05, 0x0D, 230};
        const Color trackBrd = isFrenzy ? HUST_GOLD : Color{0x8A, 0x1A, 0x35, 190};
        const Color barTop = isFrenzy ? Color{0xFF, 0xDF, 0x5A, 255} : Color{0xFF, 0x3D, 0xA8, 255};
        const Color barBot = isFrenzy ? Color{0xFF, 0x17, 0x8A, 255} : Color{0x9C, 0x14, 0x7A, 255};

        for (float mx : {leftMeterX, rightMeterX}) {
            drawRoundedPanel(rt, mx, by, meterW, bh, 3.0f, trackBg, trackBrd, 1.0f);
            if (fillH > 2.0f) {
                drawGradientRoundedPanel(rt, mx + 1.0f, fillY, meterW - 2.0f, fillH, 2.5f,
                                         barTop, barBot, Color{0, 0, 0, 0}, 0.0f);
            }
        }
    }

    // High-contrast board background (shifts to blazing magenta-indigo in Frenzy Mode)
    const Color activeBoardBg = isFrenzy ? Color{0x24, 0x06, 0x26, 255} : BG_BOARD;
    ID2D1SolidColorBrush* boardBgBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(activeBoardBg), &boardBgBrush))) {
        rt->FillRectangle(D2D1::RectF(bx, by, bx + bw, by + bh), boardBgBrush);
        SafeRelease(boardBgBrush);
    }

    // Centered HUST Emblem Watermark inside Playfield Matrix
    const float wmW = 140.0f;
    const float wmH = 210.0f;
    drawHustEmblem(rt, bx + (bw - wmW) * 0.5f, by + (bh - wmH) * 0.5f - 10.0f, wmW, wmH, false, isFrenzy ? 0.14f : 0.095f);

    // Subtle matrix grid lines (orange-gold overdrive in Frenzy Mode)
    const Color activeGridCol = isFrenzy ? Color{0xC8, 0x4E, 0x1F, 125} : GRID_LINE;
    ID2D1SolidColorBrush* gridBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(activeGridCol), &gridBrush))) {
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

    // Locked matrix blocks (+ EA Blitz Power-Up Mino overlays)
    for (int r = 0; r < BOARD_ROWS; ++r) {
        for (int c = 0; c < BOARD_COLS; ++c) {
            int val = board.getCell(r, c);
            if (val != 0) {
                PieceType pt = static_cast<PieceType>(val);
                const float cx = bx + static_cast<float>(c * CELL_SIZE);
                const float cy = by + static_cast<float>(r * CELL_SIZE);
                drawNeonBlock(rt, cx, cy, static_cast<float>(CELL_SIZE), getGuidelineColor(pt), false);
                const PowerUpType pu = board.getPowerUpCell(r, c);
                if (pu != PowerUpType::None) {
                    drawPowerUpBadge(rt, fmtBrandSub_, cx, cy, static_cast<float>(CELL_SIZE), pu);
                }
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

        const auto activeCells = active->getOccupiedCells();
        for (size_t i = 0; i < activeCells.size(); ++i) {
            const auto& cell = activeCells[i];
            if (cell.y >= 0 && cell.y < BOARD_ROWS && cell.x >= 0 && cell.x < BOARD_COLS) {
                const float cx = bx + static_cast<float>(cell.x * CELL_SIZE);
                const float cy = by + static_cast<float>(cell.y * CELL_SIZE);
                drawNeonBlock(rt, cx, cy, static_cast<float>(CELL_SIZE), active->getColor(), false);
                if (board.getActivePowerUpType() != PowerUpType::None &&
                    static_cast<int>(i) == board.getActivePowerUpCellIdx()) {
                    drawPowerUpBadge(rt, fmtBrandSub_, cx, cy, static_cast<float>(CELL_SIZE), board.getActivePowerUpType());
                }
            }
        }
    }

    // Brief subtle warm screen wash inside board on line clear
    if (flashStrength > 0.01f) {
        const float washAlpha = (board.getLastLinesClearedCount() >= 4 ? 0.09f : 0.055f) * flashStrength * flashStrength;
        ID2D1SolidColorBrush* washBrush = nullptr;
        if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(HUST_GOLD_LIGHT, washAlpha), &washBrush))) {
            rt->FillRectangle(D2D1::RectF(bx, by, bx + bw, by + bh), washBrush);
            SafeRelease(washBrush);
        }
    }

    // Line-Clear Row Flash, Shatter Collapse & Sweeping Laser Shockwave Effect
    const auto& clearEffects = board.getActiveClearEffects();
    if (!clearEffects.empty() && flashStrength > 0.0f) {
        const bool isTetrisClear = (clearEffects.size() >= 4);
        const float easeOut = 1.0f - std::pow(1.0f - clearProgress, 3.0f);
        const float cellH = static_cast<float>(CELL_SIZE);
        const float cellW = static_cast<float>(CELL_SIZE);

        for (const auto& fx : clearEffects) {
            const float rowTop = by + static_cast<float>(fx.row) * cellH;
            const float rowMid = rowTop + cellH * 0.5f;

            // 1. Dissolving original row blocks tinted toward bright ivory/gold, collapsing vertically
            const float blockScaleY = std::max(0.08f, 1.0f - easeOut * 0.92f);
            const float blockAlpha = std::clamp((1.0f - clearProgress) * 1.15f, 0.0f, 1.0f);
            const float halfH = (cellH * 0.5f - 1.2f) * blockScaleY;
            const float whiteBlend = std::clamp(0.42f + 0.55f * (1.0f - clearProgress), 0.0f, 1.0f);

            for (int col = 0; col < BOARD_COLS; ++col) {
                const Color orig = getGuidelineColor(static_cast<PieceType>(fx.colors[col]));
                Color hot;
                hot.r = static_cast<uint8_t>(std::min(255.0f, orig.r + (255.0f - orig.r) * whiteBlend));
                hot.g = static_cast<uint8_t>(std::min(255.0f, orig.g + (248.0f - orig.g) * whiteBlend));
                hot.b = static_cast<uint8_t>(std::min(255.0f, orig.b + (220.0f - orig.b) * whiteBlend));
                hot.a = 255;

                // Subtle outward split as cells vanish
                const float distFromCenter = (static_cast<float>(col) - 4.5f);
                const float spreadX = distFromCenter * easeOut * (isTetrisClear ? 9.0f : 5.5f);
                const float cx = bx + static_cast<float>(col) * cellW + spreadX;

                ID2D1SolidColorBrush* cellBrush = nullptr;
                if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(hot, blockAlpha * 0.95f), &cellBrush))) {
                    D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(
                        D2D1::RectF(cx + 1.5f, rowMid - halfH, cx + cellW - 1.5f, rowMid + halfH),
                        3.0f, 3.0f
                    );
                    rt->FillRoundedRectangle(rr, cellBrush);
                    SafeRelease(cellBrush);
                }
            }

            // 2. Soft golden/crimson expanding shockwave glow across the cleared row
            const float expandX = (isTetrisClear ? 22.0f : 12.0f) * easeOut;
            const float auraHalfH = cellH * (0.62f + 0.35f * (1.0f - clearProgress)) * std::max(0.25f, 1.0f - easeOut * 0.6f);
            const Color auraCol = isTetrisClear ? HUST_GOLD : HUST_GOLD_LIGHT;
            ID2D1SolidColorBrush* auraBrush = nullptr;
            if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(auraCol, flashStrength * (isTetrisClear ? 0.58f : 0.44f)), &auraBrush))) {
                D2D1_ROUNDED_RECT auraRect = D2D1::RoundedRect(
                    D2D1::RectF(bx - expandX, rowMid - auraHalfH, bx + bw + expandX, rowMid + auraHalfH),
                    6.0f, 6.0f
                );
                rt->FillRoundedRectangle(auraRect, auraBrush);
                SafeRelease(auraBrush);
            }

            // 3. Razor-bright white core beam shooting symmetrically outward from center
            const float beamHalfW = (bw * 0.5f + expandX) * std::min(1.0f, clearProgress * 3.8f + 0.18f);
            const float beamHalfH = std::max(1.2f, cellH * 0.24f * (1.0f - easeOut * 0.88f));
            const float boardMidX = bx + bw * 0.5f;
            ID2D1SolidColorBrush* beamBrush = nullptr;
            if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(1.0f, 0.99f, 0.90f, flashStrength * 0.96f), &beamBrush))) {
                D2D1_ROUNDED_RECT beamRect = D2D1::RoundedRect(
                    D2D1::RectF(boardMidX - beamHalfW, rowMid - beamHalfH, boardMidX + beamHalfW, rowMid + beamHalfH),
                    3.0f, 3.0f
                );
                rt->FillRoundedRectangle(beamRect, beamBrush);
                SafeRelease(beamBrush);
            }
        }
    }

    // Crisp HUST Gold Playfield Border (thickens briefly during line clear)
    ID2D1SolidColorBrush* boardBorderBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(flashStrength > 0.05f ? HUST_GOLD_LIGHT : HUST_GOLD), &boardBorderBrush))) {
        rt->DrawRectangle(D2D1::RectF(bx, by, bx + bw, by + bh), boardBorderBrush, 2.2f + 1.8f * flashStrength);
        SafeRelease(boardBorderBrush);
    }

    // Glowing Shatter Debris Particles (drawn over the board border so sparks fly outward!)
    const auto& particles = board.getClearParticles();
    if (!particles.empty()) {
        for (const auto& pt : particles) {
            if (pt.life <= 0.0f || pt.maxLife <= 0.0f) continue;
            const float alpha = std::clamp(pt.life / pt.maxLife, 0.0f, 1.0f);
            const float px = bx + pt.x;
            const float py = by + pt.y;
            const float half = pt.size * (0.45f + 0.55f * alpha);

            // Outer soft glow halo
            ID2D1SolidColorBrush* haloBrush = nullptr;
            if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(pt.color, alpha * 0.28f), &haloBrush))) {
                rt->FillRoundedRectangle(
                    D2D1::RoundedRect(D2D1::RectF(px - half * 1.45f, py - half * 1.45f,
                                                  px + half * 1.45f, py + half * 1.45f),
                                      half * 0.7f, half * 0.7f),
                    haloBrush
                );
                SafeRelease(haloBrush);
            }

            // Bright crisp core spark
            ID2D1SolidColorBrush* coreBrush = nullptr;
            if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(pt.color, alpha * 0.95f), &coreBrush))) {
                rt->FillRoundedRectangle(
                    D2D1::RoundedRect(D2D1::RectF(px - half, py - half, px + half, py + half),
                                      1.0f, 1.0f),
                    coreBrush
                );
                SafeRelease(coreBrush);
            }
        }
    }

    // Special 4-Line "TETRIS!" Celebration Banner (TC-11) with smooth pulse & fade
    if (board.getTetrisBannerTimer() > 0.0f) {
        const float dur = std::max(0.01f, board.getTetrisBannerDuration());
        const float rem = std::clamp(board.getTetrisBannerTimer() / dur, 0.0f, 1.0f);
        const float fade = (rem < 0.25f) ? (rem / 0.25f) : 1.0f;
        const float rise = (1.0f - rem) * 14.0f;
        const float bannerY = by + 84.0f - rise;
        const float pulse = 0.5f + 0.5f * std::sin((1.0f - rem) * 20.0f);

        // Glowing gold halo behind Tetris banner
        drawRoundedPanel(rt, bx + 8.0f, bannerY - 4.0f, bw - 16.0f, 76.0f, 12.0f,
                         Color{0xF3, 0xC1, 0x08, static_cast<uint8_t>((45.0f + 55.0f * pulse) * fade)},
                         Color{0xFF, 0xDF, 0x73, static_cast<uint8_t>((130.0f + 100.0f * pulse) * fade)}, 1.6f);

        Color topC{HUST_RED_BRIGHT.r, HUST_RED_BRIGHT.g, HUST_RED_BRIGHT.b, static_cast<uint8_t>(248.0f * fade)};
        Color botC{0x6E, 0x09, 0x15, static_cast<uint8_t>(245.0f * fade)};
        Color brdC{HUST_GOLD.r, HUST_GOLD.g, HUST_GOLD.b, static_cast<uint8_t>(255.0f * fade)};
        drawGradientRoundedPanel(rt, bx + 12.0f, bannerY, bw - 24.0f, 68.0f, 10.0f,
                                 topC, botC, brdC, 2.6f);
        const std::wstring bannerHead = (board.isLastClearBackToBack() && isBlitz)
            ? L"⚡ BACK-TO-BACK TETRIS! ⚡"
            : L"★  TETRIS!  +800 × LEVEL  ★";
        drawText(rt, fmtMenuBtn_, bannerHead,
                 D2D1::RectF(bx + 16.0f, bannerY + 4.0f, bx + bw - 16.0f, bannerY + 44.0f),
                 Color{HUST_GOLD.r, HUST_GOLD.g, HUST_GOLD.b, static_cast<uint8_t>(255.0f * fade)},
                 DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        std::wstring subLine = L"+" + std::to_wstring(board.getLastClearPointsAwarded()) + L" ĐIỂM";
        if (isBlitz) {
            subLine += L"  •  ×" + std::to_wstring(scoreMgr.getBlitzMultiplier());
        } else if (board.getLastClearComboSnapshot() > 0) {
            subLine += L"  •  COMBO ×" + std::to_wstring(board.getLastClearComboSnapshot());
        }
        drawText(rt, fmtPanelLabel_, subLine,
                 D2D1::RectF(bx + 16.0f, bannerY + 40.0f, bx + bw - 16.0f, bannerY + 64.0f),
                 Color{HUST_IVORY.r, HUST_IVORY.g, HUST_IVORY.b, static_cast<uint8_t>(245.0f * fade)},
                 DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    } else if (board.getLineClearPopupTimer() > 0.0f && board.getLastLinesClearedCount() >= 1 && board.getLastLinesClearedCount() <= 3) {
        // Floating Callout Pill for Single / Double / Triple line clears
        const int lines = board.getLastLinesClearedCount();
        const float dur = std::max(0.01f, board.getLineClearPopupDuration());
        const float rem = std::clamp(board.getLineClearPopupTimer() / dur, 0.0f, 1.0f);
        const float fade = (rem < 0.30f) ? (rem / 0.30f) : 1.0f;
        const float rise = (1.0f - rem) * 14.0f;

        // Fixed upper-board callout zone so cleared bottom rows & active stack stay fully visible
        const float popupY = by + 86.0f - rise;
        const float popupW = (lines >= 3) ? 236.0f : 204.0f;
        const float popupH = (board.getLastClearComboSnapshot() > 0) ? 50.0f : 36.0f;
        const float popupX = bx + (bw - popupW) * 0.5f;

        std::wstring label;
        Color accentCol = HUST_GOLD;
        if (lines == 1) {
            label = L"SINGLE!  +" + std::to_wstring(board.getLastClearPointsAwarded());
            accentCol = HUST_GOLD_LIGHT;
        } else if (lines == 2) {
            label = L"DOUBLE!  +" + std::to_wstring(board.getLastClearPointsAwarded());
            accentCol = HUST_GOLD;
        } else {
            label = L"★ TRIPLE!  +" + std::to_wstring(board.getLastClearPointsAwarded()) + L" ★";
            accentCol = Color{0xFF, 0xA8, 0x28, 255};
        }

        drawGradientRoundedPanel(rt, popupX, popupY, popupW, popupH, 9.0f,
                                 Color{0x7A, 0x0C, 0x1A, static_cast<uint8_t>(235.0f * fade)},
                                 Color{0x2A, 0x05, 0x0B, static_cast<uint8_t>(235.0f * fade)},
                                 Color{accentCol.r, accentCol.g, accentCol.b, static_cast<uint8_t>(240.0f * fade)},
                                 1.8f);
        const float labelBottom = (board.getLastClearComboSnapshot() > 0) ? (popupY + 30.0f) : (popupY + popupH);
        drawText(rt, fmtHeader_, label,
                 D2D1::RectF(popupX + 8.0f, popupY, popupX + popupW - 8.0f, labelBottom),
                 Color{accentCol.r, accentCol.g, accentCol.b, static_cast<uint8_t>(255.0f * fade)},
                 DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        if (board.getLastClearComboSnapshot() > 0) {
            std::wstring comboTxt = L"COMBO ×" + std::to_wstring(board.getLastClearComboSnapshot()) + L" STREAK";
            drawText(rt, fmtBrandSub_, comboTxt,
                     D2D1::RectF(popupX + 8.0f, popupY + 26.0f, popupX + popupW - 8.0f, popupY + popupH - 2.0f),
                     Color{HUST_IVORY.r, HUST_IVORY.g, HUST_IVORY.b, static_cast<uint8_t>(240.0f * fade)},
                     DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
    }

    // Active Frenzy Ribbon at top edge of board (subtle, unobtrusive)
    if (isFrenzy) {
        std::wstring fLabel = L"★  FRENZY ×2  •  " + formatTwoDigits(static_cast<int>(std::ceil(board.getFrenzyTimer()))) + L"s  ★";
        drawGradientRoundedPanel(rt, bx + 54.0f, by + 10.0f, bw - 108.0f, 26.0f, 7.0f,
                                 Color{0xFF, 0x2A, 0x9D, 240}, Color{0x9C, 0x0C, 0x62, 240}, HUST_GOLD, 1.8f);
        drawText(rt, fmtPanelLabel_, fLabel,
                 D2D1::RectF(bx + 56.0f, by + 10.0f, bx + bw - 56.0f, by + 36.0f),
                 HUST_GOLD, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    // Power-Up Trigger Callout (upper board zone below Frenzy ribbon)
    if (board.getPowerUpPopupTimer() > 0.0f && board.getPowerUpPopupType() != PowerUpType::None) {
        const float rem = std::clamp(board.getPowerUpPopupTimer() / std::max(0.01f, board.getPowerUpPopupDuration()), 0.0f, 1.0f);
        const float fade = (rem < 0.25f) ? (rem / 0.25f) : 1.0f;
        const float py = by + (isFrenzy ? 44.0f : 42.0f);
        std::wstring puText;
        Color puCol = HUST_GOLD;
        switch (board.getPowerUpPopupType()) {
            case PowerUpType::Magnet:
                puText = L"MAGNET! KÉO SẬP LỖ TRỐNG";
                puCol = Color{0xFF, 0x6E, 0xA8, 255};
                break;
            case PowerUpType::TimeShift:
                puText = L"TIME SHIFT! +5 GIÂY";
                puCol = Color{0x64, 0xFF, 0xDA, 255};
                break;
            case PowerUpType::Super7:
                puText = L"★ SUPER 7! PHÁ ĐÁY +×3 ★";
                puCol = HUST_GOLD;
                break;
            default:
                break;
        }
        drawRoundedPanel(rt, bx + 28.0f, py, bw - 56.0f, 30.0f, 8.0f,
                         Color{0x28, 0x05, 0x1A, static_cast<uint8_t>(235.0f * fade)},
                         Color{puCol.r, puCol.g, puCol.b, static_cast<uint8_t>(245.0f * fade)}, 1.8f);
        drawText(rt, fmtPanelLabel_, puText,
                 D2D1::RectF(bx + 32.0f, py, bx + bw - 32.0f, py + 30.0f),
                 Color{puCol.r, puCol.g, puCol.b, static_cast<uint8_t>(255.0f * fade)},
                 DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    // Opening 3-2-1 Blitz Countdown Overlay
    if (engine.getBlitzStartCountdownSeconds() > 0.0f) {
        const int beat = std::max(1, static_cast<int>(std::ceil(engine.getBlitzStartCountdownSeconds())));
        drawRoundedPanel(rt, bx + 95.0f, by + 235.0f, bw - 190.0f, 118.0f, 16.0f,
                         Color{0x36, 0x06, 0x14, 238}, HUST_GOLD, 2.8f);
        drawText(rt, fmtTitle_, std::to_wstring(beat),
                 D2D1::RectF(bx + 95.0f, by + 242.0f, bx + bw - 95.0f, by + 312.0f),
                 HUST_GOLD, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        drawText(rt, fmtPanelLabel_, L"BLITZ SẴN SÀNG!",
                 D2D1::RectF(bx + 95.0f, by + 310.0f, bx + bw - 95.0f, by + 344.0f),
                 HUST_IVORY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    // ==================== RIGHT COLUMN ====================
    // 1. NEXT (3) Queue Panel
    drawHustSidePanel(rt, RIGHT_COL_X, NEXT_PANEL_Y, RIGHT_COL_W, NEXT_PANEL_H, fmtHeader_, L"★  NEXT (3)");

    const auto nextThree = const_cast<Board&>(board).getNextQueue(NEXT_QUEUE_SIZE);
    for (size_t i = 0; i < nextThree.size(); ++i) {
        const float slotY = NEXT_PANEL_Y + 44.0f + static_cast<float>(i) * 80.0f;
        const float cellPx = (i == 0) ? 25.0f : 21.0f;
        drawMiniPieceCentered(rt, nextThree[i],
                              RIGHT_COL_X + 18.0f, slotY,
                              RIGHT_COL_W - 36.0f, 70.0f, cellPx, false);
    }

    // 2. SCORE / LEVEL (or BLITZ TIMER + PROGRESS BAR + MULTIPLIER) / LINES / TOP SCORE Panel
    const std::wstring scoreHdr = isBlitz
        ? (L"★  BLITZ • " + std::to_wstring(engine.getSelectedBlitzDuration()) + L"s")
        : L"★  ĐIỂM SỐ & CẤP ĐỘ";
    drawHustSidePanel(rt, RIGHT_COL_X, SCORE_PANEL_Y, RIGHT_COL_W, SCORE_PANEL_H, fmtHeader_, scoreHdr);

    const float padX = RIGHT_COL_X + 20.0f;
    const float rightEdge = RIGHT_COL_X + RIGHT_COL_W - 16.0f;

    // SCORE (+ EA Tetris Blitz ×N Multiplier Badge)
    drawText(rt, fmtPanelLabel_, L"SCORE (ĐIỂM HIỆN TẠI)",
             D2D1::RectF(padX, SCORE_PANEL_Y + 44.0f, rightEdge, SCORE_PANEL_Y + 62.0f), HUST_GOLD);
    drawText(rt, fmtStatValue_, formatScoreSixDigits(scoreMgr.getScore()),
             D2D1::RectF(padX, SCORE_PANEL_Y + 62.0f, isBlitz ? (rightEdge - 58.0f) : rightEdge, SCORE_PANEL_Y + 96.0f), TEXT_PRIMARY);
    if (isBlitz) {
        std::wstring multStr = L"×" + std::to_wstring(scoreMgr.getBlitzMultiplier());
        drawGradientRoundedPanel(rt, rightEdge - 56.0f, SCORE_PANEL_Y + 64.0f, 54.0f, 28.0f, 7.0f,
                                 isFrenzy ? Color{0xFF, 0x2A, 0x9D, 255} : Color{0xB8, 0x16, 0x26, 255},
                                 isFrenzy ? Color{0x9C, 0x0C, 0x62, 255} : Color{0x6E, 0x09, 0x15, 255},
                                 HUST_GOLD, 1.6f);
        drawText(rt, fmtPanelLabel_, multStr,
                 D2D1::RectF(rightEdge - 56.0f, SCORE_PANEL_Y + 64.0f, rightEdge - 2.0f, SCORE_PANEL_Y + 92.0f),
                 HUST_GOLD, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    if (isBlitz) {
        // TIME LEFT + Horizontal Gold/Red Progress Bar (EA Tetris Blitz signature)
        const float remSec = engine.getBlitzRemainingSeconds();
        const float maxSec = std::max(1.0f, engine.getBlitzMaxDurationSeconds());
        const float pct = std::clamp(remSec / maxSec, 0.0f, 1.0f);
        const bool urgent = (remSec > 0.0f && remSec <= 10.0f);
        const bool blinkDim = urgent && (static_cast<int>(remSec * 4.0f) % 2 == 1);
        const Color timerLabelCol = urgent ? LABEL_RED : HUST_GOLD_LIGHT;
        const Color timerValCol = urgent ? (blinkDim ? LABEL_ORANGE : LABEL_RED) : TEXT_PRIMARY;

        drawText(rt, fmtPanelLabel_, L"THỜI GIAN CÒN LẠI",
                 D2D1::RectF(padX, SCORE_PANEL_Y + 104.0f, rightEdge, SCORE_PANEL_Y + 122.0f), timerLabelCol);
        drawText(rt, fmtStatValue_, formatCountdownMMSS(remSec),
                 D2D1::RectF(padX, SCORE_PANEL_Y + 120.0f, rightEdge, SCORE_PANEL_Y + 150.0f), timerValCol);

        // Progress bar directly underneath MM:SS
        const float barY = SCORE_PANEL_Y + 154.0f;
        const float barW = RIGHT_COL_W - 36.0f;
        drawRoundedPanel(rt, padX, barY, barW, 8.0f, 4.0f, Color{0x1A, 0x04, 0x08, 255}, Color{0x7A, 0x18, 0x28, 190}, 1.0f);
        if (pct > 0.01f) {
            drawRoundedPanel(rt, padX + 1.0f, barY + 1.0f, (barW - 2.0f) * pct, 6.0f, 3.0f,
                             urgent ? LABEL_RED : HUST_GOLD, Color{0, 0, 0, 0}, 0.0f);
        }
    } else {
        // LEVEL
        drawText(rt, fmtPanelLabel_, L"LEVEL (CẤP ĐỘ)",
                 D2D1::RectF(padX, SCORE_PANEL_Y + 108.0f, rightEdge, SCORE_PANEL_Y + 126.0f), LABEL_ORANGE);
        drawText(rt, fmtStatValue_, formatTwoDigits(scoreMgr.getCurrentLevel()),
                 D2D1::RectF(padX, SCORE_PANEL_Y + 126.0f, rightEdge, SCORE_PANEL_Y + 160.0f), TEXT_PRIMARY);
    }

    // LINES
    drawText(rt, fmtPanelLabel_, L"LINES (SỐ HÀNG ĐÃ XÓA)",
             D2D1::RectF(padX, SCORE_PANEL_Y + 172.0f, rightEdge, SCORE_PANEL_Y + 190.0f), LABEL_GREEN);
    drawText(rt, fmtStatValue_, std::to_wstring(scoreMgr.getLinesCleared()),
             D2D1::RectF(padX, SCORE_PANEL_Y + 190.0f, rightEdge, SCORE_PANEL_Y + 224.0f), TEXT_PRIMARY);

    // TOP SCORE (per mode)
    drawText(rt, fmtPanelLabel_, isBlitz ? L"BLITZ TOP (KỶ LỤC)" : L"TOP SCORE (KỶ LỤC)",
             D2D1::RectF(padX, SCORE_PANEL_Y + 236.0f, rightEdge, SCORE_PANEL_Y + 254.0f), HUST_GOLD_LIGHT);
    drawText(rt, fmtStatSub_, formatScoreSixDigits(scoreMgr.getHighScoreForMode(engine.getGameMode())),
             D2D1::RectF(padX, SCORE_PANEL_Y + 255.0f, rightEdge, SCORE_PANEL_Y + 288.0f), HUST_GOLD);

    if (scoreMgr.getCombo() > 0) {
        std::wstring comboStr = L"★ COMBO ×" + std::to_wstring(scoreMgr.getCombo()) + L" STREAK";
        drawRoundedPanel(rt, padX - 4.0f, SCORE_PANEL_Y + 294.0f, RIGHT_COL_W - 32.0f, 26.0f, 6.0f,
                         Color{0x6E, 0x0B, 0x18, 230}, HUST_GOLD, 1.1f);
        drawText(rt, fmtPanelLabel_, comboStr,
                 D2D1::RectF(padX - 4.0f, SCORE_PANEL_Y + 294.0f, rightEdge, SCORE_PANEL_Y + 320.0f),
                 HUST_GOLD, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    } else if (isBlitz) {
        std::wstring spdBadge = isFrenzy
            ? L"⚡ FRENZY ×2 • TỐC ĐỘ MAX"
            : L"⚡ MAX (20G) • FRENZY " + std::to_wstring(static_cast<int>(std::round(board.getFrenzyCharge() * 100.0f))) + L"%";
        drawRoundedPanel(rt, padX - 4.0f, SCORE_PANEL_Y + 294.0f, RIGHT_COL_W - 32.0f, 26.0f, 6.0f,
                         isFrenzy ? Color{0x9C, 0x0C, 0x62, 240} : Color{0x7A, 0x12, 0x1C, 235},
                         isFrenzy ? HUST_GOLD : LABEL_RED, 1.1f);
        drawText(rt, fmtBrandSub_, spdBadge,
                 D2D1::RectF(padX - 4.0f, SCORE_PANEL_Y + 294.0f, rightEdge, SCORE_PANEL_Y + 320.0f),
                 HUST_GOLD, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    } else {
        drawText(rt, fmtBrandSub_, L"CHUẨN TETRIS GUIDELINE • SRS",
                 D2D1::RectF(padX, SCORE_PANEL_Y + 296.0f, rightEdge, SCORE_PANEL_Y + 320.0f), TEXT_SECONDARY);
    }

    // ==================== BOTTOM CONTROL BAR ====================
    drawRoundedPanel(rt, 24.0f, 725.0f, VIRTUAL_WIDTH - 48.0f, 27.0f, 7.0f,
                     Color{0x24, 0x05, 0x0C, 230}, Color{0x7A, 0x18, 0x28, 180}, 1.1f);
    drawText(rt, fmtFooter_,
             L"Phím: ←→ Di chuyển  |  ↑/X Xoay CW  |  Z Xoay CCW  |  ↓ Rơi mềm  |  Space Rơi cứng  |  C Hold  |  P Tạm dừng",
             D2D1::RectF(28.0f, 725.0f, VIRTUAL_WIDTH - 28.0f, 752.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

void D2DRenderer::drawMenuOverlay(ID2D1RenderTarget* rt, GameEngine& engine, int selectedIndex) {
    using namespace theme;
    ID2D1SolidColorBrush* dimBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(0.08f, 0.01f, 0.03f, 0.80f), &dimBrush))) {
        rt->FillRectangle(D2D1::RectF(14.0f, 72.0f, VIRTUAL_WIDTH - 14.0f, VIRTUAL_HEIGHT - 12.0f), dimBrush);
        SafeRelease(dimBrush);
    }

    const float cardW = MENU_CARD_W;
    const float cardH = MENU_CARD_H;
    const float cardX = MENU_CARD_X;
    const float cardY = MENU_CARD_Y;

    // Double-framed HUST Royal Crimson & Gold Modal Card
    drawRoundedPanel(rt, cardX - 3.0f, cardY - 3.0f, cardW + 6.0f, cardH + 6.0f, 18.0f,
                     Color{0x12, 0x02, 0x05, 190}, HUST_RED, 2.5f);
    drawGradientRoundedPanel(rt, cardX, cardY, cardW, cardH, 16.0f,
                             BG_CARD_TOP, BG_CARD_BOT, HUST_GOLD, 2.2f);

    // Top Crimson Banner Strip inside Menu Card
    drawGradientRoundedPanel(rt, cardX + 3.0f, cardY + 3.0f, cardW - 6.0f, 188.0f, 13.0f,
                             Color{0x6E, 0x0C, 0x1A, 235}, Color{0x32, 0x06, 0x0E, 235},
                             Color{0, 0, 0, 0}, 0.0f);

    // Prominent Official Logo Đại học Bách Khoa Hà Nội (60x90, 2:3 ratio)
    const float logoW = 58.0f;
    const float logoH = 87.0f;
    drawHustEmblem(rt, cardX + (cardW - logoW) * 0.5f, cardY + 16.0f, logoW, logoH, true, 1.0f);

    // Decorative gold lines flanking the HUST Logo
    ID2D1SolidColorBrush* goldLine = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(HUST_GOLD, 0.55f), &goldLine))) {
        const float midLogoY = cardY + 60.0f;
        rt->DrawLine(D2D1::Point2F(cardX + 48.0f, midLogoY),
                     D2D1::Point2F(cardX + (cardW - logoW) * 0.5f - 18.0f, midLogoY), goldLine, 1.4f);
        rt->DrawLine(D2D1::Point2F(cardX + (cardW + logoW) * 0.5f + 18.0f, midLogoY),
                     D2D1::Point2F(cardX + cardW - 48.0f, midLogoY), goldLine, 1.4f);
        rt->DrawLine(D2D1::Point2F(cardX + 36.0f, cardY + 192.0f),
                     D2D1::Point2F(cardX + cardW - 36.0f, cardY + 192.0f), goldLine, 1.2f);
        SafeRelease(goldLine);
    }

    drawText(rt, fmtBrandTitle_, L"ĐẠI HỌC BÁCH KHOA HÀ NỘI (HUST)",
             D2D1::RectF(cardX + 20.0f, cardY + 110.0f, cardX + cardW - 20.0f, cardY + 132.0f),
             HUST_GOLD, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtBanner_, L"TETRIS BÁCH KHOA • OOP",
             D2D1::RectF(cardX + 20.0f, cardY + 131.0f, cardX + cardW - 20.0f, cardY + 166.0f),
             TEXT_PRIMARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtFooter_, L"Chuẩn Tetris Guideline • 7-Bag • SRS Wall Kick • Nhóm 81",
             D2D1::RectF(cardX + 20.0f, cardY + 166.0f, cardX + cardW - 20.0f, cardY + 188.0f),
             HUST_GOLD_LIGHT, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    const bool soundOn = engine.getSoundManager().isSFXEnabled() || engine.getSoundManager().isBGMEnabled();
    const std::wstring items[4] = {
        L"▶  BẮT ĐẦU CHƠI (PLAY)",
        L"★  BẢNG XẾP HẠNG BÁCH KHOA",
        soundOn ? L"♪  ÂM THANH: ĐANG BẬT" : L"♪  ÂM THANH: ĐANG TẮT",
        L"✕  THOÁT TRÒ CHƠI"
    };

    for (int i = 0; i < 4; ++i) {
        const bool active = (i == selectedIndex);
        const float btnY = cardY + MENU_BTN_FIRST_Y + static_cast<float>(i) * MENU_BTN_STEP_Y;
        drawHustButton(rt, fmtMenuBtn_,
                       cardX + MENU_BTN_MARGIN_X, btnY,
                       cardW - 2.0f * MENU_BTN_MARGIN_X, MENU_BTN_H,
                       items[i], active);
    }

    drawText(rt, fmtFooter_, L"Bấm chuột để chọn  •  Dùng ↑/↓ và Enter / Space để điều khiển",
             D2D1::RectF(cardX + 16.0f, cardY + cardH - 46.0f, cardX + cardW - 16.0f, cardY + cardH - 14.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

void D2DRenderer::drawModeSelectOverlay(ID2D1RenderTarget* rt, GameEngine& engine,
                                        GameMode selectedMode, int durationSec, int focusedRow) {
    using namespace theme;
    ID2D1SolidColorBrush* dimBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(0.08f, 0.01f, 0.03f, 0.84f), &dimBrush))) {
        rt->FillRectangle(D2D1::RectF(14.0f, 72.0f, VIRTUAL_WIDTH - 14.0f, VIRTUAL_HEIGHT - 12.0f), dimBrush);
        SafeRelease(dimBrush);
    }

    const float cardW = MODESELECT_CARD_W;
    const float cardH = MODESELECT_CARD_H;
    const float cardX = MODESELECT_CARD_X;
    const float cardY = MODESELECT_CARD_Y;

    drawRoundedPanel(rt, cardX - 3.0f, cardY - 3.0f, cardW + 6.0f, cardH + 6.0f, 18.0f,
                     Color{0x12, 0x02, 0x05, 195}, HUST_RED, 2.5f);
    drawGradientRoundedPanel(rt, cardX, cardY, cardW, cardH, 16.0f,
                             BG_CARD_TOP, BG_CARD_BOT, HUST_GOLD, 2.2f);
    drawGradientRoundedPanel(rt, cardX + 3.0f, cardY + 3.0f, cardW - 6.0f, 108.0f, 13.0f,
                             Color{0x6E, 0x0C, 0x1A, 235}, Color{0x32, 0x06, 0x0E, 235},
                             Color{0, 0, 0, 0}, 0.0f);

    drawHustEmblem(rt, cardX + 34.0f, cardY + 20.0f, 44.0f, 66.0f, true, 1.0f);
    drawText(rt, fmtBrandSub_, L"TETRIS BÁCH KHOA • NHÓM 81",
             D2D1::RectF(cardX + 94.0f, cardY + 20.0f, cardX + cardW - 24.0f, cardY + 42.0f),
             HUST_GOLD_LIGHT, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtBanner_, L"CHỌN CHẾ ĐỘ CHƠI",
             D2D1::RectF(cardX + 94.0f, cardY + 42.0f, cardX + cardW - 24.0f, cardY + 86.0f),
             HUST_GOLD, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    const float left = cardX + MODESELECT_MARGIN_X;
    const float contentW = cardW - 2.0f * MODESELECT_MARGIN_X;

    // Classic Mode Card
    const bool classicSelected = (selectedMode == GameMode::Classic);
    const bool classicFocused = (focusedRow == 0);
    if (classicSelected || classicFocused) {
        drawRoundedPanel(rt, left - 2.0f, cardY + MODESELECT_CLASSIC_Y - 2.0f, contentW + 4.0f, MODESELECT_CLASSIC_H + 4.0f,
                         12.0f, Color{0xF3, 0xC1, 0x08, 30}, Color{0xF3, 0xC1, 0x08, classicFocused ? uint8_t(160) : uint8_t(90)}, 1.4f);
    }
    drawGradientRoundedPanel(rt, left, cardY + MODESELECT_CLASSIC_Y, contentW, MODESELECT_CLASSIC_H, 10.0f,
                             classicSelected ? BTN_ACTIVE_TOP : BTN_IDLE_TOP,
                             classicSelected ? BTN_ACTIVE_BOT : BTN_IDLE_BOT,
                             classicSelected ? HUST_GOLD : BTN_IDLE_BORDER,
                             classicSelected ? 2.2f : 1.3f);
    drawText(rt, fmtMenuBtn_, classicSelected ? L"●  CỔ ĐIỂN (CLASSIC)" : L"○  CỔ ĐIỂN (CLASSIC)",
             D2D1::RectF(left + 18.0f, cardY + MODESELECT_CLASSIC_Y + 10.0f, left + contentW - 18.0f, cardY + MODESELECT_CLASSIC_Y + 42.0f),
             classicSelected ? HUST_GOLD : TEXT_PRIMARY, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtFooter_, L"Bắt đầu Level 1, tăng dần tốc độ mỗi 10 hàng • Chơi đến khi đầy bàn",
             D2D1::RectF(left + 18.0f, cardY + MODESELECT_CLASSIC_Y + 44.0f, left + contentW - 18.0f, cardY + MODESELECT_CLASSIC_Y + 72.0f),
             classicSelected ? HUST_IVORY : TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    // Blitz Mode Card
    const bool blitzSelected = (selectedMode == GameMode::Blitz);
    const bool blitzFocused = (focusedRow == 1 || focusedRow == 2);
    if (blitzSelected || blitzFocused) {
        drawRoundedPanel(rt, left - 2.0f, cardY + MODESELECT_BLITZ_Y - 2.0f, contentW + 4.0f, MODESELECT_BLITZ_H + 4.0f,
                         12.0f, Color{0xF3, 0xC1, 0x08, 30}, Color{0xF3, 0xC1, 0x08, blitzFocused ? uint8_t(160) : uint8_t(90)}, 1.4f);
    }
    drawGradientRoundedPanel(rt, left, cardY + MODESELECT_BLITZ_Y, contentW, MODESELECT_BLITZ_H, 10.0f,
                             blitzSelected ? BTN_ACTIVE_TOP : BTN_IDLE_TOP,
                             blitzSelected ? BTN_ACTIVE_BOT : BTN_IDLE_BOT,
                             blitzSelected ? HUST_GOLD : BTN_IDLE_BORDER,
                             blitzSelected ? 2.2f : 1.3f);
    drawText(rt, fmtMenuBtn_, blitzSelected ? L"●  ⚡ BLITZ (ĐUA ĐIỂM)" : L"○  ⚡ BLITZ (ĐUA ĐIỂM)",
             D2D1::RectF(left + 18.0f, cardY + MODESELECT_BLITZ_Y + 10.0f, left + contentW - 18.0f, cardY + MODESELECT_BLITZ_Y + 42.0f),
             blitzSelected ? HUST_GOLD : TEXT_PRIMARY, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtFooter_, L"Tốc độ MAX • Frenzy ×2 • Hold ×2 • Magnet / Time Shift / Super 7",
             D2D1::RectF(left + 18.0f, cardY + MODESELECT_BLITZ_Y + 44.0f, left + contentW - 18.0f, cardY + MODESELECT_BLITZ_Y + 72.0f),
             blitzSelected ? HUST_IVORY : TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    // 4 Duration Pills (90s / 120s / 150s / 180s)
    const float pillW = (contentW - 3.0f * MODESELECT_DUR_GAP) / 4.0f;
    for (int i = 0; i < 4; ++i) {
        const int sec = BLITZ_DURATION_OPTIONS[static_cast<size_t>(i)];
        const bool isDurActive = (sec == durationSec && blitzSelected);
        const bool isDurSelected = (sec == durationSec);
        const float px = left + static_cast<float>(i) * (pillW + MODESELECT_DUR_GAP);
        const float py = cardY + MODESELECT_DUR_Y;

        drawGradientRoundedPanel(rt, px, py, pillW, MODESELECT_DUR_H, 8.0f,
                                 isDurActive ? Color{0xB8, 0x16, 0x26, 255} : BTN_IDLE_TOP,
                                 isDurActive ? Color{0x74, 0x0B, 0x16, 255} : BTN_IDLE_BOT,
                                 isDurActive ? HUST_GOLD : (isDurSelected ? Color{0xF3, 0xC1, 0x08, 120} : BTN_IDLE_BORDER),
                                 isDurActive ? 2.1f : 1.2f);
        drawText(rt, fmtHeader_, std::to_wstring(sec) + L"s",
                 D2D1::RectF(px, py, px + pillW, py + MODESELECT_DUR_H),
                 isDurActive ? HUST_GOLD : (isDurSelected ? TEXT_PRIMARY : TEXT_SECONDARY),
                 DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    // Start & Back buttons
    const std::wstring startLabel = (selectedMode == GameMode::Blitz)
        ? (L"▶  BẮT ĐẦU BLITZ (" + std::to_wstring(durationSec) + L"s)")
        : L"▶  BẮT ĐẦU CỔ ĐIỂN";
    drawHustButton(rt, fmtMenuBtn_, left, cardY + MODESELECT_START_Y, contentW, MODESELECT_START_H,
                   startLabel, focusedRow == 3 || (focusedRow != 4));
    drawHustButton(rt, fmtHeader_, left, cardY + MODESELECT_BACK_Y, contentW, MODESELECT_BACK_H,
                   L"←  QUAY LẠI MENU", focusedRow == 4);

    // Current mode top score footer note
    std::wstring bestNote = L"Kỷ lục " + std::wstring(selectedMode == GameMode::Blitz ? L"Blitz: " : L"Cổ điển: ") +
                            formatScoreSixDigits(engine.getScoreManager().getHighScoreForMode(selectedMode)) +
                            L"  •  ←→ đổi giây  •  Esc quay lại";
    drawText(rt, fmtFooter_, bestNote,
             D2D1::RectF(cardX + 16.0f, cardY + cardH - 42.0f, cardX + cardW - 16.0f, cardY + cardH - 12.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

void D2DRenderer::drawPauseOverlay(ID2D1RenderTarget* rt, GameEngine& /*engine*/, int selectedIndex) {
    using namespace theme;
    ID2D1SolidColorBrush* dimBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(0.08f, 0.01f, 0.03f, 0.78f), &dimBrush))) {
        rt->FillRectangle(D2D1::RectF(14.0f, 72.0f, VIRTUAL_WIDTH - 14.0f, VIRTUAL_HEIGHT - 12.0f), dimBrush);
        SafeRelease(dimBrush);
    }

    const float cardW = PAUSE_CARD_W;
    const float cardH = PAUSE_CARD_H;
    const float cardX = PAUSE_CARD_X;
    const float cardY = PAUSE_CARD_Y;

    drawRoundedPanel(rt, cardX - 3.0f, cardY - 3.0f, cardW + 6.0f, cardH + 6.0f, 16.0f,
                     Color{0x12, 0x02, 0x05, 190}, HUST_RED, 2.4f);
    drawGradientRoundedPanel(rt, cardX, cardY, cardW, cardH, 14.0f,
                             BG_CARD_TOP, BG_CARD_BOT, HUST_GOLD, 2.2f);

    drawGradientRoundedPanel(rt, cardX + 3.0f, cardY + 3.0f, cardW - 6.0f, 106.0f, 11.0f,
                             Color{0x6E, 0x0C, 0x1A, 230}, Color{0x32, 0x06, 0x0E, 230},
                             Color{0, 0, 0, 0}, 0.0f);

    drawHustEmblem(rt, cardX + 34.0f, cardY + 22.0f, 42.0f, 63.0f, true, 1.0f);
    drawText(rt, fmtBrandSub_, L"ĐẠI HỌC BÁCH KHOA HÀ NỘI • HUST",
             D2D1::RectF(cardX + 90.0f, cardY + 22.0f, cardX + cardW - 24.0f, cardY + 44.0f),
             HUST_GOLD_LIGHT, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtBanner_, L"TẠM DỪNG (PAUSED)",
             D2D1::RectF(cardX + 90.0f, cardY + 44.0f, cardX + cardW - 24.0f, cardY + 88.0f),
             HUST_GOLD, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    const std::wstring items[3] = {
        L"▶  TIẾP TỤC CHƠI (P)",
        L"↻  CHƠI LẠI TỪ ĐẦU",
        L"⌂  VỀ MENU CHÍNH"
    };

    for (int i = 0; i < 3; ++i) {
        const bool active = (i == selectedIndex);
        const float btnY = cardY + PAUSE_BTN_FIRST_Y + static_cast<float>(i) * PAUSE_BTN_STEP_Y;
        drawHustButton(rt, fmtMenuBtn_,
                       cardX + PAUSE_BTN_MARGIN_X, btnY,
                       cardW - 2.0f * PAUSE_BTN_MARGIN_X, PAUSE_BTN_H,
                       items[i], active);
    }

    drawText(rt, fmtFooter_, L"Nhấn P hoặc Esc để tiếp tục nhanh",
             D2D1::RectF(cardX + 16.0f, cardY + cardH - 42.0f, cardX + cardW - 16.0f, cardY + cardH - 12.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

void D2DRenderer::drawHighScoresOverlay(ID2D1RenderTarget* rt, GameEngine& engine, GameMode activeTab) {
    using namespace theme;
    ID2D1SolidColorBrush* dimBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(0.08f, 0.01f, 0.03f, 0.86f), &dimBrush))) {
        rt->FillRectangle(D2D1::RectF(14.0f, 72.0f, VIRTUAL_WIDTH - 14.0f, VIRTUAL_HEIGHT - 12.0f), dimBrush);
        SafeRelease(dimBrush);
    }

    const float cardW = HIGHSCORE_CARD_W;
    const float cardH = HIGHSCORE_CARD_H;
    const float cardX = HIGHSCORE_CARD_X;
    const float cardY = HIGHSCORE_CARD_Y;

    drawRoundedPanel(rt, cardX - 3.0f, cardY - 3.0f, cardW + 6.0f, cardH + 6.0f, 18.0f,
                     Color{0x12, 0x02, 0x05, 195}, HUST_RED, 2.5f);
    drawGradientRoundedPanel(rt, cardX, cardY, cardW, cardH, 16.0f,
                             BG_CARD_TOP, BG_CARD_BOT, HUST_GOLD, 2.2f);

    drawGradientRoundedPanel(rt, cardX + 3.0f, cardY + 3.0f, cardW - 6.0f, 96.0f, 13.0f,
                             Color{0x6E, 0x0C, 0x1A, 235}, Color{0x32, 0x06, 0x0E, 235},
                             Color{0, 0, 0, 0}, 0.0f);

    drawHustEmblem(rt, cardX + 32.0f, cardY + 16.0f, 44.0f, 66.0f, true, 1.0f);
    drawText(rt, fmtBanner_, L"BẢNG XẾP HẠNG BÁCH KHOA",
             D2D1::RectF(cardX + 92.0f, cardY + 16.0f, cardX + cardW - 28.0f, cardY + 56.0f),
             HUST_GOLD, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtFooter_, L"Dùng ←/→ hoặc click tab để chuyển giữa Cổ điển và Blitz • data/highscores.json",
             D2D1::RectF(cardX + 92.0f, cardY + 56.0f, cardX + cardW - 28.0f, cardY + 84.0f),
             HUST_IVORY, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    // 2 Mode Tabs: CLASSIC | BLITZ
    const bool showBlitz = (activeTab == GameMode::Blitz);
    const float tabY = cardY + HIGHSCORE_TAB_Y;
    drawHustButton(rt, fmtPanelLabel_, HIGHSCORE_TAB0_X, tabY, HIGHSCORE_TAB_W, HIGHSCORE_TAB_H,
                   L"★  CỔ ĐIỂN", !showBlitz);
    drawHustButton(rt, fmtPanelLabel_, HIGHSCORE_TAB1_X, tabY, HIGHSCORE_TAB_W, HIGHSCORE_TAB_H,
                   L"⚡  BLITZ", showBlitz);

    const auto& list = engine.getScoreManager().getLeaderboardForMode(activeTab);
    const float colRankX = cardX + 28.0f;
    const float colNameX = cardX + 90.0f;
    const float colScoreX = cardX + 292.0f;
    const float colMetaX = cardX + 402.0f;
    const float colLinesX = cardX + 458.0f;
    const float colDateX = cardX + 516.0f;
    const float hdrY = cardY + 154.0f;

    // Crimson table column header pill
    drawRoundedPanel(rt, cardX + 20.0f, hdrY - 3.0f, cardW - 40.0f, 30.0f, 6.0f,
                     Color{0x5A, 0x0A, 0x16, 255}, Color{0xF3, 0xC1, 0x08, 120}, 1.0f);
    drawText(rt, fmtPanelLabel_, L"HẠNG", D2D1::RectF(colRankX, hdrY, colNameX, hdrY + 24.0f), HUST_GOLD, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtPanelLabel_, L"NGƯỜI CHƠI", D2D1::RectF(colNameX, hdrY, colScoreX, hdrY + 24.0f), HUST_GOLD, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtPanelLabel_, L"ĐIỂM SỐ", D2D1::RectF(colScoreX, hdrY, colMetaX - 8.0f, hdrY + 24.0f), HUST_GOLD, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtPanelLabel_, showBlitz ? L"MỐC" : L"LV", D2D1::RectF(colMetaX, hdrY, colLinesX, hdrY + 24.0f), HUST_GOLD, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtPanelLabel_, L"LINES", D2D1::RectF(colLinesX, hdrY, colDateX, hdrY + 24.0f), HUST_GOLD, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtPanelLabel_, L"THỜI GIAN", D2D1::RectF(colDateX, hdrY, cardX + cardW - 22.0f, hdrY + 24.0f), HUST_GOLD, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    if (list.empty()) {
        const std::wstring emptyMsg = showBlitz
            ? L"Chưa có kỷ lục Blitz nào — Hãy thử sức ngay!"
            : L"Chưa có kỷ lục nào — Hãy bắt đầu ván chơi đầu tiên!";
        drawText(rt, fmtMenuBtn_, emptyMsg,
                 D2D1::RectF(cardX + 36.0f, cardY + 250.0f, cardX + cardW - 36.0f, cardY + 300.0f),
                 TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    } else {
        const size_t maxRows = std::min<size_t>(8, list.size());
        for (size_t i = 0; i < maxRows; ++i) {
            const auto& e = list[i];
            const float ry = cardY + 194.0f + static_cast<float>(i) * 37.0f;
            if (i == 0) {
                drawRoundedPanel(rt, cardX + 20.0f, ry - 3.0f, cardW - 40.0f, 32.0f, 6.0f,
                                 Color{0x7A, 0x0E, 0x1D, 165}, Color{0xF3, 0xC1, 0x08, 160}, 1.2f);
            } else if (i % 2 == 1) {
                drawRoundedPanel(rt, cardX + 20.0f, ry - 3.0f, cardW - 40.0f, 32.0f, 6.0f,
                                 Color{0x32, 0x07, 0x10, 140}, Color{0, 0, 0, 0}, 0.0f);
            }
            const Color rowCol = (i == 0) ? HUST_GOLD : TEXT_PRIMARY;
            const std::wstring metaStr = showBlitz
                ? (std::to_wstring(e.durationSeconds) + L"s")
                : formatTwoDigits(e.level);

            drawText(rt, fmtFooter_, L"#" + formatTwoDigits(static_cast<int>(i + 1)),
                     D2D1::RectF(colRankX, ry, colNameX, ry + 26.0f), rowCol, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            drawText(rt, fmtFooter_, utf8ToWide(e.playerName.substr(0, 20)),
                     D2D1::RectF(colNameX, ry, colScoreX - 6.0f, ry + 26.0f), rowCol, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            drawText(rt, fmtFooter_, formatScoreSixDigits(e.score),
                     D2D1::RectF(colScoreX, ry, colMetaX - 8.0f, ry + 26.0f), rowCol, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            drawText(rt, fmtFooter_, metaStr,
                     D2D1::RectF(colMetaX, ry, colLinesX, ry + 26.0f), rowCol, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            drawText(rt, fmtFooter_, std::to_wstring(e.lines),
                     D2D1::RectF(colLinesX, ry, colDateX, ry + 26.0f), rowCol, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            drawText(rt, fmtFooter_, utf8ToWide(e.timestamp),
                     D2D1::RectF(colDateX, ry, cardX + cardW - 20.0f, ry + 26.0f), rowCol, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
    }

    drawText(rt, fmtFooter_, L"Nhấn Enter / Esc hoặc Click ngoài để về Menu  •  ←/→ đổi tab  •  Space chơi ngay",
             D2D1::RectF(cardX + 16.0f, cardY + cardH - 42.0f, cardX + cardW - 16.0f, cardY + cardH - 12.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

void D2DRenderer::drawGameOverOverlay(ID2D1RenderTarget* rt, GameEngine& engine, int selectedIndex) {
    using namespace theme;
    ID2D1SolidColorBrush* dimBrush = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(D2D1::ColorF(0.09f, 0.01f, 0.03f, 0.84f), &dimBrush))) {
        rt->FillRectangle(D2D1::RectF(14.0f, 72.0f, VIRTUAL_WIDTH - 14.0f, VIRTUAL_HEIGHT - 12.0f), dimBrush);
        SafeRelease(dimBrush);
    }

    const float cardW = GAMEOVER_CARD_W;
    const float cardH = GAMEOVER_CARD_H;
    const float cardX = GAMEOVER_CARD_X;
    const float cardY = GAMEOVER_CARD_Y;

    drawRoundedPanel(rt, cardX - 3.0f, cardY - 3.0f, cardW + 6.0f, cardH + 6.0f, 18.0f,
                     Color{0x12, 0x02, 0x05, 195}, HUST_RED_BRIGHT, 2.6f);
    drawGradientRoundedPanel(rt, cardX, cardY, cardW, cardH, 16.0f,
                             BG_CARD_TOP, BG_CARD_BOT, HUST_GOLD, 2.2f);

    drawGradientRoundedPanel(rt, cardX + 3.0f, cardY + 3.0f, cardW - 6.0f, 102.0f, 13.0f,
                             Color{0x7A, 0x0B, 0x1A, 235}, Color{0x36, 0x05, 0x0E, 235},
                             Color{0, 0, 0, 0}, 0.0f);

    drawHustEmblem(rt, cardX + 34.0f, cardY + 20.0f, 42.0f, 63.0f, true, 1.0f);
    const bool isTimeUp = (engine.getLastEndReason() == GameEndReason::TimeUp);
    const bool isBlitz = (engine.getGameMode() == GameMode::Blitz);
    const std::wstring headerSub = isTimeUp
        ? L"HOÀN THÀNH LƯỢT CHƠI BLITZ • HẾT GIỜ"
        : L"ĐẠI HỌC BÁCH KHOA HÀ NỘI • KẾT QUẢ LƯỢT CHƠI";
    const std::wstring headerTitle = isTimeUp ? L"HẾT GIỜ! (BLITZ)" : L"GAME OVER";
    drawText(rt, fmtBrandSub_, headerSub,
             D2D1::RectF(cardX + 90.0f, cardY + 20.0f, cardX + cardW - 22.0f, cardY + 42.0f),
             HUST_GOLD_LIGHT, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    drawText(rt, fmtBanner_, headerTitle,
             D2D1::RectF(cardX + 90.0f, cardY + 42.0f, cardX + cardW - 22.0f, cardY + 84.0f),
             HUST_GOLD, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    const auto& sm = engine.getScoreManager();
    std::wstring summary = isBlitz
        ? (L"Blitz " + std::to_wstring(engine.getSelectedBlitzDuration()) + L"s  |  Điểm: " +
           formatScoreSixDigits(sm.getScore()) + L"  |  ×" + std::to_wstring(sm.getMaxBlitzMultiplier()) +
           L"  |  Lines: " + std::to_wstring(sm.getLinesCleared()))
        : (L"Điểm đạt được: " + formatScoreSixDigits(sm.getScore()) +
           L"   |   Level: " + formatTwoDigits(sm.getCurrentLevel()) +
           L"   |   Lines: " + std::to_wstring(sm.getLinesCleared()));
    drawRoundedPanel(rt, cardX + 26.0f, cardY + 114.0f, cardW - 52.0f, 34.0f, 7.0f,
                     Color{0x42, 0x07, 0x12, 240}, Color{0xF3, 0xC1, 0x08, 130}, 1.1f);
    drawText(rt, fmtFooter_, summary,
             D2D1::RectF(cardX + 30.0f, cardY + 114.0f, cardX + cardW - 30.0f, cardY + 148.0f),
             HUST_GOLD, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    const std::wstring items[3] = {
        L"↻  CHƠI LẠI NGAY (R / Enter)",
        L"★  XEM BẢNG XẾP HẠNG",
        L"⌂  VỀ MENU CHÍNH"
    };

    for (int i = 0; i < 3; ++i) {
        const bool active = (i == selectedIndex);
        const float btnY = cardY + GAMEOVER_BTN_FIRST_Y + static_cast<float>(i) * GAMEOVER_BTN_STEP_Y;
        drawHustButton(rt, fmtMenuBtn_,
                       cardX + GAMEOVER_BTN_MARGIN_X, btnY,
                       cardW - 2.0f * GAMEOVER_BTN_MARGIN_X, GAMEOVER_BTN_H,
                       items[i], active);
    }

    drawText(rt, fmtFooter_, L"Điểm cao đã được tự động lưu vào data/highscores.json",
             D2D1::RectF(cardX + 16.0f, cardY + cardH - 42.0f, cardX + cardW - 16.0f, cardY + cardH - 14.0f),
             TEXT_SECONDARY, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

void D2DRenderer::drawScene(ID2D1RenderTarget* rt, GameEngine& engine, float width, float height) {
    using namespace theme;
    rt->Clear(toD2DColor(BG_CANVAS));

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
    } else if (sid == StateId::ModeSelect) {
        const auto* mss = dynamic_cast<const ModeSelectState*>(engine.getCurrentState());
        drawModeSelectOverlay(rt, engine,
                              mss ? mss->getSelectedMode() : engine.getGameMode(),
                              mss ? mss->getSelectedDurationSeconds() : engine.getSelectedBlitzDuration(),
                              mss ? mss->getFocusedRow() : 0);
    } else if (sid == StateId::Paused) {
        const auto* ps = dynamic_cast<const PauseState*>(engine.getCurrentState());
        drawPauseOverlay(rt, engine, ps ? ps->getSelectedIndex() : 0);
    } else if (sid == StateId::HighScores) {
        const auto* hs = dynamic_cast<const HighScoreState*>(engine.getCurrentState());
        drawHighScoresOverlay(rt, engine, hs ? hs->getActiveTab() : GameMode::Classic);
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

void drawPowerUpBadge(ID2D1RenderTarget* rt, IDWriteTextFormat* fmt,
                      float x, float y, float size, PowerUpType pu) {
    if (pu == PowerUpType::None) return;
    Color fillCol{0xCE, 0x16, 0x28, 255};
    Color ringCol{0xFF, 0xDF, 0x73, 255};
    std::wstring glyph = L"";
    if (pu == PowerUpType::Magnet) {
        fillCol = Color{0xD8, 0x1B, 0x60, 255}; // Hot crimson-magenta magnet
        ringCol = Color{0xFF, 0xD6, 0xE0, 255};
        glyph = L"M";
    } else if (pu == PowerUpType::TimeShift) {
        fillCol = Color{0x00, 0x89, 0x7B, 255}; // Deep cyan-teal hourglass
        ringCol = Color{0x64, 0xFF, 0xDA, 255};
        glyph = L"+5";
    } else if (pu == PowerUpType::Super7) {
        fillCol = Color{0x8E, 0x24, 0xAA, 255}; // Royal iridescent violet Super 7
        ringCol = Color{0xF3, 0xC1, 0x08, 255};
        glyph = L"7";
    }
    const float pad = 1.5f;
    D2D1_ROUNDED_RECT outer = D2D1::RoundedRect(
        D2D1::RectF(x + pad, y + pad, x + size - pad, y + size - pad), 4.0f, 4.0f
    );
    ID2D1SolidColorBrush* fb = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(fillCol, 0.96f), &fb))) {
        rt->FillRoundedRectangle(outer, fb);
        SafeRelease(fb);
    }
    ID2D1SolidColorBrush* rb = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(toD2DColor(ringCol, 0.98f), &rb))) {
        rt->DrawRoundedRectangle(outer, rb, 2.0f);
        SafeRelease(rb);
    }
    drawText(rt, fmt, glyph, D2D1::RectF(x, y, x + size, y + size),
             Color{0xFF, 0xFF, 0xFF, 255},
             DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

} // namespace tetris
