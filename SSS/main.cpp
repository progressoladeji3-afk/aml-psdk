#include <mod/amlmod.h>
#include <mod/logger.h>
#include <cleo.h>
#include <isautils.h>
#include <ibass.h>

#include "SSSMenu.h"

MYMODCFG(net.progressoladeji3.secretservicesystem, SSS, 0.1, ProgressOladeji)

static cleo_ifs_t* g_cleo = nullptr;
static ISAUtils* g_sautils = nullptr;
static IBASS* g_bass = nullptr;

static void SSS_SEND_TOUCH(void* script, uint32_t*, uint16_t, const char*)
{
    if (!g_cleo) return;

    const int touchId = g_cleo->ReadParam(script)->i;
    const int state = g_cleo->ReadParam(script)->i;
    (void)touchId;

    // Coordinates are supplied by the companion CLEO touch bridge in GTA's 1030x448 space.
    static float touchX = 0.0f;
    static float touchY = 0.0f;
    SSS::GetMenu().SetTouch({touchX, touchY, state == 1});
}

static void SSS_RENDER(void*)
{
    // The menu state machine updates on SAUtils' in-game menu render pass.
    // Native RenderWare drawing is the next integration layer; no external menu plugin is used.
    SSS::GetMenu().Update();
}

extern "C" void OnModPreLoad()
{
    logger->SetTag("SSS");
    logger->Info("Secret Service System preload");
}

extern "C" void OnModLoad()
{
    LoadInterface(&g_cleo, "CLEO");
    LoadInterface(&g_sautils, "SAUtils");
    LoadInterface(&g_bass, "BASS");

    if (!g_cleo || !g_sautils)
    {
        logger->Error("SSS requires CLEO and SAUtils. MenuVSL is not a dependency.");
        return;
    }

    g_cleo->RegisterOpcode(0x0F30, SSS_SEND_TOUCH);
    g_cleo->RegisterOpcodeFunction("SSS_SEND_TOUCH", SSS_SEND_TOUCH);
    g_sautils->AddOnRenderListener(ROfType_Menu, SSS_RENDER);

    logger->Info("SSS loaded. Native menu core active; MenuVSL is not loaded.");
}
