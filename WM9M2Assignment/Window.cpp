#include "Window.h"

#define WINDOW_GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#define WINDOW_GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))

Window* window;  

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        exit(0);
        return 0;
    case WM_CLOSE:
        PostQuitMessage(0);
        exit(0);
        return 0;
    case WM_KEYDOWN:
        window->keys[(unsigned int)wParam] = true;
        return 0;
    case WM_KEYUP:
        window->keys[(unsigned int)wParam] = false;
        return 0;
    case WM_LBUTTONDOWN:
        window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
        window->mouseButtons[0] = true;
        return 0;
    case WM_LBUTTONUP:
        window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
        window->mouseButtons[0] = false;
        return 0;
    case WM_MOUSEMOVE:
        window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
        return 0;
    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
}

void Window::create(int window_width, int window_height, const std::string& window_name,
    int window_x, int window_y)
{
    window = this; 

    WNDCLASSEX wc = {};
    hinstance = GetModuleHandle(NULL);
    name = window_name;
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hinstance;
    wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);
    wc.hIconSm = wc.hIcon;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    std::wstring wname = std::wstring(name.begin(), name.end());
    wc.lpszClassName = wname.c_str();
    wc.cbSize = sizeof(WNDCLASSEX);
    RegisterClassEx(&wc);

    width = window_width;
    height = window_height;
    DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    RECT rect = { 0, 0, width, height };
    AdjustWindowRect(&rect, style, FALSE);
    int fullWidth = rect.right - rect.left;
    int fullHeight = rect.bottom - rect.top;

    hwnd = CreateWindowEx(WS_EX_APPWINDOW, wname.c_str(), wname.c_str(), style,
        window_x, window_y, fullWidth, fullHeight, NULL, NULL, hinstance, this);
}

void Window::processMessages()
{
    MSG msg;
    ZeroMemory(&msg, sizeof(MSG));
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}