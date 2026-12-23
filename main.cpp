#include <mod/amlmod.h>
#include <mod/logger.h>

#include <aml-psdk/game_sa/Events.h>
#include <aml-psdk/game_sa/engine/Font.h>
#include <aml-psdk/game_sa/engine/Sprite2d.h>
#include <aml-psdk/renderware/RwImage.h>
#include <aml-psdk/renderware/RwRaster.h>
#include <aml-psdk/renderware/RwTexture.h>
#include <aml-psdk/game_sa/utils/ScreenUtils.h>
#include <aml-psdk/gta_base/Rect.h>
#include <aml-psdk/gta_base/RGBA.h>

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <vector>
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
    static bool g_logoAttempted = false;
    static bool g_logoLoaded = false;
    static unsigned int g_logoRetryFrames = 0;
    static CSprite2d g_secretServiceLogo;
    static char g_savePath[512] = {};
    static char g_backupPath[512] = {};
    static char g_tempPath[512] = {};
    static char g_badPath[512] = {};
    static char g_logoPath[512] = {};
    static const uint32_t CAREER_MAGIC = 0x53535643; // "SSVC"
    static const uint32_t CAREER_VERSION = 1;
    static const char* LOGO_URL = "https://raw.githubusercontent.com/progressoladeji3-afk/aml-psdk/main/assets/USSS_Star.png";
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
        snprintf(g_logoPath, sizeof(g_logoPath), "%s%sUSSS_Star_2026_v2.png", root, separator);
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

    static bool HasValidPngSignature(const char* path)
    {
        FILE* file = fopen(path, "rb");
        if(!file) return false;
        const unsigned char signature[8] = {137, 80, 78, 71, 13, 10, 26, 10};
        unsigned char actual[8] = {};
        const bool valid = fread(actual, 1, sizeof(actual), file) == sizeof(actual) &&
                           memcmp(actual, signature, sizeof(signature)) == 0;
        fclose(file);
        return valid;
    }

    static void PrepareOfficialLogoFile()
    {
        if(g_logoAttempted || !BuildStoragePaths()) return;
        g_logoAttempted = true;

        if(access(g_logoPath, F_OK) == 0)
        {
            if(HasValidPngSignature(g_logoPath))
                return;
            logger->Print(LogP_Warn, "Cached custom emblem is not a valid PNG; removing it.");
            remove(g_logoPath);
        }

        if(aml == NULL || !aml->DownloadFile(LOGO_URL, g_logoPath))
        {
            logger->Print(LogP_Warn, "Custom emblem download did not complete; retrying while the game is running.");
            g_logoAttempted = false;
            return;
        }

        if(!HasValidPngSignature(g_logoPath))
        {
            logger->Print(LogP_Warn, "Custom emblem download returned no valid PNG file; retrying.");
            remove(g_logoPath);
            g_logoAttempted = false;
            return;
        }

        logger->Info("Custom emblem PNG downloaded to: %s", g_logoPath);
    }

    // Remove only grey pixels connected to the image border. This keeps
    // similarly coloured details inside the custom emblem intact.
    static bool IsGreyBackgroundPixel(const CRGBA& px)
    {
        const int hi = (px.r > px.g ? (px.r > px.b ? px.r : px.b) : (px.g > px.b ? px.g : px.b));
        const int lo = (px.r < px.g ? (px.r < px.b ? px.r : px.b) : (px.g < px.b ? px.g : px.b));
        const int luminance = (px.r * 30 + px.g * 59 + px.b * 11) / 100;
        return (hi - lo) <= 48 && luminance >= 65 && luminance <= 248;
    }

    static void RemoveConnectedGreyBackground(RwImage* image)
    {
        if(!image || image->depth != 32 || !image->cpPixels ||
           image->width <= 0 || image->height <= 0 ||
           image->stride < image->width * 4)
            return;

        const int width = image->width;
        const int height = image->height;
        const size_t total = (size_t)width * (size_t)height;
        std::vector<unsigned char> visited(total, 0);
        std::vector<size_t> queue;
        queue.reserve(total / 3);

        const auto enqueue = [&](int x, int y)
        {
            if(x < 0 || y < 0 || x >= width || y >= height) return;
            const size_t index = (size_t)y * width + x;
            if(visited[index]) return;
            CRGBA* row = reinterpret_cast<CRGBA*>(image->cpPixels + (size_t)y * image->stride);
            if(!IsGreyBackgroundPixel(row[x])) return;
            visited[index] = 1;
            queue.push_back(index);
        };

        for(int x = 0; x < width; ++x)
        {
            enqueue(x, 0);
            enqueue(x, height - 1);
        }
        for(int y = 1; y < height - 1; ++y)
        {
            enqueue(0, y);
            enqueue(width - 1, y);
        }

        for(size_t head = 0; head < queue.size(); ++head)
        {
            const size_t index = queue[head];
            const int x = (int)(index % width);
            const int y = (int)(index / width);
            CRGBA* row = reinterpret_cast<CRGBA*>(image->cpPixels + (size_t)y * image->stride);
            row[x].a = 0;
            enqueue(x - 1, y);
            enqueue(x + 1, y);
            enqueue(x, y - 1);
            enqueue(x, y + 1);
        }
    }

    static void LoadOfficialLogoTexture()
    {
        if(g_logoLoaded || g_logoPath[0] == 0 || access(g_logoPath, F_OK) != 0)
            return;

        if(!HasValidPngSignature(g_logoPath))
        {
            logger->Print(LogP_Warn, "Custom emblem file is missing a valid PNG signature.");
            remove(g_logoPath);
            g_logoAttempted = false;
            return;
        }

        RwImage* image = RtPNGImageRead(g_logoPath);
        if(!image)
        {
            logger->Print(LogP_Error, "Custom emblem could not be decoded. Removing cached file for a fresh download.");
            remove(g_logoPath);
            g_logoAttempted = false;
            return;
        }
        logger->Info("Custom emblem decoded: %d x %d, %d-bit, stride %d", image->width, image->height, image->depth, image->stride);

        // Preserve the original repository PNG; transparency is applied only
        // to this in-memory image before creating the RenderWare texture.
        RemoveConnectedGreyBackground(image);

        int width = 0, height = 0, depth = 0, format = 0;
        RwImageFindRasterFormat(image, rwRASTERTYPETEXTURE, &width, &height, &depth, &format);
        logger->Info("Emblem raster request: %d x %d, depth %d, format %d", width, height, depth, format);

        RwRaster* raster = NULL;
        if(width > 0 && height > 0 && depth > 0)
            raster = RwRasterCreate(width, height, depth, format);

        if(raster && RwRasterSetFromImage(raster, image))
        {
            RwTexture* texture = RwTextureCreate(raster);
            if(texture)
            {
                g_secretServiceLogo.m_pTexture = texture;
                g_logoLoaded = true;
                logger->Info("Custom Secret Service emblem texture created successfully.");
            }
            else
            {
                logger->Print(LogP_Error, "RenderWare could not create the custom emblem texture.");
                RwRasterDestroy(raster);
            }
        }
        else
        {
            logger->Print(LogP_Error, "RenderWare could not create the custom emblem raster.");
            if(raster) RwRasterDestroy(raster);
        }
        RwImageDestroy(image);
    }

    static void DrawText(float x, float y, const char* value, float scale, const CRGBA& color);

    static void DrawOfficialLogo(float x, float y, float width, float height)
    {
        if(g_logoLoaded && g_secretServiceLogo.m_pTexture)
        {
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

    static TouchTarget HitTest(float x, float y)
    {
        if(g_screen == Screen::Recruitment)
        {
            if(x >= 92.0f && x <= 316.0f && y >= 360.0f && y <= 391.0f)
                return TouchTarget::AcceptAppointment;
            if(x >= 92.0f && x <= 316.0f && y >= 397.0f && y <= 419.0f)
                return TouchTarget::DeclineAppointment;
            return TouchTarget::None;
        }
        if(g_screen == Screen::CareerHome)
        {
            if(x >= 301.0f && x <= 329.0f && y >= 48.0f && y <= 110.0f)
                return TouchTarget::CloseButton;
            if(g_corruptSave) return TouchTarget::None;
            if(x >= 92.0f && x <= 316.0f && y >= 285.0f && y <= 332.0f)
                return TouchTarget::ContinueCareer;
            if(x >= 92.0f && x <= 316.0f && y >= 341.0f && y <= 388.0f)
                return TouchTarget::SaveProgress;
            return TouchTarget::None;
        }
        if(g_screen == Screen::CareerMenu)
        {
            if(x >= 301.0f && x <= 329.0f && y >= 48.0f && y <= 110.0f)
                return TouchTarget::CloseButton;
            if(x >= 258.0f && x <= 296.0f && y >= 48.0f && y <= 110.0f)
                return TouchTarget::SaveProgress;
            if(x >= 87.0f && x <= 321.0f)
            {
                if(y >= 121.0f && y <= 164.0f) return TouchTarget::CareerProfile;
                if(y >= 167.0f && y <= 210.0f) return TouchTarget::ActiveAssignment;
                if(y >= 213.0f && y <= 256.0f) return TouchTarget::AgentCommands;
                if(y >= 259.0f && y <= 302.0f) return TouchTarget::RadioDispatch;
                if(y >= 305.0f && y <= 348.0f) return TouchTarget::DepartmentServices;
                if(y >= 351.0f && y <= 394.0f) return TouchTarget::CloseMenu;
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
        DrawTextScaled(x, y, value, scale, scale, color);
    }

    // 640x448 canvas-pixel typography: GTA's font width and height scales are
    // independent. Keep glyph width compact while making the requested height
    // (24/32/42 px) genuinely readable on the welcome screen.
    static void DrawTextPx(float x, float y, const char* value, float pixelSize, const CRGBA& color)
    {
        DrawTextScaled(x, y, value, pixelSize / 40.0f, pixelSize / 20.0f, color);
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
        DrawText(60, 279, "SECRET", 0.80f, white);
        DrawText(60, 299, "SERVICE", 0.80f, white);
    }

    static void DrawPanel()
    {
        const CRGBA gold(232, 190, 92, 255);
        const CRGBA navy(3, 13, 31, 252);
        const CRGBA blue(9, 45, 91, 255);
        const CRGBA row(12, 55, 108, 255);
        const CRGBA selected(24, 101, 166, 255);
        const CRGBA white(255, 255, 255, 255);

        // Taller career command panel: six full-width touch rows.
        // Panel bounds: X 70-338, Y 38-410.
        DrawRect(70, 38, 338, 410, gold);
        DrawRect(73, 41, 335, 407, navy);

        // Header has a dedicated title column and separate close control.
        DrawRect(73, 41, 335, 115, blue);
        DrawRect(79, 47, 121, 109, blue);
        DrawOfficialLogo(80, 57, 40, 40);

        DrawText(128, 55, "SECRET SERVICE", 0.61f, white);
        DrawText(128, 81, "CAREER COMMAND", 0.62f, gold);

        DrawRect(258, 48, 296, 110, gold);
        DrawRect(260, 50, 294, 108, navy);
        DrawText(265, 68, "SAVE", 0.49f, white);
        DrawRect(301, 48, 329, 110, gold);
        DrawRect(304, 51, 326, 107, navy);
        DrawText(310, 67, "X", 0.82f, white);

        const float rowTop[6] = {121, 167, 213, 259, 305, 351};
        const char* labels[6] = {
            "CAREER PROFILE",
            "ACTIVE ASSIGNMENT",
            "AGENT COMMANDS",
            "RADIO & DISPATCH",
            "DEPT. SERVICES",
            "CLOSE MENU"
        };

        for(int i = 0; i < 6; ++i)
        {
            const CRGBA& fill = (g_selectedEntry == i) ? selected : row;
            DrawRect(87, rowTop[i], 321, rowTop[i] + 43, fill);
            DrawRect(87, rowTop[i], 90, rowTop[i] + 43, gold);
            const bool locked = (i == 2 && g_career.rank < 2) || (i == 4 && g_career.rank < 3);
            // Keep the right-hand rank badge separate from the label.
            DrawText(101, rowTop[i] + 11, labels[i], locked ? 0.58f : 0.68f,
                     locked ? CRGBA(175, 190, 210, 255) : white);
            if(locked) DrawText(258, rowTop[i] + 14, i == 2 ? "RANK 2" : "RANK 3", 0.36f, gold);
        }
        if(g_statusNotice) DrawText(91, 397, g_statusNotice, 0.40f, gold);
    }

    static void DrawRecruitmentScreen()
    {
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
        DrawText(130, 58, "SECRET SERVICE", 0.64f, white);
        DrawText(130, 82, "CAREER RECORD", 0.62f, gold);
        DrawRect(301, 48, 329, 110, gold);
        DrawRect(304, 51, 326, 107, navy);
        DrawText(310, 67, "X", 0.82f, white);
        if(g_corruptSave)
        {
            DrawText(92, 145, "CAREER SAVE RECOVERY REQUIRED", 0.59f, gold);
            DrawText(92, 180, "Your save files have been preserved.", 0.53f, white);
            DrawText(92, 205, "Continue and Save are disabled to prevent", 0.47f, muted);
            DrawText(92, 225, "accidental overwriting of your career data.", 0.47f, muted);
            DrawText(92, 265, "Close this screen and keep the save files.", 0.47f, gold);
            return;
        }

        DrawText(92, 139, "WELCOME BACK, AGENT", 0.72f, gold);
        DrawText(92, 174, RankName(g_career.rank), 0.59f, white);

        char line[96];
        snprintf(line, sizeof(line), "EXPERIENCE: %d XP", g_career.experience);
        DrawText(92, 205, line, 0.57f, muted);
        snprintf(line, sizeof(line), "REPUTATION: %d / 100", g_career.reputation);
        DrawText(92, 229, line, 0.57f, muted);
        snprintf(line, sizeof(line), "DETAILS COMPLETED: %d", g_career.completedAssignments);
        DrawText(92, 253, line, 0.50f, muted);

        DrawRect(92, 285, 316, 332, gold);
        DrawText(150, 301, "CONTINUE CAREER", 0.66f, navy);
        DrawRect(92, 341, 316, 388, blue);
        DrawText(151, 357, "SAVE PROGRESS", 0.66f, white);
        if(g_statusNotice)
            DrawText(92, 395, g_statusNotice, 0.43f, gold);
    }

    static void OnDrawing()
    {
        // Retry a failed/late asset download periodically instead of giving up
        // after the first launch attempt.
        if(!g_logoLoaded && ++g_logoRetryFrames >= 180)
        {
            g_logoRetryFrames = 0;
            PrepareOfficialLogoFile();
        }

        // RenderWare is ready by the drawing callback; create the logo texture here.
        LoadOfficialLogoTexture();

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
    SecretServiceUI::PrepareOfficialLogoFile();

    Events::drawingEvent += SecretServiceUI::OnDrawing;
    Events::touchScreenEvent += SecretServiceUI::OnTouch;
}

extern "C" __attribute__((visibility("default"))) void OnModUnload()
{
    SecretServiceUI::SaveCareer();
}
