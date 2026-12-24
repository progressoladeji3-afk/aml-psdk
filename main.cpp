#include <mod/amlmod.h>
#include <mod/logger.h>

#include <aml-psdk/game_sa/Events.h>
#include <aml-psdk/game_sa/engine/Font.h>
#include <aml-psdk/game_sa/engine/Sprite2d.h>
#include <aml-psdk/game_sa/engine/TxdStore.h>
#include <aml-psdk/renderware/RwTexture.h>
#include <aml-psdk/renderware/RwRaster.h>
#include <aml-psdk/game_sa/utils/ScreenUtils.h>
#include <aml-psdk/gta_base/Rect.h>
#include <aml-psdk/gta_base/RGBA.h>

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <unistd.h>

#undef Details

// GTA San Andreas Android v2.00 (32-bit), AML 1.3.0+.
MYMOD(net.progressoladeji.secret_service, Secret Service Tactical, 0.9, Progress)
NEEDGAME(com.rockstargames.gtasa)

BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.aml, 1.3.0)
END_DEPLIST()

namespace SecretServiceUI
{
    enum class Screen { FloatingButton, Recruitment, CareerHome, CareerMenu };
    static Screen g_screen = Screen::FloatingButton;

    struct CareerSaveData
    {
        uint32_t magic;
        uint32_t version;
        uint32_t generation;
        uint32_t accepted;
        int32_t rank;
        int32_t experience;
        int32_t reputation;
        int32_t completedAssignments;
        int32_t failedAssignments;
        uint32_t unlockedFeatures;
        uint32_t activeAssignmentId;
        uint32_t checksum;
    };

    static CareerSaveData g_career = {};
    static bool g_hasSave = false;
    static bool g_corruptSave = false;
    static bool g_recoveredFromBackup = false;
    static bool g_logoLoaded = false;
    static unsigned int g_logoRetryFrames = 0;
    static CSprite2d g_secretServiceLogo;
    static RwRaster* g_secretServiceLogoRaster = NULL;
    static char g_savePath[512] = {};
    static char g_backupPath[512] = {};
    static char g_tempPath[512] = {};
    static char g_badPath[512] = {};
    static const uint32_t CAREER_MAGIC = 0x53535643; // "SSVC"
    static const uint32_t CAREER_VERSION = 1;
    static const char* g_statusNotice = NULL;

    static uint32_t CalculateChecksum(const CareerSaveData& data)
    {
        const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&data);
        uint32_t hash = 2166136261u;
        for(size_t i = 0; i < offsetof(CareerSaveData, checksum); ++i)
        {
            hash ^= bytes[i];
            hash *= 16777619u;
        }
        return hash;
    }

    static bool ValidateSave(const CareerSaveData& data)
    {
        return data.magic == CAREER_MAGIC &&
               data.version == CAREER_VERSION &&
               data.accepted == 1 &&
               data.rank >= 1 && data.rank <= 10 &&
               data.experience >= 0 &&
               data.reputation >= 0 && data.reputation <= 100 &&
               data.checksum == CalculateChecksum(data);
    }

    static bool ReadSaveFile(const char* path, CareerSaveData* out)
    {
        FILE* file = fopen(path, "rb");
        if(!file) return false;
        CareerSaveData candidate = {};
        const size_t count = fread(&candidate, 1, sizeof(candidate), file);
        const int extra = fgetc(file);
        fclose(file);
        if(count != sizeof(candidate) || extra != EOF || !ValidateSave(candidate))
            return false;
        *out = candidate;
        return true;
    }

    static bool BuildStoragePaths()
    {
        if(g_savePath[0] != 0) return true;
        const char* root = (aml != NULL) ? aml->GetAndroidDataPath() : NULL;
        if(root == NULL || root[0] == 0)
            root = (aml != NULL) ? aml->GetDataPath() : NULL;
        if(root == NULL || root[0] == 0) return false;

        const size_t len = strlen(root);
        const char* separator = (len > 0 && root[len - 1] == '/') ? "" : "/";
        snprintf(g_savePath, sizeof(g_savePath), "%s%sSecretServiceCareer.dat", root, separator);
        snprintf(g_backupPath, sizeof(g_backupPath), "%s%sSecretServiceCareer.bak", root, separator);
        snprintf(g_tempPath, sizeof(g_tempPath), "%s%sSecretServiceCareer.tmp", root, separator);
        snprintf(g_badPath, sizeof(g_badPath), "%s%sSecretServiceCareer.bad", root, separator);
        return true;
    }

    static bool LoadCareer()
    {
        if(!BuildStoragePaths()) return false;

        CareerSaveData loaded = {};
        if(ReadSaveFile(g_savePath, &loaded))
        {
            g_career = loaded;
            g_hasSave = true;
            return true;
        }

        if(ReadSaveFile(g_backupPath, &loaded))
        {
            g_career = loaded;
            g_hasSave = true;
            g_recoveredFromBackup = true;
            g_statusNotice = "BACKUP CAREER SAVE RESTORED";
            return true;
        }

        g_hasSave = false;
        g_corruptSave = (access(g_savePath, F_OK) == 0 || access(g_backupPath, F_OK) == 0);
        return false;
    }

    static bool WriteCareerFile(const char* path, const CareerSaveData& data)
    {
        FILE* file = fopen(path, "wb");
        if(!file) return false;
        const bool written = fwrite(&data, 1, sizeof(data), file) == sizeof(data);
        const bool flushed = (fflush(file) == 0);
        if(written && flushed) fsync(fileno(file));
        const bool closed = (fclose(file) == 0);
        return written && flushed && closed;
    }

    static bool SaveCareer()
    {
        if(!BuildStoragePaths() || !g_career.accepted)
            return false;

        CareerSaveData next = g_career;
        next.magic = CAREER_MAGIC;
        next.version = CAREER_VERSION;
        next.generation += 1;
        next.accepted = 1;
        next.checksum = CalculateChecksum(next);

        if(!WriteCareerFile(g_tempPath, next))
        {
            remove(g_tempPath);
            return false;
        }

        const bool hasPrimary = (access(g_savePath, F_OK) == 0);
        if(hasPrimary)
        {
            // When recovering, never replace the only known-good backup with
            // the damaged primary file.
            if(g_recoveredFromBackup)
            {
                remove(g_badPath);
                if(rename(g_savePath, g_badPath) != 0)
                {
                    remove(g_tempPath);
                    return false;
                }
            }
            else
            {
                remove(g_backupPath);
                if(rename(g_savePath, g_backupPath) != 0)
                {
                    remove(g_tempPath);
                    return false;
                }
            }
        }

        if(rename(g_tempPath, g_savePath) != 0)
        {
            if(hasPrimary)
                rename(g_recoveredFromBackup ? g_badPath : g_backupPath, g_savePath);
            remove(g_tempPath);
            return false;
        }

        g_career = next;
        g_hasSave = true;
        g_corruptSave = false;
        g_recoveredFromBackup = false;
        return true;
    }

    static void BeginNewCareer()
    {
        memset(&g_career, 0, sizeof(g_career));
        g_career.magic = CAREER_MAGIC;
        g_career.version = CAREER_VERSION;
        g_career.accepted = 1;
        g_career.rank = 1;
        g_career.experience = 0;
        g_career.reputation = 100;
        g_career.unlockedFeatures = 0x00000003u; // Profile, assignment and basic dispatch.
        g_career.activeAssignmentId = 0;
        g_statusNotice = SaveCareer() ? "APPOINTMENT ACCEPTED - CAREER SAVED" : "CAREER CREATED - SAVE FAILED";
    }

    // Build the original USSS emblem directly from pixel data compiled into
    // this shared library. No external TXD or stock-game texture replacement.
    static bool LoadDepartmentLogoTexture()
    {
        if(g_logoLoaded && g_secretServiceLogo.m_pTexture)
            return true;

        constexpr int SIZE = 128;
        RwRaster* raster = RwRasterCreate(
            SIZE, SIZE, 32, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888);
        if(!raster)
        {
            logger->Print(LogP_Warn, "Embedded emblem raster creation failed.");
            return false;
        }

        RwUInt8* pixels = RwRasterLock(raster, 0, rwRASTERLOCKWRITE);
        if(!pixels)
        {
            RwRasterDestroy(raster);
            logger->Print(LogP_Warn, "Embedded emblem raster lock failed.");
            return false;
        }

        const int stride = RwRasterGetStride(raster);
        for(int y = 0; y < SIZE; ++y)
        {
            for(int x = 0; x < SIZE; ++x)
            {
                const float nx = (x - 63.5f) / 58.0f;
                const float ny = (y - 63.5f) / 58.0f;
                const float ax = nx < 0.0f ? -nx : nx;
                const float ay = ny < 0.0f ? -ny : ny;
                const bool shield = (ay <= 0.62f && ax <= (0.72f - ay * 0.42f)) ||
                                    (ay > 0.62f && ay <= 0.94f && ax <= (0.46f * (0.94f - ay) / 0.32f));
                const bool inner = (ay <= 0.56f && ax <= (0.65f - ay * 0.40f)) ||
                                   (ay > 0.56f && ay <= 0.87f && ax <= (0.41f * (0.87f - ay) / 0.31f));
                const bool border = shield && !inner;
                const bool star = (y >= 27 && y <= 53 && x >= 54 && x <= 73 &&
                    (x == 63 || y == 40 || (y >= 34 && y <= 46 && (x == 58 || x == 68))));
                const bool bars = y >= 67 && y <= 75 && x >= 42 && x <= 85;
                const bool bars2 = y >= 82 && y <= 88 && x >= 49 && x <= 78;
                CRGBA c(0, 0, 0, 0);
                if(border) c = CRGBA(224, 183, 88, 255);
                else if(inner) c = CRGBA(7, 29, 58, 255);
                if(star || bars || bars2) c = CRGBA(235, 199, 116, 255);
                RwUInt8* p = pixels + y * stride + x * 4;
                p[0] = c.r; p[1] = c.g; p[2] = c.b; p[3] = c.a;
            }
        }
        RwRasterUnlock(raster);

        RwTexture* texture = RwTextureCreate(raster);
        if(!texture)
        {
            RwRasterDestroy(raster);
            logger->Print(LogP_Warn, "Embedded emblem texture creation failed.");
            return false;
        }

        RwTextureSetName(texture, "ZYL_USSS_EMBEDDED");
        g_secretServiceLogo.m_pTexture = texture;
        g_logoLoaded = true;
        logger->Info("Original USSS emblem created from pixel data embedded in libUSSS.so.");
        return true;
    }

    static void DrawText(float x, float y, const char* value, float scale, const CRGBA& color);

    static void DrawOfficialLogo(float x, float y, float width, float height)
    {
        if(g_logoLoaded && g_secretServiceLogo.m_pTexture)
        {
            if(g_compactPanelTransform) { x = PanelX(x); y = PanelY(y); width *= g_transformScaleX; height *= g_transformScaleY; }
            CRect rect = ScreenUtils::Scale(CRect(x, y + height, x + width, y));
            g_secretServiceLogo.Draw(rect, CRGBA(255, 255, 255, 255));
        }
    }

    // HUD reference canvas: 640 x 448.
    constexpr float BUTTON_LEFT = 14.0f;
    constexpr float BUTTON_TOP = 270.0f;
    constexpr float BUTTON_RIGHT = 108.0f;
    constexpr float BUTTON_BOTTOM = 318.0f;

    enum class TouchTarget { None, FloatingButton, CloseButton, AcceptAppointment, DeclineAppointment, ContinueCareer, SaveProgress, CareerProfile, ActiveAssignment, AgentCommands, RadioDispatch, DepartmentServices, CloseMenu };
    static int g_selectedEntry = -1;
    static TouchTarget g_pressedTarget = TouchTarget::None;
    static bool g_sawTouchDown = false;
    // Career menu is uniformly scaled into the exact compact footprint marked
    // by the user (HUD canvas coordinates: x=136..246, y=96..365).
    static bool g_compactPanelTransform = false;
    static float g_transformLeft = 20.0f, g_transformTop = 58.0f;
    static float g_transformScaleX = 110.0f / 340.0f;
    static float g_transformScaleY = 269.0f / 312.0f;
    static float PanelX(float x) { return 136.0f + (x - g_transformLeft) * g_transformScaleX; }
    static float PanelY(float y) { return 96.0f + (y - g_transformTop) * g_transformScaleY; }
    static void SetCompactTransform(float left, float top, float width, float height)
    {
        g_transformLeft = left;
        g_transformTop = top;
        g_transformScaleX = 110.0f / width;
        g_transformScaleY = 269.0f / height;
        SetCompactTransform(20.0f, 58.0f, 340.0f, 312.0f);
    }
    static void ClearCompactTransform() { g_compactPanelTransform = false; }
    static float OriginalPanelX(float x) { return g_transformLeft + (x - 136.0f) / g_transformScaleX; }
    static float OriginalPanelY(float y) { return g_transformTop + (y - 96.0f) / g_transformScaleY; }


    static TouchTarget HitTest(float x, float y)
    {
        if(g_screen == Screen::Recruitment)
        {
            const float px = 70.0f + (x - 136.0f) * (268.0f / 110.0f);
            const float py = 24.0f + (y - 96.0f) * (400.0f / 269.0f);
            if(x >= 136.0f && x <= 246.0f && y >= 96.0f && y <= 365.0f &&
               px >= 92.0f && px <= 316.0f && py >= 360.0f && py <= 391.0f)
                return TouchTarget::AcceptAppointment;
            if(x >= 136.0f && x <= 246.0f && y >= 96.0f && y <= 365.0f &&
               px >= 92.0f && px <= 316.0f && py >= 397.0f && py <= 419.0f)
                return TouchTarget::DeclineAppointment;
            return TouchTarget::None;
        }
        if(g_screen == Screen::CareerHome)
        {
            const float px = 70.0f + (x - 136.0f) * (268.0f / 110.0f);
            const float py = 38.0f + (y - 96.0f) * (372.0f / 269.0f);
            if(x >= 136.0f && x <= 246.0f && y >= 96.0f && y <= 365.0f &&
               px >= 301.0f && px <= 329.0f && py >= 48.0f && py <= 110.0f)
                return TouchTarget::CloseButton;
            if(g_corruptSave) return TouchTarget::None;
            if(x >= 136.0f && x <= 246.0f && y >= 96.0f && y <= 365.0f &&
               px >= 92.0f && px <= 316.0f && py >= 285.0f && py <= 332.0f)
                return TouchTarget::ContinueCareer;
            if(x >= 136.0f && x <= 246.0f && y >= 96.0f && y <= 365.0f &&
               px >= 92.0f && px <= 316.0f && py >= 341.0f && py <= 388.0f)
                return TouchTarget::SaveProgress;
            return TouchTarget::None;
        }
        if(g_screen == Screen::CareerMenu)
        {
            const float px = 20.0f + (x - 136.0f) * (340.0f / 110.0f);
            const float py = 58.0f + (y - 96.0f) * (312.0f / 269.0f);
            if(x >= 136.0f && x <= 246.0f && y >= 96.0f && y <= 365.0f)
            {
                if(px >= 326.0f && px <= 354.0f && py >= 64.0f && py <= 105.0f) return TouchTarget::CloseButton;
                if(px >= 31.0f && px <= 360.0f)
                {
                    if(py >= 128.0f && py <= 163.0f) return TouchTarget::CareerProfile;
                    if(py >= 167.0f && py <= 202.0f) return TouchTarget::ActiveAssignment;
                    if(py >= 206.0f && py <= 241.0f) return TouchTarget::AgentCommands;
                    if(py >= 245.0f && py <= 280.0f) return TouchTarget::RadioDispatch;
                    if(py >= 284.0f && py <= 319.0f) return TouchTarget::DepartmentServices;
                    if(py >= 323.0f && py <= 358.0f) return TouchTarget::CloseMenu;
                }
            }
            return TouchTarget::None;
        }
        if(g_screen == Screen::FloatingButton &&
           x >= BUTTON_LEFT && x <= BUTTON_RIGHT &&
           y >= BUTTON_TOP && y <= BUTTON_BOTTOM)
            return TouchTarget::FloatingButton;
        return TouchTarget::None;
    }

    static void ActivateTarget(TouchTarget target)
    {
        if(target == TouchTarget::FloatingButton && g_screen == Screen::FloatingButton)
        {
            g_screen = g_corruptSave ? Screen::CareerHome :
                       (g_career.accepted ? Screen::CareerHome : Screen::Recruitment);
        }
        else if(target == TouchTarget::AcceptAppointment && g_screen == Screen::Recruitment && !g_corruptSave)
        {
            BeginNewCareer();
            g_screen = Screen::CareerMenu;
            g_selectedEntry = -1;
        }
        else if(target == TouchTarget::DeclineAppointment && g_screen == Screen::Recruitment)
        {
            g_screen = Screen::FloatingButton;
        }
        else if(target == TouchTarget::ContinueCareer && g_screen == Screen::CareerHome && g_career.accepted)
        {
            g_screen = Screen::CareerMenu;
            g_selectedEntry = -1;
        }
        else if(target == TouchTarget::SaveProgress &&
                (g_screen == Screen::CareerHome || g_screen == Screen::CareerMenu))
        {
            g_statusNotice = SaveCareer() ? "CAREER PROGRESS SAVED" : "SAVE FAILED - ORIGINAL DATA PRESERVED";
            g_selectedEntry = (g_screen == Screen::CareerMenu) ? 5 : -1;
        }
        else if(target == TouchTarget::CloseMenu && g_screen == Screen::CareerMenu)
        {
            g_screen = Screen::FloatingButton;
            g_selectedEntry = -1;
        }
        else if(target == TouchTarget::CloseButton &&
                (g_screen == Screen::CareerMenu || g_screen == Screen::CareerHome))
        {
            g_screen = Screen::FloatingButton;
            g_selectedEntry = -1;
        }
        else if(g_screen == Screen::CareerMenu)
        {
            switch(target)
            {
                case TouchTarget::CareerProfile:      g_selectedEntry = 0; break;
                case TouchTarget::ActiveAssignment:   g_selectedEntry = 1; break;
                case TouchTarget::AgentCommands:
                    if(g_career.rank < 2) g_statusNotice = "LOCKED - REQUIRES SPECIAL AGENT";
                    else g_selectedEntry = 2;
                    break;
                case TouchTarget::RadioDispatch:     g_selectedEntry = 3; break;
                case TouchTarget::DepartmentServices:
                    if(g_career.rank < 3) g_statusNotice = "LOCKED - REQUIRES SENIOR SPECIAL AGENT";
                    else g_selectedEntry = 4;
                    break;
                default: break;
            }
        }
    }

    static void DrawRect(float left, float top, float right, float bottom, const CRGBA& color)
    {
        if(g_compactPanelTransform)
        {
            left = PanelX(left); right = PanelX(right);
            top = PanelY(top); bottom = PanelY(bottom);
        }
        CRect rect = ScreenUtils::Scale(CRect(left, bottom, right, top));
        CSprite2d::DrawRect(rect, color);
    }

    static void DrawTextScaled(float x, float y, const char* value,
                               float scaleX, float scaleY, const CRGBA& color)
    {
        // Reset all alignment state on every draw. GTA's font state is global,
        // so a previous HUD element must not affect the next label.
        CFont::SetFontStyle(FONT_SUBTITLES);
        CFont::SetScale(scaleX, scaleY);
        CFont::Details.Get().Color = color;
        CFont::Details.Get().Centre = 0;
        CFont::Details.Get().RightJustify = 0;
        CFont::Details.Get().Justify = 0;
        CFont::Details.Get().Background = 0;
        CFont::Details.Get().BackgroundOutline = 0;
        CFont::Details.Get().WrapEnd = 0.0f;
        CFont::Details.Get().Centrex = 0.0f;
        CFont::Details.Get().RightJustifyWrap = 0.0f;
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

    static void DrawText(float x, float y, const char* value, float scale, const CRGBA& color)
    {
        // Legacy-sized controls (floating button, SAVE and X) also receive
        // the same readability increase as the pixel-sized labels.
        const float enlargedScale = scale * 1.20f;
        if(g_compactPanelTransform) { x = PanelX(x); y = PanelY(y); }
        DrawTextScaled(x, y, value,
                       enlargedScale * (g_compactPanelTransform ? g_transformScaleX : 1.0f),
                       enlargedScale * (g_compactPanelTransform ? g_transformScaleY : 1.0f), color);
    }

    // Shared 640x448 UI typography. GTA font scale is normalized, not literal
    // screen pixels; use one balanced scale on both axes to prevent tall,
    // overlapping glyphs while retaining a clear 42/32/24 size hierarchy.
    static void DrawTextPx(float x, float y, const char* value, float pixelSize, const CRGBA& color)
    {
        // Larger normalized type scale: the previous 45px divisor made
        // ordinary 24px labels render too small on common phone displays.
        const float scale = pixelSize / 100.0f;
        if(g_compactPanelTransform) { x = PanelX(x); y = PanelY(y); }
        DrawTextScaled(x, y, value,
                       scale * (g_compactPanelTransform ? g_transformScaleX : 1.0f),
                       scale * (g_compactPanelTransform ? g_transformScaleY : 1.0f), color);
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
        DrawRect(17, 273, 57, 315, blue);
        DrawOfficialLogo(18, 274, 38, 40);
        DrawText(60, 279, "SECRET", 0.70f, white);
        DrawText(60, 299, "SERVICE", 0.70f, white);
    }

    static void DrawPanel()
    {
        g_compactPanelTransform = true;
        const CRGBA gold(232, 190, 92, 255);
        const CRGBA goldBright(247, 203, 91, 255);
        const CRGBA navy(3, 13, 31, 252);
        const CRGBA blue(9, 45, 91, 255);
        const CRGBA row(8, 38, 78, 255);
        const CRGBA rowAlt(10, 48, 94, 255);
        const CRGBA selected(25, 91, 145, 255);
        const CRGBA white(255, 255, 255, 255);
        const CRGBA muted(225, 231, 239, 255);

        // Compact Mod-Policia-inspired command card: gameplay remains visible.
        DrawRect(20, 58, 360, 370, gold);
        DrawRect(24, 62, 356, 366, navy);

        // Short masthead with a dedicated emblem compartment.
        DrawRect(28, 66, 352, 122, blue);
        DrawRect(34, 70, 94, 118, navy);
        DrawOfficialLogo(37, 72, 54, 44);
        DrawTextPx(105, 73, "U.S. SECRET SERVICE", 54.0f, white);
        DrawTextPx(106, 96, "CAREER COMMAND", 62.0f, goldBright);

        const float rowTop[6] = {128, 167, 206, 245, 284, 323};
        const char* labels[6] = {
            "CAREER PROFILE",
            "ACTIVE ASSIGNMENT",
            "AGENT COMMANDS",
            "RADIO & DISPATCH",
            "DEPARTMENT SERVICES",
            "CLOSE MENU"
        };
        const char* icons[6] = {"ID", "OPS", "AG", "COM", "SUP", "X"};

        for(int i = 0; i < 6; ++i)
        {
            const float top = rowTop[i];
            const CRGBA& fill = (g_selectedEntry == i) ? selected : ((i % 2) ? rowAlt : row);
            DrawRect(34, top, 346, top + 35, gold);
            DrawRect(36, top + 2, 344, top + 33, fill);
            DrawRect(41, top + 5, 75, top + 30, navy);
            DrawTextPx(44, top + 10, icons[i], 25.0f, goldBright);
            DrawRect(81, top + 5, 84, top + 30, gold);

            const bool locked = (i == 2 && g_career.rank < 2) ||
                                (i == 4 && g_career.rank < 3);
            DrawTextPx(94, top + 7, labels[i], 42.0f,
                       locked ? CRGBA(174, 188, 205, 255) : white);

            if(locked)
            {
                DrawRect(288, top + 6, 338, top + 29, navy);
                DrawTextPx(293, top + 10, i == 2 ? "RANK 2" : "RANK 3", 20.0f, goldBright);
            }
        }

        if(g_statusNotice)
            DrawTextPx(30, 36, g_statusNotice, 24.0f, goldBright);
        ClearCompactTransform();
    }

    static void DrawRecruitmentScreen()
    {
        SetCompactTransform(70.0f, 24.0f, 268.0f, 400.0f);
        const CRGBA gold(232, 190, 92, 255);
        const CRGBA navy(3, 13, 31, 252);
        const CRGBA blue(9, 45, 91, 255);
        const CRGBA section(10, 38, 73, 255);
        const CRGBA white(255, 255, 255, 255);
        const CRGBA muted(218, 226, 235, 255);

        // More vertical room and clearly separated content zones.
        DrawRect(70, 24, 338, 424, gold);
        DrawRect(73, 27, 335, 421, navy);

        // Department masthead.
        DrawRect(73, 27, 335, 101, blue);
        DrawRect(80, 34, 122, 94, blue);
        DrawOfficialLogo(81, 35, 40, 58);
        DrawTextPx(132, 43, "LOS SANTOS", 24.0f, gold);
        DrawTextPx(132, 67, "SECRET SERVICE", 32.0f, white);

        // Main heading: 42 px, deliberately split to avoid clipping.
        DrawTextPx(91, 111, "WELCOME TO THE", 42.0f, gold);
        DrawTextPx(91, 151, "SECRET SERVICE", 42.0f, gold);

        // Appointment section.
        DrawRect(87, 198, 321, 245, section);
        DrawRect(87, 198, 92, 245, gold);
        DrawTextPx(102, 203, "YOUR APPOINTMENT", 32.0f, gold);
        DrawTextPx(102, 224, "PROBATIONARY AGENT", 24.0f, white);

        // Duties section with individually spaced lines (no auto-wrapping).
        DrawRect(87, 253, 321, 351, section);
        DrawRect(87, 253, 92, 351, gold);
        DrawTextPx(102, 257, "YOUR DUTIES", 32.0f, gold);
        DrawTextPx(102, 286, "Protect leaders and dignitaries.", 24.0f, white);
        DrawTextPx(102, 309, "Secure sites, escorts and", 24.0f, muted);
        DrawTextPx(102, 332, "respond to emerging threats.", 24.0f, muted);

        // Large, separated touch targets.
        DrawRect(92, 360, 316, 391, gold);
        DrawTextPx(108, 365, "ACCEPT APPOINTMENT", 24.0f, navy);
        DrawRect(92, 397, 316, 419, blue);
        DrawTextPx(174, 397, "DECLINE", 24.0f, white);
    }

    static const char* RankName(int rank)
    {
        static const char* ranks[10] = {
            "PROBATIONARY AGENT", "SPECIAL AGENT", "SENIOR SPECIAL AGENT",
            "SUPERVISORY SPECIAL AGENT", "ASSISTANT SAIC", "DEPUTY SAIC",
            "SPECIAL AGENT IN CHARGE", "DEPUTY DIRECTOR",
            "ASSISTANT DIRECTOR", "DIRECTOR OF SECRET SERVICE"
        };
        if(rank < 1 || rank > 10) return "UNASSIGNED";
        return ranks[rank - 1];
    }

    static void DrawCareerHome()
    {
        SetCompactTransform(70.0f, 38.0f, 268.0f, 372.0f);
        const CRGBA gold(205, 166, 75, 255);
        const CRGBA navy(4, 18, 36, 250);
        const CRGBA blue(10, 43, 82, 255);
        const CRGBA white(255, 255, 255, 255);
        const CRGBA muted(218, 226, 235, 255);

        DrawRect(70, 38, 338, 410, gold);
        DrawRect(73, 41, 335, 407, navy);
        DrawRect(73, 41, 335, 116, blue);
        DrawRect(80, 48, 122, 108, blue);
        DrawOfficialLogo(81, 59, 40, 40);
        DrawTextPx(130, 56, "SECRET SERVICE", 32.0f, white);
        DrawTextPx(130, 82, "CAREER RECORD", 24.0f, gold);
        DrawRect(301, 48, 329, 110, gold);
        DrawRect(304, 51, 326, 107, navy);
        DrawText(310, 67, "X", 0.82f, white);
        if(g_corruptSave)
        {
            DrawTextPx(92, 140, "CAREER SAVE RECOVERY REQUIRED", 24.0f, gold);
            DrawTextPx(92, 177, "Your save files have been preserved.", 20.0f, white);
            DrawTextPx(92, 207, "Continue and Save are disabled to prevent", 18.0f, muted);
            DrawTextPx(92, 231, "accidental overwriting of your career data.", 18.0f, muted);
            DrawTextPx(92, 270, "Close this screen and keep the save files.", 18.0f, gold);
            ClearCompactTransform();
            return;
        }

        DrawTextPx(92, 139, "WELCOME BACK, AGENT", 32.0f, gold);
        DrawTextPx(92, 174, RankName(g_career.rank), 24.0f, white);

        char line[96];
        snprintf(line, sizeof(line), "EXPERIENCE: %d XP", g_career.experience);
        DrawTextPx(92, 205, line, 20.0f, muted);
        snprintf(line, sizeof(line), "REPUTATION: %d / 100", g_career.reputation);
        DrawTextPx(92, 229, line, 20.0f, muted);
        snprintf(line, sizeof(line), "DETAILS COMPLETED: %d", g_career.completedAssignments);
        DrawTextPx(92, 253, line, 19.0f, muted);

        DrawRect(92, 285, 316, 332, gold);
        DrawTextPx(150, 298, "CONTINUE CAREER", 22.0f, navy);
        DrawRect(92, 341, 316, 388, blue);
        DrawTextPx(151, 354, "SAVE PROGRESS", 22.0f, white);
        if(g_statusNotice)
            DrawTextPx(92, 395, g_statusNotice, 17.0f, gold);
        ClearCompactTransform();
    }

    static void OnDrawing()
    {
        // The embedded emblem texture is created after the RenderWare device is ready.
        // Retry periodically if the game has not initialized its raster system yet.
        if(!g_logoLoaded)
        {
            if(g_logoRetryFrames == 0 || ++g_logoRetryFrames >= 180)
            {
                g_logoRetryFrames = 1;
                LoadDepartmentLogoTexture();
            }
        }

        // Each screen is mutually exclusive; the launcher returns after close.
        switch(g_screen)
        {
            case Screen::FloatingButton: DrawButton(); break;
            case Screen::Recruitment:    DrawRecruitmentScreen(); break;
            case Screen::CareerHome:     DrawCareerHome(); break;
            case Screen::CareerMenu:     DrawPanel(); break;
        }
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

    SecretServiceUI::LoadCareer();

    Events::drawingEvent += SecretServiceUI::OnDrawing;
    Events::touchScreenEvent += SecretServiceUI::OnTouch;
}

extern "C" __attribute__((visibility("default"))) void OnModUnload()
{
    SecretServiceUI::SaveCareer();
    if(SecretServiceUI::g_logoLoaded)
    {
        SecretServiceUI::g_secretServiceLogo.Delete();
        SecretServiceUI::g_logoLoaded = false;
    }
}
