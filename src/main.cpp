#include <windows.h>
#include "core/GameEngine.h"

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE /*hPrevInstance*/, PWSTR /*pCmdLine*/, int nCmdShow) {
    SetProcessDPIAware();

    tetris::GameEngine engine;
    if (!engine.initializeWindowMode(hInstance, nCmdShow)) {
        MessageBoxW(nullptr, L"Không thể khởi tạo Direct2D hoặc cửa sổ trò chơi Tetris OOP.", L"Lỗi khởi tạo", MB_ICONERROR);
        return 1;
    }
    engine.run();
    return 0;
}
