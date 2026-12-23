#include "core/GameEngine.h"

#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <algorithm>

#include "managers/DataPaths.h"
#include "states/MenuState.h"
#include "ui/Theme.h"

namespace tetris {

namespace {

LRESULT CALLBACK TetrisWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    GameEngine* engine = reinterpret_cast<GameEngine*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
        case WM_NCCREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        }
        case WM_SIZE: {
            if (engine) {
                engine->getRenderer().onResize(LOWORD(lParam), HIWORD(lParam));
            }
            return 0;
        }
        case WM_LBUTTONDOWN: {
            if (!engine) return 0;
            RECT client{};
            if (!GetClientRect(hwnd, &client)) return 0;
            const float width = static_cast<float>(client.right - client.left);
            const float height = static_cast<float>(client.bottom - client.top);
            if (width <= 0.0f || height <= 0.0f) return 0;
            const float scale = std::min(width / theme::VIRTUAL_WIDTH, height / theme::VIRTUAL_HEIGHT);
            const float offsetX = (width - theme::VIRTUAL_WIDTH * scale) * 0.5f;
            const float offsetY = (height - theme::VIRTUAL_HEIGHT * scale) * 0.5f;
            const float x = (static_cast<float>(GET_X_LPARAM(lParam)) - offsetX) / scale;
            const float y = (static_cast<float>(GET_Y_LPARAM(lParam)) - offsetY) / scale;
            engine->pushMouseClick(x, y);
            return 0;
        }
        case WM_KEYDOWN: {
            if (!engine) return 0;
            const bool isRepeat = ((lParam & (1LL << 30)) != 0);
            switch (wParam) {
                case VK_LEFT:
                case 'A':
                    engine->setActionHeld(KeyAction::MoveLeft, true);
                    if (!isRepeat) {
                        engine->pushKeyPress(KeyAction::MoveLeft);
                    }
                    break;
                case VK_RIGHT:
                case 'D':
                    engine->setActionHeld(KeyAction::MoveRight, true);
                    if (!isRepeat) {
                        engine->pushKeyPress(KeyAction::MoveRight);
                    }
                    break;
                case VK_DOWN:
                case 'S':
                    engine->setActionHeld(KeyAction::SoftDrop, true);
                    if (!isRepeat) {
                        engine->pushKeyPress(KeyAction::MenuDown);
                        engine->pushKeyPress(KeyAction::SoftDrop);
                    }
                    break;
                case VK_UP:
                    if (!isRepeat) {
                        engine->pushKeyPress(KeyAction::MenuUp);
                        engine->pushKeyPress(KeyAction::RotateCW);
                    }
                    break;
                case 'X':
                    if (!isRepeat) engine->pushKeyPress(KeyAction::RotateCW);
                    break;
                case 'Z':
                case VK_CONTROL:
                    if (!isRepeat) engine->pushKeyPress(KeyAction::RotateCCW);
                    break;
                case VK_SPACE:
                    if (!isRepeat) engine->pushKeyPress(KeyAction::HardDrop);
                    break;
                case 'C':
                case VK_SHIFT:
                    if (!isRepeat) engine->pushKeyPress(KeyAction::Hold);
                    break;
                case 'P':
                    if (!isRepeat) engine->pushKeyPress(KeyAction::Pause);
                    break;
                case 'M':
                    if (!isRepeat) engine->pushKeyPress(KeyAction::Mute);
                    break;
                case 'R':
                    if (!isRepeat) engine->pushKeyPress(KeyAction::Restart);
                    break;
                case 'H':
                    if (!isRepeat) engine->pushKeyPress(KeyAction::ViewHighScores);
                    break;
                case VK_RETURN:
                    if (!isRepeat) engine->pushKeyPress(KeyAction::Confirm);
                    break;
                case VK_ESCAPE:
                    if (!isRepeat) engine->pushKeyPress(KeyAction::Back);
                    break;
                default:
                    break;
            }
            return 0;
        }
        case WM_KEYUP: {
            if (!engine) return 0;
            switch (wParam) {
                case VK_LEFT:
                case 'A':
                    engine->setActionHeld(KeyAction::MoveLeft, false);
                    break;
                case VK_RIGHT:
                case 'D':
                    engine->setActionHeld(KeyAction::MoveRight, false);
                    break;
                case VK_DOWN:
                case 'S':
                    engine->setActionHeld(KeyAction::SoftDrop, false);
                    break;
                default:
                    break;
            }
            return 0;
        }
        case WM_KILLFOCUS: {
            if (engine) {
                engine->setActionHeld(KeyAction::MoveLeft, false);
                engine->setActionHeld(KeyAction::MoveRight, false);
                engine->setActionHeld(KeyAction::SoftDrop, false);
            }
            return 0;
        }
        case WM_DESTROY: {
            if (engine) {
                engine->requestQuit();
            }
            PostQuitMessage(0);
            return 0;
        }
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

} // namespace

GameEngine::GameEngine()
    : scoreMgr_(),
      soundMgr_(),
      board_(&scoreMgr_, &soundMgr_),
      renderer_() {
    DataPaths::ensureDirectoriesExist();
    currentState_ = std::make_unique<MenuState>();
}

GameEngine::~GameEngine() {
    renderer_.shutdown();
    soundMgr_.shutdown();
    if (hwnd_) {
        DestroyWindow(static_cast<HWND>(hwnd_));
        hwnd_ = nullptr;
    }
}

bool GameEngine::initializeWindowMode(void* hInstance, int nCmdShow) {
    HINSTANCE hInst = static_cast<HINSTANCE>(hInstance);
    const wchar_t* className = L"TetrisOOPWindowClass";

    HICON hustIconBig = LoadIconW(hInst, MAKEINTRESOURCEW(101));
    HICON hustIconSmall = static_cast<HICON>(LoadImageW(hInst, MAKEINTRESOURCEW(101), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));
    const auto icoPath = DataPaths::getHustIconFile();
    if (!hustIconBig && std::filesystem::exists(icoPath)) {
        hustIconBig = static_cast<HICON>(LoadImageW(nullptr, icoPath.wstring().c_str(), IMAGE_ICON, 32, 32, LR_LOADFROMFILE));
    }
    if (!hustIconSmall && std::filesystem::exists(icoPath)) {
        hustIconSmall = static_cast<HICON>(LoadImageW(nullptr, icoPath.wstring().c_str(), IMAGE_ICON, 16, 16, LR_LOADFROMFILE));
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = TetrisWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = hustIconBig ? hustIconBig : LoadIcon(nullptr, IDI_APPLICATION);
    wc.hIconSm = hustIconSmall ? hustIconSmall : wc.hIcon;
    wc.lpszClassName = className;
    RegisterClassExW(&wc);

    RECT winRect{0, 0, theme::VIRTUAL_WIDTH, theme::VIRTUAL_HEIGHT};
    DWORD style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRect(&winRect, style, FALSE);

    const int winW = winRect.right - winRect.left;
    const int winH = winRect.bottom - winRect.top;
    const int screenW = GetSystemMetrics(SM_CXSCREEN);
    const int screenH = GetSystemMetrics(SM_CYSCREEN);
    const int posX = std::max(0, (screenW - winW) / 2);
    const int posY = std::max(0, (screenH - winH) / 2);

    HWND hwnd = CreateWindowExW(
        0,
        className,
        L"Game Tetris OOP - Đại học Bách Khoa Hà Nội (HUST • Nhóm 81)",
        style,
        posX, posY, winW, winH,
        nullptr, nullptr, hInst, this
    );
    if (!hwnd) {
        return false;
    }
    hwnd_ = hwnd;

    // Apply HUST Crimson Title Bar & Warm Ivory Caption Text on Windows 11+ (graceful no-op on older Windows)
    if (HMODULE dwmMod = LoadLibraryW(L"dwmapi.dll")) {
        using DwmSetAttrFn = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
        auto fnSetAttr = reinterpret_cast<DwmSetAttrFn>(GetProcAddress(dwmMod, "DwmSetWindowAttribute"));
        if (fnSetAttr) {
            constexpr DWORD kDwmwaCaptionColor = 35;
            constexpr DWORD kDwmwaTextColor = 36;
            constexpr DWORD kDwmwaBorderColor = 34;
            const COLORREF captionCrimson = RGB(0x4E, 0x08, 0x13);
            const COLORREF textIvory = RGB(0xFF, 0xDF, 0x73);
            const COLORREF borderGold = RGB(0xCE, 0x16, 0x28);
            fnSetAttr(hwnd, kDwmwaCaptionColor, &captionCrimson, sizeof(captionCrimson));
            fnSetAttr(hwnd, kDwmwaTextColor, &textIvory, sizeof(textIvory));
            fnSetAttr(hwnd, kDwmwaBorderColor, &borderGold, sizeof(borderGold));
        }
        FreeLibrary(dwmMod);
    }

    if (!renderer_.initialize(hwnd_)) {
        return false;
    }

    soundMgr_.initialize(true);
    soundMgr_.setSFXEnabled(scoreMgr_.getConfig().sfxEnabled);
    soundMgr_.setBGMEnabled(scoreMgr_.getConfig().bgmEnabled);
    soundMgr_.setMasterVolume(scoreMgr_.getConfig().masterVolume);
    soundMgr_.updateBGM();

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    running_ = true;
    return true;
}

bool GameEngine::initializeHeadless(bool initRendererForScreenshots) {
    DataPaths::ensureDirectoriesExist();
    soundMgr_.initialize(false);
    if (initRendererForScreenshots) {
        if (!renderer_.initialize(nullptr)) {
            return false;
        }
    }
    running_ = true;
    return true;
}

void GameEngine::run() {
    timeBeginPeriod(1);
    LARGE_INTEGER freq{};
    LARGE_INTEGER prev{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prev);

    constexpr double TARGET_DT = 1.0 / 60.0;
    double fpsTimer = 0.0;
    int frameCounter = 0;

    MSG msg{};
    while (running_) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                running_ = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!running_) break;

        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        double elapsed = static_cast<double>(now.QuadPart - prev.QuadPart) / static_cast<double>(freq.QuadPart);

        if (elapsed < TARGET_DT) {
            double remainMs = (TARGET_DT - elapsed) * 1000.0;
            if (remainMs > 1.5) {
                Sleep(static_cast<DWORD>(remainMs - 1.0));
            }
            continue;
        }

        prev = now;
        const float dt = static_cast<float>(std::min(elapsed, 0.05));

        fpsTimer += elapsed;
        ++frameCounter;
        if (fpsTimer >= 0.5) {
            currentFps_ = static_cast<float>(frameCounter / fpsTimer);
            fpsTimer = 0.0;
            frameCounter = 0;
        }

        processInput();
        update(dt);
        render();
        retiredState_.reset();
    }
    timeEndPeriod(1);
}

void GameEngine::processInput() {
    if (currentState_) {
        if (mouseClickPending_) {
            currentState_->handleMouseClick(*this, mouseClickX_, mouseClickY_);
            mouseClickPending_ = false;
        }
    }
    if (currentState_) {
        currentState_->handleInput(*this);
    }
    pressedQueue_.clear();
    retiredState_.reset();
}

void GameEngine::update(float dt) {
    if (currentState_) {
        currentState_->update(*this, dt);
    }
    retiredState_.reset();
}

void GameEngine::render() {
    if (currentState_) {
        currentState_->render(*this);
    }
}

void GameEngine::stepFrame(float dt) {
    processInput();
    update(dt);
}

void GameEngine::changeState(std::unique_ptr<GameState> newState) {
    if (!newState) return;
    retiredState_ = std::move(currentState_);
    currentState_ = std::move(newState);
    pressedQueue_.clear();
}

StateId GameEngine::getCurrentStateId() const {
    return currentState_ ? currentState_->getStateId() : StateId::Menu;
}

void GameEngine::startNewGame() {
    startNewGame(gameMode_, selectedBlitzDurationSec_, false);
}

void GameEngine::startNewGame(GameMode mode, int blitzDurationSec, bool withCountdown) {
    gameMode_ = mode;
    setSelectedBlitzDuration(blitzDurationSec);
    lastEndReason_ = GameEndReason::None;
    blitzMaxDurationSec_ = static_cast<float>(selectedBlitzDurationSec_);
    blitzRemainingSec_ = (mode == GameMode::Blitz) ? blitzMaxDurationSec_ : 0.0f;
    blitzStartCountdownSec_ = (mode == GameMode::Blitz && withCountdown) ? 3.0f : 0.0f;
    scoreMgr_.resetSession(gameMode_, selectedBlitzDurationSec_);
    board_.setBlitzMode(mode == GameMode::Blitz);
    board_.reset();
    heldActions_.fill(false);
    pressedQueue_.clear();
}

void GameEngine::addBlitzBonusTime(float seconds) {
    if (gameMode_ != GameMode::Blitz || seconds <= 0.0f) return;
    blitzRemainingSec_ += seconds;
    if (blitzRemainingSec_ > blitzMaxDurationSec_) {
        blitzMaxDurationSec_ = blitzRemainingSec_;
    }
}

void GameEngine::updateBlitzStartCountdown(float dt) {
    if (blitzStartCountdownSec_ <= 0.0f || dt <= 0.0f) return;
    const int prevBeat = static_cast<int>(std::ceil(blitzStartCountdownSec_));
    blitzStartCountdownSec_ = std::max(0.0f, blitzStartCountdownSec_ - dt);
    const int newBeat = static_cast<int>(std::ceil(blitzStartCountdownSec_));
    if (newBeat < prevBeat) {
        soundMgr_.playSFX(newBeat <= 0 ? SoundEvent::LevelUp : SoundEvent::MenuSelect);
    }
}

void GameEngine::setSelectedBlitzDuration(int seconds) {
    for (int option : BLITZ_DURATION_OPTIONS) {
        if (option == seconds) {
            selectedBlitzDurationSec_ = seconds;
            return;
        }
    }
    selectedBlitzDurationSec_ = DEFAULT_BLITZ_DURATION_SECONDS;
}

void GameEngine::updateBlitzTimer(float dt) {
    if (gameMode_ != GameMode::Blitz || dt <= 0.0f) return;
    if (blitzRemainingSec_ > 0.0f) {
        blitzRemainingSec_ = std::max(0.0f, blitzRemainingSec_ - dt);
        if (blitzRemainingSec_ <= 0.0f) {
            lastEndReason_ = GameEndReason::TimeUp;
            soundMgr_.playSFX(SoundEvent::LevelUp);
        }
    }
}

void GameEngine::pushKeyPress(KeyAction action) {
    pressedQueue_.push_back(action);
}

bool GameEngine::consumeKeyPress(KeyAction action) {
    auto it = std::find(pressedQueue_.begin(), pressedQueue_.end(), action);
    if (it != pressedQueue_.end()) {
        pressedQueue_.erase(it);
        return true;
    }
    return false;
}

void GameEngine::setActionHeld(KeyAction action, bool held) {
    const size_t idx = static_cast<size_t>(action);
    if (idx < heldActions_.size()) {
        heldActions_[idx] = held;
    }
}

bool GameEngine::isActionHeld(KeyAction action) const {
    const size_t idx = static_cast<size_t>(action);
    return (idx < heldActions_.size()) ? heldActions_[idx] : false;
}

bool GameEngine::exportScreenshot(const std::filesystem::path& pngPath) {
    return renderer_.renderToPNG(*this, pngPath);
}

} // namespace tetris
