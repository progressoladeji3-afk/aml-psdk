#include "Input.h"

#include "Log.h"

std::map<int, TouchData> Input::touchStates;
bool Input::isTouchPressed = false;
bool Input::hasTouchBeenPressedThisFrame = false;
bool Input::hasTouchBeenReleasedThisFrame = false;

char* strValue;

extern CVector2D *m_vecCachedPos;

extern int (*ScreenGetWidth)();
extern int (*ScreenGetHeight)();
struct SSSScreenSize { unsigned int w; unsigned int h; };
extern SSSScreenSize* g_sssWindowSize;

void Input::Update(float dt)
{
    // CLEO sends all nine touch-point states immediately before PROCESS_SECRET_SERVICE_LIB.
    // Derive the edge events here from the complete state snapshot. The old code
    // cleared hasTouchBeenPressedThisFrame after CLEO had already set it, so
    // buttons never received a press event and the floating entry point was inert.
    int numPresses = 0;
    for (auto& pair : touchStates)
    {
        if (pair.second.isPressed)
        {
            ++numPresses;
            pair.second.timePressed += (int)dt;
        }
    }

    const bool nowPressed = numPresses > 0;
    hasTouchBeenPressedThisFrame = nowPressed && !isTouchPressed;
    hasTouchBeenReleasedThisFrame = !nowPressed && isTouchPressed;
    isTouchPressed = nowPressed;
}

CVector2D Input::GetScreenSize()
{
    // Prefer GTA's own viewport dimensions. These are the same dimensions CLEO
    // uses when converting Android touch events into game coordinates.
    if (g_sssWindowSize && g_sssWindowSize->w > 0 && g_sssWindowSize->h > 0)
        return { (float)g_sssWindowSize->w, (float)g_sssWindowSize->h };
    if (!ScreenGetWidth || !ScreenGetHeight) return { 1030.0f, 448.0f };
    const int width = ScreenGetWidth();
    const int height = ScreenGetHeight();
    if (width <= 0 || height <= 0) return { 1030.0f, 448.0f };
    return { (float)width, (float)height };
}

CVector2D Input::GetGTAScreenSize()
{
    return { 1030.0f, 448.0f };
}

CVector2D Input::GetTouchPos()
{
    if (!m_vecCachedPos) return { 0.0f, 0.0f };
    auto orgPos = m_vecCachedPos;
    auto gtaScreenSize = GetGTAScreenSize();
    auto screenSize = GetScreenSize();

    return {
        orgPos->x / (screenSize.x / gtaScreenSize.x),
        orgPos->y / (screenSize.y / gtaScreenSize.y)
    };
}

void Input::SetTouchState(int touchId, bool pressed)
{
    if (touchStates.find(touchId) == touchStates.end())
    {
        TouchData data;
        data.isPressed = false;
        data.timePressed = 0;
        touchStates[touchId] = data;
    }

    if (touchStates[touchId].isPressed != pressed)
    {
        if (pressed)
        {
            //Log::file << "Input: Touch " << touchId << " pressed" << std::endl;
        }
        else {
            //Log::file << "Input: Touch " << touchId << " released after " << touchStates[touchId].timePressed << " ms" << std::endl;
        }

        touchStates[touchId].isPressed = pressed;
        touchStates[touchId].timePressed = 0;
    }

    // Press/release edges are calculated once per frame in Update(), after CLEO
    // has supplied the full nine-point touch snapshot.
}

bool Input::IsPointInsideRect(CVector2D pos, CVector2D rectPos, CVector2D rectSize)
{
    if (pos.x >= rectPos.x && pos.x <= rectPos.x + rectSize.x)
    {
        if (pos.y >= rectPos.y && pos.y <= rectPos.y + rectSize.y)
        {
            return true;
        }
    }

    return false;
}

bool Input::GetTouchIdState(int touchId)
{
    if (touchStates.find(touchId) == touchStates.end()) return false;

    return touchStates[touchId].isPressed;
}

int Input::GetTouchIdPressTime(int touchId)
{
    if (touchStates.find(touchId) == touchStates.end()) return 0;

    return touchStates[touchId].timePressed;
}