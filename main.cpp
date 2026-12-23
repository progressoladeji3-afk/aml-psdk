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
MYMOD(net.progressoladeji.secret_service, Secret Service Tactical, 0.2, Progress)
NEEDGAME(com.rockstargames.gtasa)

BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.aml, 1.3.0)
END_DEPLIST()

namespace SecretServiceUI
{
    static bool g_panelOpen = false;

    // Layout uses GTA's 640 x 448 HUD reference canvas.
    constexpr float BUTTON_LEFT = 14.0f;
    constexpr float BUTTON_TOP = 270.0f;
    constexpr float BUTTON_RIGHT = 166.0f;
    constexpr float BUTTON_BOTTOM = 306.0f;

    static void DrawRect(float left, float top, float right, float bottom, const CRGBA& color)
    {
        CRect rect = ScreenUtils::Scale(CRect(left, bottom, right, top));
        CSprite2d::DrawRect(rect, color);
    }

    static void DrawText(float x, float y, const char* value, float scale, const CRGBA& color)
    {
        CFont::SetFontStyle(FONT_GOTHIC);
        CFont::SetScale(scale, scale);
        CFont::Details.Get().Color = color;
        CFont::SetProportional(1);
        CFont::SetJustify(0);
        CFont::SetBackground(0, 0);
        CFont::SetEdge(1);
        CFont::SetDropShadowPosition(1);
        CFont::PrintString(ScreenUtils::ScaleX(x), ScreenUtils::ScaleY(y), value);
    }

    static void DrawButton()
    {
        const CRGBA gold(205, 166, 75, 255);
        const CRGBA blue(10, 43, 82, 245);
        const CRGBA navy(5, 22, 44, 255);
        const CRGBA white(245, 245, 245, 255);

        // Gold outer frame and blue body.
        DrawRect(BUTTON_LEFT, BUTTON_TOP, BUTTON_RIGHT, BUTTON_BOTTOM, gold);
        DrawRect(BUTTON_LEFT + 2, BUTTON_TOP + 2, BUTTON_RIGHT - 2, BUTTON_BOTTOM - 2, blue);

        // Temporary shield mark. The official eagle-and-shield artwork will
        // replace this simple US insignia after touch/render testing.
        DrawRect(22, 276, 47, 300, gold);
        DrawRect(24, 278, 45, 298, navy);
        DrawText(27, 284, "US", 0.72f, gold);
        DrawText(53, 282, "SECRET", 0.78f, white);
        DrawText(53, 293, "SERVICE", 0.78f, white);
    }

    static void DrawPanel()
    {
        const CRGBA gold(205, 166, 75, 255);
        const CRGBA navy(4, 18, 36, 245);
        const CRGBA blue(10, 43, 82, 255);
        const CRGBA row(13, 53, 96, 255);
        const CRGBA white(245, 245, 245, 255);

        DrawRect(14, 104, 250, 330, gold);
        DrawRect(17, 107, 247, 327, navy);
        DrawRect(17, 107, 247, 146, blue);
        DrawText(27, 117, "SECRET SERVICE", 1.0f, white);
        DrawText(27, 132, "TACTICAL COMMAND", 0.72f, gold);

        DrawRect(215, 111, 243, 139, gold);
        DrawText(224, 117, "X", 1.0f, navy);

        DrawRect(25, 158, 239, 193, row);
        DrawRect(25, 200, 239, 235, row);
        DrawRect(25, 242, 239, 277, row);
        DrawRect(25, 284, 239, 319, row);
        DrawText(36, 169, "PROTECT THE PRESIDENT", 0.78f, white);
        DrawText(36, 211, "AGENT COMMANDS", 0.78f, white);
        DrawText(36, 253, "RADIO COMMUNICATIONS", 0.78f, white);
        DrawText(36, 295, "CLOSE MENU", 0.78f, white);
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
            // Close control in the panel header.
            if(hudX >= 215.0f && hudX <= 243.0f &&
               hudY >= 111.0f && hudY <= 139.0f)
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
