#include "pch.h"

#include <mod/amlmod.h>

#include "../DaniloSource/ModPolicia/Log.h"
#include "Port/Mod.h"
#include "opcodes.h"

// Menu-only isolation build: AML + CLEO. Audio, SAUtils, config migration,
// police gameplay, model loading and police hooks are deliberately excluded.
MYMOD(com.zylverse.secretservice, SecretService, 1.0.0, ZYL Productions)

BEGIN_DEPLIST()
    ADD_DEPENDENCY(net.rusjj.aml)
    ADD_DEPENDENCY(net.rusjj.cleolib)
END_DEPLIST()

#include "cleo.h"
cleo_ifs_t* cleo = NULL;

CVector2D *m_vecCachedPos = NULL;
struct SSSScreenSize { unsigned int w; unsigned int h; };
SSSScreenSize* g_sssWindowSize = NULL;
int (*ScreenGetWidth)() = NULL;
int (*ScreenGetHeight)() = NULL;

extern "C" void OnModPreLoad()
{
    if (aml)
    {
        char path[512];
        snprintf(path, sizeof(path), "%s/SecretServiceSystem", aml->GetConfigPath());
        mkdir(path, 0777);
        Log::Open(std::string(path) + "/", "SecretServiceSystem");
    }
    Log::Level(LOG_BOTH) << "SSS menu-only preload" << std::endl;
}

extern "C" void OnModLoad()
{
    Log::Level(LOG_BOTH) << "SSS menu-only load" << std::endl;

    if (!aml)
    {
        Log::Level(LOG_BOTH) << "AML interface unavailable; aborting." << std::endl;
        return;
    }

    cleo = (cleo_ifs_t*)GetInterface("CLEO");
    if (!cleo)
    {
        Log::Level(LOG_BOTH) << "CLEO interface unavailable; aborting." << std::endl;
        return;
    }

    // Resolve only optional touch/screen symbols. Rendering has safe fallback
    // dimensions; no camera, vehicle, ped, audio or police symbols are touched.
    void* game = dlopen("libGTASA.so", RTLD_LAZY);
    if (game)
    {
        m_vecCachedPos = (CVector2D*)aml->GetSym(game, "_ZN15CTouchInterface14m_vecCachedPosE");
        g_sssWindowSize = (SSSScreenSize*)aml->GetSym(game, "windowSize");
        ScreenGetWidth = (int(*)())aml->GetSym(game, "_Z17OS_ScreenGetWidthv");
        ScreenGetHeight = (int(*)())aml->GetSym(game, "_Z18OS_ScreenGetHeightv");
    }

    Log::Level(LOG_BOTH) << "Registering SSS CLEO opcodes" << std::endl;
    __reg_op_func(PROCESS_SECRET_SERVICE_LIB, PROCESS_SECRET_SERVICE_LIB);
    __reg_op_func(GET_SSS_DRAW_ITEM_INFO, GET_SSS_DRAW_ITEM_INFO);
    __reg_op_func(SEND_SSS_TOUCH_STATE, SEND_SSS_TOUCH_STATE);
    __reg_op_func(ADD_SSS_LOG_MESSAGE, ADD_SSS_LOG_MESSAGE);

    Mod::Init();
    Log::Level(LOG_BOTH) << "SSS menu-only load complete" << std::endl;
}
