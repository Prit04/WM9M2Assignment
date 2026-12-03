#pragma once
#include <Windows.h>
#include <string>

class Window
{
public:
    HWND hwnd;
    HINSTANCE hinstance;
    std::string name;
    int width, height;

    bool keys[256] = {};
    int mousex = 0;
    int mousey = 0;
    bool mouseButtons[3] = {};

    void create(int window_width, int window_height, const std::string& window_name,
        int window_x = 0, int window_y = 0);
    void processMessages();
    void updateMouse(int x, int y) { 
        mousex = x; mousey = y; 
    }
};