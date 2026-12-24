#pragma once
#include <map>
#include "../include/SimpleGTA.h"
struct TouchData { bool isPressed = false; int timePressed = 0; };
class Input {
public:
 static std::map<int, TouchData> touchStates;
 static bool isTouchPressed, hasTouchBeenPressedThisFrame, hasTouchBeenReleasedThisFrame;
 static void Update(float dt);
 static CVector2D GetScreenSize();
 static CVector2D GetGTAScreenSize();
 static CVector2D GetTouchPos();
 static void SetTouchState(int id, bool pressed);
 static bool IsPointInsideRect(CVector2D pos, CVector2D rectPos, CVector2D rectSize);
 static bool GetTouchIdState(int id);
 static int GetTouchIdPressTime(int id);
};
