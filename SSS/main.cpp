#include <mod/amlmod.h>
#include <mod/logger.h>
#include <cleo.h>
#include <isautils.h>
#include <ibass.h>
#include <dlfcn.h>

#include "SimpleGTA.h"
#include "SSSMenu.h"
#include "SSSRender.h"

MYMOD(net.progressoladeji3.secretservicesystem, SSS, 0.2, ProgressOladeji)

static cleo_ifs_t* g_cleo = nullptr;
static ISAUtils* g_sautils = nullptr;
static IBASS* g_bass = nullptr;
static int (*g_screenWidth)() = nullptr;
static int (*g_screenHeight)() = nullptr;
static int g_touchWidgetIds[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
static CWidgetButton* g_touchWidgets[8] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
static bool g_touchWidgetsReady = false;

struct TouchRect { float x, y, w, h; };

static void CreateTouchWidgets()
{
    if (!g_sautils || g_touchWidgetsReady) return;

    for (int i = 0; i < 8; ++i)
    {
        const int id = g_sautils->FindFreeWidgetId();
        if (id < 0)
        {
            logger->Error("SSS could not allocate all native touch widgets");
            return;
        }
        g_touchWidgets[i] = g_sautils->CreateWidget(id, 0, 0, 1.0f, nullptr);\n        if (!g_touchWidgets[i])
        {
            logger->Error("SSS failed to create an invisible touch widget");
            return;
        }
        g_touchWidgetIds[i] = id;
    }
    g_touchWidgetsReady = true;
    logger->Info("SSS invisible native touch widgets created");
}

static void PositionTouchWidgets(const TouchRect* rects, int count, float scaleX, float scaleY)
{
    if (!g_sautils || !g_touchWidgetsReady) return;
    for (int i = 0; i < 8; ++i)
    {
        if (i < count)
        {
            const TouchRect& r = rects[i];
            g_sautils->SetWidgetPos(g_touchWidgetIds[i],
                r.x * scaleX, r.y * scaleY, r.w * scaleX, r.h * scaleY);
            g_sautils->ToggleWidget(g_touchWidgets[i], true);
        }
        else
        {
            g_sautils->ToggleWidget(g_touchWidgets[i], false);
        }
    }
}

static void SSS_RENDER(void*)
{
    if (!g_sautils) return;
    CreateTouchWidgets();

    const float screenW = 1030.0f;
    const float screenH = 448.0f;
    const float actualW = g_screenWidth ? static_cast<float>(g_screenWidth()) : screenW;
    const float actualH = g_screenHeight ? static_cast<float>(g_screenHeight()) : screenH;
    SSS::SetRenderScreen(static_cast<int>(actualW), static_cast<int>(actualH));
    SSS::GetMenu().SetScreen(screenW, screenH);

    TouchRect rects[8]{};
    int count = 0;
    if (!SSS::GetMenu().IsOpen())
    {
        rects[count++] = {930.0f, 348.0f, 76.0f, 76.0f};
    }
    else
    {
        const float left = (screenW - 570.0f) * 0.5f;
        const float top = (screenH - 300.0f) * 0.5f;
        rects[count++] = {left + 528.0f, top + 4.0f, 34.0f, 32.0f};
        if (SSS::GetMenu().CurrentPage() == SSS::Page::Main)
        {
            for (int i = 0; i < 6; ++i)
                rects[count++] = {left + 8.0f, top + 48.0f + i * 39.0f, 554.0f, 37.0f};
        }
        else
        {
            rects[count++] = {left + 8.0f, top + 250.0f, 120.0f, 40.0f};
        }
    }

    PositionTouchWidgets(rects, count, actualW / screenW, actualH / screenH);

    bool tapped = false;
    for (int i = 0; i < count; ++i)
    {
        if (g_sautils->GetWidgetState(g_touchWidgetIds[i], WState_Touched, false, 1))
        {
            const TouchRect& r = rects[i];
            SSS::GetMenu().SetTouch({r.x + r.w * 0.5f, r.y + r.h * 0.5f, true});
            tapped = true;
            break;
        }
    }

    SSS::GetMenu().Update();
    if (tapped)
        SSS::GetMenu().SetTouch({0.0f, 0.0f, false});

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

    if (!g_cleo || !g_sautils || !g_bass)
    {
        logger->Error("SSS requires AML, CLEO, SAUtils and BASS. MenuVSL is not required.");
        return;
    }

    void* gta = dlopen("libGTASA.so", RTLD_LAZY);
    if (!gta)
    {
        logger->Error("SSS could not open libGTASA.so");
        return;
    }

    SSS::InitializeRenderer(gta);
    g_screenWidth = reinterpret_cast<int (*)()>(aml->GetSym(gta, "_Z17OS_ScreenGetWidthv"));
    g_screenHeight = reinterpret_cast<int (*)()>(aml->GetSym(gta, "_Z18OS_ScreenGetHeightv"));
    g_sautils->AddOnRenderListener(ROfType_Menu, SSS_RENDER);
    logger->Info("SSS loaded: standalone menu and native SAUtils touch input active; MenuVSL is not loaded.");
}
