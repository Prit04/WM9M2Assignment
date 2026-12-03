#pragma once
#include "Math.h"
#include "Window.h"

class Camera
{
public:
    Vec3 position = Vec3(0.0f, 1.7f, -10.0f);   
    float yaw = 0.0f;           
    float pitch = 0.0f;        
    float speed = 5.0f;         
    float sensitivity = 0.002f;  
    bool firstFrame = true;     

    void init()
    {
        ShowCursor(FALSE);      
    }
 
    Vec3 forward() const
    {
        return Vec3(cosf(pitch) * sinf(yaw), sinf(pitch), cosf(pitch) * cosf(yaw));
    }

    Vec3 flatForward() const
    {
        return Vec3(sinf(yaw), 0.0f, cosf(yaw));
    }

    Vec3 right() const
    {
        return Vec3(0.0f, 1.0f, 0.0f).Cross(flatForward()).normalize();
    }

    void update(Window& win, float dt)
    {

        if (GetForegroundWindow() == win.hwnd)
        {

            RECT rc;
            GetClientRect(win.hwnd, &rc);
            POINT centre = { (rc.right - rc.left) / 2, (rc.bottom - rc.top) / 2 };
            ClientToScreen(win.hwnd, &centre);

            POINT cursor;
            GetCursorPos(&cursor);
            int dx = cursor.x - centre.x;
            int dy = cursor.y - centre.y;

            SetCursorPos(centre.x, centre.y);   

            if (firstFrame)
            {
                firstFrame = false;            
            }
            else
            {
                yaw += dx * sensitivity;
                pitch -= dy * sensitivity;     

                const float limit = 1.55f;
                if (pitch > limit) pitch = limit;
                if (pitch < -limit) pitch = -limit;
            }
        }
        else
        {
            firstFrame = true;  
        }

        float moveSpeed = speed;
        if (win.keys[VK_SHIFT]) moveSpeed *= 2.0f;   

        Vec3 flat = flatForward();
        Vec3 r = right();
        if (win.keys['W']) position += flat * (moveSpeed * dt);
        if (win.keys['S']) position -= flat * (moveSpeed * dt);
        if (win.keys['D']) position += r * (moveSpeed * dt);
        if (win.keys['A']) position -= r * (moveSpeed * dt);
    }

    Matrix getView() const
    {
        return Matrix::LookAt(position, position + forward(), Vec3(0.0f, 1.0f, 0.0f));
    }
};