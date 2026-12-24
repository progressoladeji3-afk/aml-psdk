#include <mod/amlmod.h>
#include <mod/logger.h>
#include <cleo.h>
#include <isautils.h>
#include <ibass.h>
#include <dlfcn.h>

#include "SimpleGTA.h"
#include "SSSMenu.h"
#include "SSSRender.h"

MYMOD(net.progressoladeji3.secretservicesystem, SSS, 0.1, ProgressOladeji)

static cleo_ifs_t* g_cleo = nullptr;
static ISAUtils* g_sautils = nullptr;
static IBASS* g_bass = nullptr;
static CVector2D* g_touchPosition = nullptr;
static int (*g_screenWidth)() = nullptr;
static int (*g_screenHeight)() = nullptr;

static void SSS_SEND_TOUCH(void* script, uint32_t*, uint16_t, const char*)
{
    if (!g_cleo) return;

    const int touchId = g_cleo->ReadParam(script)->i;
    const int state = g_cleo->ReadParam(script)->i;
    (void)touchId;

    if (!g_touchPosition || !g_screenWidth || !g_screenHeight) return;
    const float sx = static_cast<float>(g_screenWidth());
    const float sy = static_cast<float>(g_screenHeight());
    if (sx <= 0.0f || sy <= 0.0f) return;

    // Convert Android touch coordinates to GTA's logical 1030x448 menu space.
    const float x = g_touchPosition->x / (sx / 1030.0f);
    const float y = g_touchPosition->y / (sy / 448.0f);
    SSS::GetMenu().SetTouch({x, y, state == 1});
}

static void SSS_RENDER(void*)
{
    if (g_screenWidth && g_screenHeight)
        SSS::SetRenderScreen(g_screenWidth(), g_screenHeight());
    SSS::GetMenu().SetScreen(1030.0f, 448.0f);
    SSS::GetMenu().Update();
    SSS::DrawMenu();
}

extern "C" void OnModPreLoad()
{
    logger->SetTag("SSS");
    logger->Info("Secret Service System preload");
}

extern "C" void OnModLoad()
{
    g_cleo = static_cast<cleo_ifs_t*>(GetInterface("CLEO"));
    g_sautils = static_cast<ISAUtils*>(GetInterface("SAUtils"));
    g_bass = static_cast<IBASS*>(GetInterface("BASS"));

    if (!g_cleo || !g_sautils)
    {
        logger->Error("SSS requires CLEO and SAUtils. MenuVSL is not a dependency.");
        return;
    }

    void* gta = dlopen("libGTASA.so", RTLD_LAZY);
    if (!gta)
    {
        logger->Error("SSS could not open libGTASA.so");
        return;
    }

    SSS::InitializeRenderer(gta);
    g_touchPosition = reinterpret_cast<CVector2D*>(aml->GetSym(gta, "_ZN15CTouchInterface14m_vecCachedPosE"));
    g_screenWidth = reinterpret_cast<int (*)()>(aml->GetSym(gta, "_Z17OS_ScreenGetWidthv"));
    g_screenHeight = reinterpret_cast<int (*)()>(aml->GetSym(gta, "_Z18OS_ScreenGetHeightv"));

    if (!g_touchPosition || !g_screenWidth || !g_screenHeight)
    {
        logger->Error("SSS could not resolve GTA touch/screen symbols");
        return;
    }

    g_cleo->RegisterOpcode(0x0F30, SSS_SEND_TOUCH);
    g_cleo->RegisterOpcodeFunction("SSS_SEND_TOUCH", SSS_SEND_TOUCH);
    g_sautils->AddOnRenderListener(ROfType_Menu, SSS_RENDER);

    logger->Info("SSS native input core loaded. MenuVSL is not loaded.");
}
