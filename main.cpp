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
MYMOD(net.progressoladeji.secret_service, Secret Service Tactical, 0.3, Progress)
NEEDGAME(com.rockstargames.gtasa)

BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.aml, 1.3.0)
END_DEPLIST()

namespace SecretServiceUI
{
    static bool g_panelOpen = false;

    // HUD reference canvas: 640 x 448.
    constexpr float BUTTON_LEFT = 14.0f;
    constexpr float BUTTON_TOP = 268.0f;
    constexpr float BUTTON_RIGHT = 210.0f;
    constexpr float BUTTON_BOTTOM = 318.0f;

    static void DrawRect(float left, float top, float right, float bottom, const CRGBA& color)
    {
        CRect rect = ScreenUtils::Scale(CRect(left, bottom, right, top));
        CSprite2d::DrawRect(rect, color);
    }

    static void DrawText(float x, float y, const char* value, float scale, const CRGBA& color)
    {
        // FONT_MENU is clearer and more suitable for a tactical HUD than
        // the narrow Gothic style used by the first prototype.
        CFont::SetFontStyle(FONT_MENU);
        CFont::SetScale(scale, scale);
        CFont::Details.Get().Color = color;
        CFont::SetProportional(1);
        CFont::SetJustify(0);
        CFont::SetBackground(0, 0);
        CFont::SetEdge(2);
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

        DrawRect(BUTTON_LEFT, BUTTON_TOP, BUTTON_RIGHT, BUTTON_BOTTOM, gold);
        DrawRect(BUTTON_LEFT + 2, BUTTON_TOP + 2,
                 BUTTON_RIGHT - 2, BUTTON_BOTTOM - 2, blue);

        // Insignia sits fully inside its own framed area.
        DrawRect(20, 274, 62, 312, navy);
        DrawSecretServiceInsignia(25, 278);

        // Two balanced lines keep the complete title inside the button.
        DrawText(72, 278, "SECRET", 1.12f, white);
        DrawText(72, 297, "SERVICE", 1.12f, white);
    }

    static void DrawPanel()
    {
        const CRGBA gold(205, 166, 75, 255);
        const CRGBA navy(4, 18, 36, 250);
        const CRGBA blue(10, 43, 82, 255);
        const CRGBA row(13, 53, 96, 255);
        const CRGBA white(255, 255, 255, 255);

        DrawRect(14, 84, 330, 354, gold);
        DrawRect(17, 87, 327, 351, navy);

        // Header.
        DrawRect(17, 87, 327, 148, blue);
        DrawRect(24, 94, 66, 141, navy);
        DrawSecretServiceInsignia(29, 98);
        DrawText(76, 101, "SECRET SERVICE", 1.22f, white);
        DrawText(76, 122, "TACTICAL COMMAND", 0.96f, gold);

        // Close control.
        DrawRect(292, 94, 319, 139, gold);
        DrawRect(295, 97, 316, 136, navy);
        DrawText(301, 105, "X", 1.25f, white);

        // Command rows with larger, consistent lettering.
        DrawRect(26, 158, 318, 198, row);
        DrawRect(26, 205, 318, 245, row);
        DrawRect(26, 252, 318, 292, row);
        DrawRect(26, 299, 318, 339, row);

        DrawText(40, 168, "PROTECT THE PRESIDENT", 1.02f, white);
        DrawText(40, 215, "AGENT COMMANDS", 1.02f, white);
        DrawText(40, 262, "RADIO COMMUNICATIONS", 1.02f, white);
        DrawText(40, 309, "CLOSE MENU", 1.02f, white);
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
            if(hudX >= 292.0f && hudX <= 319.0f &&
               hudY >= 94.0f && hudY <= 139.0f)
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
