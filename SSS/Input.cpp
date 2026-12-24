#include "Input.h"
std::map<int, TouchData> Input::touchStates;
bool Input::isTouchPressed = false;
bool Input::hasTouchBeenPressedThisFrame = false;
bool Input::hasTouchBeenReleasedThisFrame = false;
extern CVector2D* m_vecCachedPos;
extern int (*ScreenGetWidth)();
extern int (*ScreenGetHeight)();
void Input::Update(float dt) {
 hasTouchBeenPressedThisFrame = false; hasTouchBeenReleasedThisFrame = false;
 int count = 0;
 for(auto& pair : touchStates) if(pair.second.isPressed) { ++count; pair.second.timePressed += (int)dt; }
 if(isTouchPressed && count == 0) { isTouchPressed = false; hasTouchBeenReleasedThisFrame = true; }
}
CVector2D Input::GetScreenSize() { return { ScreenGetWidth ? (float)ScreenGetWidth() : 1030.0f, ScreenGetHeight ? (float)ScreenGetHeight() : 448.0f }; }
CVector2D Input::GetGTAScreenSize() { return {1030.0f,448.0f}; }
CVector2D Input::GetTouchPos() {
 if(!m_vecCachedPos) return { -10000.0f, -10000.0f };
 auto s=GetScreenSize(); return {m_vecCachedPos->x/(s.x/1030.0f),m_vecCachedPos->y/(s.y/448.0f)};
}
void Input::SetTouchState(int id,bool pressed) {
 auto& d=touchStates[id]; if(d.isPressed!=pressed){d.isPressed=pressed;d.timePressed=0;}
 if(pressed && !isTouchPressed){isTouchPressed=true;hasTouchBeenPressedThisFrame=true;}
}
bool Input::IsPointInsideRect(CVector2D p,CVector2D r,CVector2D s){return p.x>=r.x&&p.x<=r.x+s.x&&p.y>=r.y&&p.y<=r.y+s.y;}
bool Input::GetTouchIdState(int id){auto i=touchStates.find(id);return i!=touchStates.end()&&i->second.isPressed;}
int Input::GetTouchIdPressTime(int id){auto i=touchStates.find(id);return i==touchStates.end()?0:i->second.timePressed;}
