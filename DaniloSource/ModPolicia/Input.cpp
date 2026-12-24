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

void Input::Update(float dt)
{
    hasTouchBeenPressedThisFrame = false;
    hasTouchBeenReleasedThisFrame = false;

    int numPresses = 0;

    for (auto pair : touchStates)
    {
        int id = pair.first;
        auto touchData = &touchStates[id];

        if (touchData->isPressed)
        {
            numPresses++;
            touchData->timePressed += dt;
        }
    }

    if (isTouchPressed)
    {
        if (numPresses == 0)
        {
            isTouchPressed = false;
            //Log::file << "Input: Touch released" << std::endl;
            hasTouchBeenReleasedThisFrame = true;
        }
    }
}

CVector2D Input::GetScreenSize()
{
    // The game symbols are optional on unsupported game builds.
    // Keep the drawing loop alive instead of calling a null function pointer.
    if (!ScreenGetWidth || !ScreenGetHeight)
        return { 1030.0f, 448.0f };

    const int width = ScreenGetWidth();
    const int height = ScreenGetHeight();
    if (width <= 0 || height <= 0)
        return { 1030.0f, 448.0f };

    return { (float)width, (float)height };
}

CVector2D Input::GetGTAScreenSize()
{
    return { 1030.0f, 448.0f };
}

CVector2D Input::GetTouchPos()
{
    // Touch coordinates are only used for hit-testing. If the game build
    // does not expose the cached touch vector, return an off-screen point.
    // Rendering must continue even when touch input is unavailable.
    if (!m_vecCachedPos)
        return { -10000.0f, -10000.0f };

    const auto gtaScreenSize = GetGTAScreenSize();
    const auto screenSize = GetScreenSize();
    if (screenSize.x <= 0.0f || screenSize.y <= 0.0f)
        return { -10000.0f, -10000.0f };

    return {
        m_vecCachedPos->x / (screenSize.x / gtaScreenSize.x),
        m_vecCachedPos->y / (screenSize.y / gtaScreenSize.y)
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

    if (pressed)
    {
        if (!Input::isTouchPressed)
        {
            isTouchPressed = true;
            hasTouchBeenPressedThisFrame = true;

            //Log::file << "Input: Touch pressed" << std::endl;
        }
    }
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