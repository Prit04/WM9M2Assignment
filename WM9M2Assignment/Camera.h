// ============================================================================
// Camera.h - first-person camera (mouse look + WASD movement)
// The view direction is stored as two angles:
//   yaw   = turning left/right around the vertical axis
//   pitch = looking up/down (clamped so you can't flip over)
// The mouse is re-centred every frame, and the distance it moved since
// the last frame turns the camera.
// ============================================================================
#pragma once
#include "Math.h"
#include "Window.h"

class Camera
{
public:
    Vec3 position = Vec3(0.0f, 1.7f, -10.0f);   // eye position (1.7 m = standing eye height)
    float yaw = 0.0f;              // radians, 0 = looking along +z
    float pitch = 0.0f;            // radians, positive = looking up
    float speed = 5.0f;            // walking speed (m/s); Shift doubles it
    float sensitivity = 0.002f;    // radians per pixel of mouse movement
    bool firstFrame = true;        // ignore the first mouse reading (avoids a jump)

    void init()
    {
        ShowCursor(FALSE);   // hide the mouse pointer while playing
    }

    // Full view direction (includes looking up/down): used for the view matrix and shooting
    Vec3 forward() const
    {
        return Vec3(cosf(pitch) * sinf(yaw), sinf(pitch), cosf(pitch) * cosf(yaw));
    }

    // Forward along the ground (ignores pitch), so looking up or down doesn't change walking speed
    Vec3 flatForward() const
    {
        return Vec3(sinf(yaw), 0.0f, cosf(yaw));
    }

    // Sideways direction: perpendicular to "up" and to flat forward
    Vec3 right() const
    {
        return Vec3(0.0f, 1.0f, 0.0f).Cross(flatForward()).normalize();
    }

    void update(Window& win, float dt)
    {
        // ---- Mouse look (only while the game window has focus) ----
        if (GetForegroundWindow() == win.hwnd)
        {
            // Centre of the window, in screen coordinates
            RECT rc;
            GetClientRect(win.hwnd, &rc);
            POINT centre = { (rc.right - rc.left) / 2, (rc.bottom - rc.top) / 2 };
            ClientToScreen(win.hwnd, &centre);

            // How far the mouse moved since we last put it back in the centre
            POINT cursor;
            GetCursorPos(&cursor);
            int dx = cursor.x - centre.x;
            int dy = cursor.y - centre.y;

            SetCursorPos(centre.x, centre.y);   // re-centre, so the mouse never hits the screen edge

            if (firstFrame)
            {
                firstFrame = false;   // the first reading may be a big jump, so ignore it
            }
            else
            {
                yaw += dx * sensitivity;
                pitch -= dy * sensitivity;   // mouse up = look up

                // Stop just short of straight up/down (90 degrees = 1.57 rad), or LookAt breaks
                const float limit = 1.55f;
                if (pitch > limit) pitch = limit;
                if (pitch < -limit) pitch = -limit;
            }
        }
        else
        {
            firstFrame = true;   // window lost focus: skip the jump when we get it back
        }

        // ---- Movement (WASD, Shift to sprint) ----
        float moveSpeed = speed;
        if (win.keys[VK_SHIFT]) moveSpeed *= 2.0f;

        // Add up the pressed directions first
        Vec3 flat = flatForward();
        Vec3 r = right();
        Vec3 move(0.0f, 0.0f, 0.0f);
        if (win.keys['W']) move += flat;
        if (win.keys['S']) move -= flat;
        if (win.keys['D']) move += r;
        if (win.keys['A']) move -= r;

        // Then normalise, so moving diagonally (e.g. W + D) isn't faster than straight ahead
        if (move.LengthSquare() > 0.0001f)
        {
            move = move.normalize();
            position += move * (moveSpeed * dt);
        }
    }

    // View matrix: from the eye, looking one step along forward(), with +y as up
    Matrix getView() const
    {
        return Matrix::LookAt(position, position + forward(), Vec3(0.0f, 1.0f, 0.0f));
    }
};