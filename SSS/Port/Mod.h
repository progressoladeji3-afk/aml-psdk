#pragma once

// SSS-only declaration of the original menu engine's runtime adapter.
// Deliberately avoids importing ModPolicia's precompiled header and gameplay API.
class Mod {
public:
    static const char* m_Version;
    static unsigned int m_TimePassed;
    static bool m_Enabled;
    static bool m_DevModeEnabled;
    static int m_TestWidgetId;

    static void Update(int dt);
    static void Init();
    static void CleoInit();
};
