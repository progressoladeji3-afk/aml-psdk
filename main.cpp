#include <mod/amlmod.h>
#include <mod/logger.h>

#include <aml-psdk/game_sa/Events.h>
#include <aml-psdk/game_sa/engine/Font.h>
#include <aml-psdk/game_sa/engine/Sprite2d.h>
#include <aml-psdk/game_sa/utils/ScreenUtils.h>
#include <aml-psdk/gta_base/Rect.h>
#include <aml-psdk/gta_base/RGBA.h>

#undef Details

// GTA San Andreas Android v2.00 (32-bit), AML 1.3.0+.
MYMOD(net.progressoladeji.secret_service, Secret Service Tactical, 0.4, Progress)
NEEDGAME(com.rockstargames.gtasa)

BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.aml, 1.3.0)
END_DEPLIST()

namespace SecretServiceUI
{
    static bool g_panelOpen = false;

    // HUD reference canvas: 640 x 448.
    constexpr float BUTTON_LEFT = 14.0f;
    constexpr float BUTTON_TOP = 270.0f;
    constexpr float BUTTON_RIGHT = 108.0f;
    constexpr float BUTTON_BOTTOM = 318.0f;

    static void DrawRect(float left, float top, float right, float bottom, const CRGBA& color)
    {
        CRect rect = ScreenUtils::Scale(CRect(left, bottom, right, top));
        CSprite2d::DrawRect(rect, color);
    }

    static void DrawText(float x, float y, const char* value, float scale, const CRGBA& color)
    {
        // Reset all alignment state on every draw. GTA's font state is global,
        // so a previous HUD element must not affect the next label.
        CFont::SetFontStyle(FONT_MENU);
        CFont::SetScale(scale, scale);
        CFont::Details.Get().Color = color;
        CFont::Details.Get().Centre = 0;
        CFont::Details.Get().RightJustify = 0;
        CFont::Details.Get().Justify = 0;
        CFont::Details.Get().Background = 0;
        CFont::Details.Get().BackgroundOutline = 0;
        CFont::Details.Get().Proportional = 1;
        CFont::Details.Get().Shadow = 2;
        CFont::Details.Get().EdgeAmount = 1;
        CFont::SetProportional(1);
        CFont::SetJustify(0);
        CFont::SetBackground(0, 0);
        CFont::SetEdge(1);
        CFont::SetDropShadowPosition(2);
        CFont::PrintString(ScreenUtils::ScaleX(x), ScreenUtils::ScaleY(y), value);
    }

    // A compact gold eagle-and-shield insignia drawn from native HUD
    // primitives. This avoids external texture loading and its extra risks.
    static void DrawSecretServiceInsignia(float x, float y)
    {
        const CRGBA gold(225, 190, 105, 255);
        const CRGBA bright(245, 218, 150, 255);
        const CRGBA navy(5, 22, 44, 255);

        // Spread wings: stepped feather rows on both sides.
        DrawRect(x + 1,  y + 5,  x + 14, y + 8,  gold);
        DrawRect(x + 3,  y + 9,  x + 15, y + 12, bright);
        DrawRect(x + 6,  y + 13, x + 15, y + 16, gold);
        DrawRect(x + 18, y + 5,  x + 31, y + 8,  gold);
        DrawRect(x + 17, y + 9,  x + 29, y + 12, bright);
        DrawRect(x + 17, y + 13, x + 26, y + 16, gold);

        // Eagle head and body.
        DrawRect(x + 14, y + 2, x + 18, y + 7, bright);
        DrawRect(x + 13, y + 7, x + 19, y + 17, gold);
        DrawRect(x + 15, y + 4, x + 21, y + 6, bright);

        // Shield outline and inset.
        DrawRect(x + 10, y + 17, x + 22, y + 27, gold);
        DrawRect(x + 12, y + 18, x + 20, y + 25, navy);
        DrawRect(x + 15, y + 18, x + 17, y + 24, bright);
        DrawRect(x + 13, y + 25, x + 19, y + 28, gold);
    }

    static void DrawButton()
    {
        const CRGBA gold(205, 166, 75, 255);
        const CRGBA blue(10, 43, 82, 250);
        const CRGBA navy(5, 22, 44, 255);
        const CRGBA white(255, 255, 255, 255);

        // Compact near-square touch control.
        DrawRect(BUTTON_LEFT, BUTTON_TOP, BUTTON_RIGHT, BUTTON_BOTTOM, gold);
        DrawRect(BUTTON_LEFT + 1.5f, BUTTON_TOP + 1.5f,
                 BUTTON_RIGHT - 1.5f, BUTTON_BOTTOM - 1.5f, blue);

        // Logo compartment and two-line label are side-by-side.
        DrawRect(17, 273, 57, 315, navy);
        DrawSecretServiceInsignia(21, 279);
        DrawText(62, 280, "SECRET", 0.68f, white);
        DrawText(62, 299, "SERVICE", 0.68f, white);
    }

    static void DrawPanel()
    {
        const CRGBA gold(205, 166, 75, 255);
        const CRGBA navy(4, 18, 36, 250);
        const CRGBA blue(10, 43, 82, 255);
        const CRGBA row(13, 53, 96, 255);
        const CRGBA white(255, 255, 255, 255);

        // Compact near-square command panel: 232 x 232 HUD units.
        DrawRect(14, 108, 246, 340, gold);
        DrawRect(17, 111, 243, 337, navy);

        // Short header with clear title and close control.
        DrawRect(17, 111, 243, 158, blue);
        DrawRect(22, 116, 60, 153, navy);
        DrawSecretServiceInsignia(25, 120);
        DrawText(66, 120, "SECRET SERVICE", 0.70f, white);
        DrawText(66, 139, "TACTICAL COMMAND", 0.56f, gold);

        DrawRect(211, 116, 237, 153, gold);
        DrawRect(214, 119, 234, 150, navy);
        DrawText(220, 125, "X", 0.76f, white);

        // Four compact command rows, fully inside the panel.
        DrawRect(25, 166, 235, 202, row);
        DrawRect(25, 207, 235, 243, row);
        DrawRect(25, 248, 235, 284, row);
        DrawRect(25, 289, 235, 325, row);

        DrawText(34, 178, "PROTECT PRESIDENT", 0.70f, white);
        DrawText(34, 219, "AGENT COMMANDS", 0.70f, white);
        DrawText(34, 260, "RADIO COMMUNICATIONS", 0.64f, white);
        DrawText(34, 301, "CLOSE MENU", 0.70f, white);
    }

    static void OnDrawing()
    {
        DrawButton();
        if(g_panelOpen)
            DrawPanel();
    }

    static void OnTouch(int actionType, int trackNum, int x, int y)
    {
        (void)trackNum;

        // Android MotionEvent.ACTION_UP. Coordinates arrive in screen pixels.
        if((actionType & 0xFF) != 1)
            return;

        const float hudX = (ScreenUtils::GetWidth() > 0)
            ? (float)x * 640.0f / (float)ScreenUtils::GetWidth() : -1.0f;
        const float hudY = (ScreenUtils::GetHeight() > 0)
            ? (float)y * 448.0f / (float)ScreenUtils::GetHeight() : -1.0f;

        if(g_panelOpen)
        {
            if(hudX >= 211.0f && hudX <= 237.0f &&
               hudY >= 116.0f && hudY <= 153.0f)
                g_panelOpen = false;
            return;
        }

        if(hudX >= BUTTON_LEFT && hudX <= BUTTON_RIGHT &&
           hudY >= BUTTON_TOP && hudY <= BUTTON_BOTTOM)
            g_panelOpen = true;
    }
}

extern "C" __attribute__((visibility("default"))) void OnModLoad()
{
    logger->SetTag("Secret Service Tactical");
    logger->Info("Secret Service Tactical UI loaded.");

    Events::drawingEvent += SecretServiceUI::OnDrawing;
    Events::touchScreenEvent += SecretServiceUI::OnTouch;
}
