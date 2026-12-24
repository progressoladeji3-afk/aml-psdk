#include "../../DaniloSource/ModPolicia/Mod.h"
#include "../SSS.h"

// Minimal adapter for the original menu engine.
// No Mod Polícia gameplay modules are initialized or updated.
const char* Mod::m_Version = "1.6.2-SSS";
unsigned int Mod::m_TimePassed = 0;
bool Mod::m_Enabled = true;
bool Mod::m_DevModeEnabled = false;
int Mod::m_TestWidgetId = 0;

void Mod::Init()
{
    SSS::Init();
}

void Mod::Update(int dt)
{
    SSS::Update(dt);
}

void Mod::CleoInit()
{
    // Intentionally empty in the menu-only test build.
}
