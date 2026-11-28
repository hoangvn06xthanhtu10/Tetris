#include "core/GameEngine.h"

#include <windows.h>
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
            return TRUE;
        }
        case WM_SIZE: {
            if (engine) {
                engine->getRenderer().onResize(LOWORD(lParam), HIWORD(lParam));
            }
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

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = TetrisWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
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
        L"Game Tetris OOP - Nhóm 81 (Tetris Guideline • SRS • 7-Bag)",
        style,
        posX, posY, winW, winH,
        nullptr, nullptr, hInst, this
    );
    if (!hwnd) {
        return false;
    }
    hwnd_ = hwnd;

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
    scoreMgr_.resetSession();
    board_.reset();
    heldActions_.fill(false);
    pressedQueue_.clear();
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
