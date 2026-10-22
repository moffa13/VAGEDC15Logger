
#include "GUI/MainWindow.h"
#include "GUI/WindowBase.h"
#include <windows.h>

#include <Dbt.h>

MainWindow* mainwnd;
HWND hInterfaceCombo;


LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT uMsg,
    WPARAM wParam,
    LPARAM lParam)
{
    switch (uMsg){
        case WM_CREATE:
            mainwnd->onCreate(hwnd, uMsg, wParam, lParam);
            break;
        case WM_COMMAND:
            {
                WidgetAction* info = mainwnd->findByIDC(LOWORD(wParam));
                if (info != nullptr) {
                    if (info->requestedAction == HIWORD(wParam)) {
                        info->action();
                    }
                }
            }
            break;
        case WM_DEVICECHANGE:
    
            if (wParam == DBT_DEVICEARRIVAL)
            {
                mainwnd->refreshInterfaces();
                return TRUE;
            }

            if (wParam == DBT_DEVICEREMOVECOMPLETE)
            {
                mainwnd->refreshInterfaces();
                return TRUE;
            }

            break;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE,
    LPSTR,
    int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"VAGEDC15Logger";

    WNDCLASS wc{};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    RegisterClass(&wc);

    MainWindow w{ "VAGEDC15Logger" };
    mainwnd = &w;

    mainwnd->create(CLASS_NAME, hInstance, nCmdShow);

    MSG msg{};

    while (GetMessage(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return static_cast<int>(msg.wParam);
}