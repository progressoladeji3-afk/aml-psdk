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
MYMOD(net.progressoladeji.secret_service, Secret Service Tactical, 0.9, Progress)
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

    enum class TouchTarget { None, FloatingButton, CloseButton, CareerProfile, ActiveAssignment, AgentCommands, RadioDispatch, DepartmentServices, CloseRow };
    static int g_selectedEntry = -1;
    static TouchTarget g_pressedTarget = TouchTarget::None;
    static bool g_sawTouchDown = false;

    static TouchTarget HitTest(float x, float y)
    {
        if(g_panelOpen)
        {
            if(x >= 301.0f && x <= 329.0f && y >= 48.0f && y <= 110.0f)
                return TouchTarget::CloseButton;
            if(x >= 87.0f && x <= 321.0f)
            {
                if(y >= 121.0f && y <= 164.0f) return TouchTarget::CareerProfile;
                if(y >= 167.0f && y <= 210.0f) return TouchTarget::ActiveAssignment;
                if(y >= 213.0f && y <= 256.0f) return TouchTarget::AgentCommands;
                if(y >= 259.0f && y <= 302.0f) return TouchTarget::RadioDispatch;
                if(y >= 305.0f && y <= 348.0f) return TouchTarget::DepartmentServices;
                if(y >= 351.0f && y <= 394.0f) return TouchTarget::CloseRow;
            }
            return TouchTarget::None;
        }
        if(x >= BUTTON_LEFT && x <= BUTTON_RIGHT &&
           y >= BUTTON_TOP && y <= BUTTON_BOTTOM)
            return TouchTarget::FloatingButton;
        return TouchTarget::None;
    }

    static void ActivateTarget(TouchTarget target)
    {
        if(target == TouchTarget::FloatingButton && !g_panelOpen)
        {
            g_panelOpen = true;
            g_selectedEntry = -1;
        }
        else if(target == TouchTarget::CloseButton || target == TouchTarget::CloseRow)
        {
            if(g_panelOpen)
            {
                g_panelOpen = false;
                g_selectedEntry = -1;
            }
        }
        else if(g_panelOpen)
        {
            switch(target)
            {
                case TouchTarget::CareerProfile:      g_selectedEntry = 0; break;
                case TouchTarget::ActiveAssignment:   g_selectedEntry = 1; break;
                case TouchTarget::AgentCommands:     g_selectedEntry = 2; break;
                case TouchTarget::RadioDispatch:     g_selectedEntry = 3; break;
                case TouchTarget::DepartmentServices: g_selectedEntry = 4; break;
                default: break;
            }
        }
    }

    static void DrawRect(float left, float top, float right, float bottom, const CRGBA& color)
    {
        CRect rect = ScreenUtils::Scale(CRect(left, bottom, right, top));
        CSprite2d::DrawRect(rect, color);
    }

    static void DrawText(float x, float y, const char* value, float scale, const CRGBA& color)
    {
        // Reset all alignment state on every draw. GTA's font state is global,
        // so a previous HUD element must not affect the next label.
        CFont::SetFontStyle(FONT_SUBTITLES);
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
        DrawText(60, 279, "SECRET", 0.80f, white);
        DrawText(60, 299, "SERVICE", 0.80f, white);
    }

    static void DrawPanel()
    {
        const CRGBA gold(205, 166, 75, 255);
        const CRGBA navy(4, 18, 36, 250);
        const CRGBA blue(10, 43, 82, 255);
        const CRGBA row(13, 53, 96, 255);
        const CRGBA selected(28, 83, 133, 255);
        const CRGBA white(255, 255, 255, 255);

        // Taller career command panel: six full-width touch rows.
        // Panel bounds: X 70-338, Y 38-410.
        DrawRect(70, 38, 338, 410, gold);
        DrawRect(73, 41, 335, 407, navy);

        // Header has a dedicated title column and separate close control.
        DrawRect(73, 41, 335, 115, blue);
        DrawRect(79, 47, 121, 109, navy);
        DrawSecretServiceInsignia(83, 53);

        DrawText(128, 58, "SECRET SERVICE", 0.84f, white);
        DrawText(128, 81, "CAREER COMMAND", 0.72f, gold);

        DrawRect(301, 48, 329, 110, gold);
        DrawRect(304, 51, 326, 107, navy);
        DrawText(310, 67, "X", 0.82f, white);

        const float rowTop[6] = {121, 167, 213, 259, 305, 351};
        const char* labels[6] = {
            "CAREER PROFILE",
            "ACTIVE ASSIGNMENT",
            "AGENT COMMANDS",
            "RADIO & DISPATCH",
            "DEPARTMENT SERVICES",
            "CLOSE MENU"
        };

        for(int i = 0; i < 6; ++i)
        {
            const CRGBA& fill = (g_selectedEntry == i) ? selected : row;
            DrawRect(87, rowTop[i], 321, rowTop[i] + 43, fill);
            DrawRect(87, rowTop[i], 90, rowTop[i] + 43, gold);
            DrawText(103, rowTop[i] + 11, labels[i], 0.76f, white);
        }
    }

    static void OnDrawing()
    {
        // The floating control and the main panel are mutually exclusive.
        // Opening the panel hides the mini button; closing restores it.
        if(g_panelOpen)
            DrawPanel();
        else
            DrawButton();
    }

    static void OnTouch(int actionType, int trackNum, int x, int y)
    {
        (void)trackNum;
        const int action = actionType & 0xFF; // Android: DOWN=0, UP=1, CANCEL=3

        const int screenWidth = ScreenUtils::GetWidth();
        const int screenHeight = ScreenUtils::GetHeight();
        if(screenWidth <= 0 || screenHeight <= 0) return;

        const float hudX = (float)x * 640.0f / (float)screenWidth;
        const float hudY = (float)y * 448.0f / (float)screenHeight;

        if(action == 0) // ACTION_DOWN
        {
            g_sawTouchDown = true;
            g_pressedTarget = HitTest(hudX, hudY);
            return;
        }

        if(action == 1) // ACTION_UP
        {
            const TouchTarget releasedTarget = HitTest(hudX, hudY);

            if(g_sawTouchDown)
            {
                // Like ModPolicia, accept a button only when the same
                // control was pressed and released inside its bounds.
                if(g_pressedTarget != TouchTarget::None &&
                   releasedTarget == g_pressedTarget)
                    ActivateTarget(releasedTarget);
            }
            else
            {
                // Compatibility fallback for release-only event delivery.
                ActivateTarget(releasedTarget);
            }

            g_pressedTarget = TouchTarget::None;
            g_sawTouchDown = false;
            return;
        }

        if(action == 3) // ACTION_CANCEL
        {
            g_pressedTarget = TouchTarget::None;
            g_sawTouchDown = false;
        }
    }
}

extern "C" __attribute__((visibility("default"))) void OnModLoad()
{
    logger->SetTag("Secret Service Tactical");
    logger->Info("Secret Service Tactical UI loaded.");

    Events::drawingEvent += SecretServiceUI::OnDrawing;
    Events::touchScreenEvent += SecretServiceUI::OnTouch;
}
