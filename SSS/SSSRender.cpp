#include "SSSRender.h"
#include "SSSMenu.h"

#include <cstdint>
#include <cstring>
#include <dlfcn.h>

namespace
{
    struct Im2DVertex
    {
        float x, y, z, rhw;
        float u, v;
        uint32_t color;
    };

    using RenderPrimitiveFn = int (*)(int, Im2DVertex*, int);
    using RenderStateSetFn = int (*)(int, void*);
    using FontScaleFn = void (*)(float, float);
    using FontStyleFn = void (*)(int);
    using FontColorFn = void (*)(const void*);
    using FontJustifyFn = void (*)(bool);
    using FontCentreFn = void (*)(bool);
    using FontPrintFn = void (*)(float, float, const char*);

    RenderPrimitiveFn g_renderPrimitive = nullptr;
    RenderStateSetFn g_renderStateSet = nullptr;
    FontScaleFn g_setFontScale = nullptr;
    FontStyleFn g_setFontStyle = nullptr;
    FontColorFn g_setFontColor = nullptr;
    FontJustifyFn g_setFontJustify = nullptr;
    FontCentreFn g_setFontCentre = nullptr;
    FontPrintFn g_printString = nullptr;

    int g_screenW = 1030;
    int g_screenH = 448;

    void* Sym(void* lib, const char* name)
    {
        return lib ? dlsym(lib, name) : nullptr;
    }

    void Rect(float x, float y, float w, float h, uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255)
    {
        if (!g_renderPrimitive) return;
        const uint32_t color = (uint32_t(a) << 24) | (uint32_t(r) << 16) |
                               (uint32_t(g) << 8) | uint32_t(b);
        Im2DVertex v[6] = {
            {x, y, 0.0f, 1.0f, 0, 0, color},
            {x + w, y, 0.0f, 1.0f, 0, 0, color},
            {x, y + h, 0.0f, 1.0f, 0, 0, color},
            {x + w, y, 0.0f, 1.0f, 0, 0, color},
            {x + w, y + h, 0.0f, 1.0f, 0, 0, color},
            {x, y + h, 0.0f, 1.0f, 0, 0, color}
        };
        g_renderPrimitive(3, v, 6); // rwPRIMTYPETRILIST
    }

    void Text(float x, float y, const char* value, bool centered = false)
    {
        if (!g_printString || !g_setFontScale || !g_setFontStyle || !g_setFontCentre) return;
        g_setFontScale(0.72f, 1.35f);
        g_setFontStyle(1); // GTA menu font
        if (g_setFontJustify) g_setFontJustify(false);
        if (g_setFontColor) { const uint8_t white[4] = {255, 255, 255, 255}; g_setFontColor(white); }
        g_setFontCentre(centered);
        g_printString(x, y, value);
    }
}

namespace SSS
{
    void SetRenderScreen(int width, int height)
    {
        if (width > 0) g_screenW = width;
        if (height > 0) g_screenH = height;
    }

    void InitializeRenderer(void* gtaLibrary)
    {
        g_renderPrimitive = reinterpret_cast<RenderPrimitiveFn>(Sym(gtaLibrary, "RwIm2DRenderPrimitive"));
        g_renderStateSet = reinterpret_cast<RenderStateSetFn>(Sym(gtaLibrary, "RwRenderStateSet"));
        g_setFontScale = reinterpret_cast<FontScaleFn>(Sym(gtaLibrary, "_ZN5CFont8SetScaleEff"));
        g_setFontStyle = reinterpret_cast<FontStyleFn>(Sym(gtaLibrary, "_ZN5CFont12SetFontStyleEh"));
        g_setFontColor = reinterpret_cast<FontColorFn>(Sym(gtaLibrary, "_ZN5CFont8SetColorERK5CRGBA"));
        g_setFontJustify = reinterpret_cast<FontJustifyFn>(Sym(gtaLibrary, "_ZN5CFont11SetJustifyEb"));
        g_setFontCentre = reinterpret_cast<FontCentreFn>(Sym(gtaLibrary, "_ZN5CFont9SetCentreEb"));
        g_printString = reinterpret_cast<FontPrintFn>(Sym(gtaLibrary, "_ZN5CFont11PrintStringEffPKc"));

        if (g_renderStateSet)
        {
            g_renderStateSet(1, nullptr); // no texture raster
            g_renderStateSet(9, reinterpret_cast<void*>(1)); // vertex alpha enabled
        }
    }

    void DrawMenu()
    {
        Menu& menu = GetMenu();
        const float sx = static_cast<float>(g_screenW) / 1030.0f;
        const float sy = static_cast<float>(g_screenH) / 448.0f;

        if (!menu.IsOpen())
        {
            Rect(930 * sx, 348 * sy, 76 * sx, 76 * sy, 48, 51, 55, 225);
            Rect(938 * sx, 356 * sy, 60 * sx, 60 * sy, 105, 108, 112, 255);
            Text(968 * sx, 372 * sy, "SS", true);
            return;
        }

        const float panelW = 570.0f;
        const float panelH = 300.0f;
        const float left = (1030.0f - panelW) * 0.5f;
        const float top = (448.0f - panelH) * 0.5f;

        Rect(left * sx, top * sy, panelW * sx, panelH * sy, 18, 19, 21, 245);
        Rect(left * sx, top * sy, panelW * sx, 42 * sy, 105, 108, 112, 255);
        Text((left + 18) * sx, (top + 10) * sy, "SECRET SERVICE", false);
        Rect((left + panelW - 42) * sx, (top + 4) * sy, 34 * sx, 32 * sy, 155, 38, 38, 255);
        Text((left + panelW - 25) * sx, (top + 10) * sy, "X", true);

        if (menu.CurrentPage() == Page::Main)
        {
            const char* entries[] = {
                "CAREER PROFILE", "ACTIVE ASSIGNMENT", "AGENT COMMANDS",
                "RADIO & DISPATCH", "DEPARTMENT SERVICES", "CLOSE MENU"
            };
            for (int i = 0; i < 6; ++i)
            {
                const float y = top + 48 + i * 39;
                Rect((left + 8) * sx, y * sy, (panelW - 16) * sx, 37 * sy,
                     i == 5 ? 116 : 75, i == 5 ? 35 : 78, i == 5 ? 35 : 82, 255);
                Text((left + 24) * sx, (y + 9) * sy, entries[i], false);
            }
        }
        else
        {
            const char* pageTitle = "CAREER";
            switch (menu.CurrentPage())
            {
                case Page::CareerProfile: pageTitle = "CAREER PROFILE"; break;
                case Page::ActiveAssignment: pageTitle = "ACTIVE ASSIGNMENT"; break;
                case Page::AgentCommands: pageTitle = "AGENT COMMANDS"; break;
                case Page::RadioDispatch: pageTitle = "RADIO & DISPATCH"; break;
                case Page::DepartmentServices: pageTitle = "DEPARTMENT SERVICES"; break;
                default: break;
            }
            Text((left + 22) * sx, (top + 78) * sy, pageTitle, false);
            Rect((left + 8) * sx, (top + 250) * sy, 120 * sx, 40 * sy, 78, 81, 85, 255);
            Text((left + 28) * sx, (top + 260) * sy, "BACK", false);
        }
    }
}
