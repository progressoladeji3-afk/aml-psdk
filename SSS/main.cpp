#include "../DaniloSource/ModPolicia/pch.h"

#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include "../DaniloSource/ModPolicia/Log.h"
#include "Mod.h"
#include "ModConfig.h"
#include "SoundSystem.h"

#include "opcodes.h"

// ---------------------------------------

MYMODCFG(com.zylverse.secretservicesystem, SecretServiceSystem, 1.6.2, Zylverse)

BEGIN_DEPLIST()
    ADD_DEPENDENCY(net.rusjj.aml)
    ADD_DEPENDENCY(net.rusjj.cleolib)
    ADD_DEPENDENCY(net.rusjj.gtasa.utils)
    ADD_DEPENDENCY(net.rusjj.basslib)
END_DEPLIST()

// ---------------------------------------

// CLEO 2.0.1.5
#include "cleo.h"
cleo_ifs_t* cleo = NULL;

// SAUtils 1.6 (but it says 1.5.2)
#include "isautils.h"
ISAUtils* sautils = NULL;

// BASS
IBASS* BASS = NULL;

#include "audiosystem.h"
static CSoundSystem soundsysLocal;
CSoundSystem* soundsys = &soundsysLocal;


// ---------------------------------------

CVector2D *m_vecCachedPos;
uintptr_t* pVehiclePool = 0;
uintptr_t* pPedPool = 0;

int (*ScreenGetWidth)();
int (*ScreenGetHeight)();
int (*GetVehicleRef)(int);
void* (*GetVehicleFromRef)(int);
int (*GetPedRef)(int);
void* (*GetPedFromRef)(int);

RpClump* (*RpClumpForAllAtomics)(RpClump* clump, RpAtomicCallBack callback, void* pData);
RpGeometry* (*RpGeometryForAllMaterials)(RpGeometry* geometry, RpMaterialCallBack fpCallBack, void* pData);

CCamera* camera;
bool* userPaused;
bool* codePaused;
int nGameLoaded = -1;

// ---------------------------------------

DECL_HOOK(void*, UpdateGameLogic, uintptr_t a1)
{
    if(BASS) {
        soundsys->Update();
    }

    return UpdateGameLogic(a1);
}

// ---------------------------------------

std::string CheckModVersion(std::vector<std::string> GUIDs, std::vector<std::string> versions)
{
    for (int ii = GUIDs.size() - 1; ii >= 0; ii--)
    {
        auto GUID = GUIDs[ii];

        for (int i = versions.size() - 1; i >= 0; i--)
        {
            std::string version = versions[i];

            Log::Level(LOG_LEVEL::LOG_BOTH) << "Checking " << GUID << " " << version << "..." << std::endl;

            if (aml->HasModOfVersion(GUID.c_str(), version.c_str()))
                return version;
        }
    }
    return "";
}

// ---------------------------------------

ConfigEntry* cfgMenuOffsetX = NULL;

//---------------------------------------------------------------------------------------------------
//test

const char* optionsTest[] = {
    "test1",
    "test2"
};
void TestChanged(int oldVal, int newVal, void* data)
{
    Log::Level(LOG_LEVEL::LOG_BOTH) << "TestChanged - changed to " << newVal << std::endl;
}

//---------------------------------------------------------------------------------------------------

extern "C" void OnModPreLoad()
{
    ModConfig::MakePaths();

    char logPath[512];
	sprintf(logPath, "%s/SecretServiceSystem/", aml->GetConfigPath());
    Log::Open(logPath, "SecretServiceSystem");

    Log::Level(LOG_LEVEL::LOG_BOTH) << "Preload()" << std::endl;
    Log::Level(LOG_LEVEL::LOG_BOTH) << "AML headers: 1.0.3.1" << std::endl;

    logger->SetTag("SecretServiceSystem");

    logger->Info("Preload");


    Log::Level(LOG_LEVEL::LOG_BOTH) << "Preload() END" << std::endl;
}

extern "C" void OnModLoad()
{
    Log::Level(LOG_LEVEL::LOG_BOTH) << "Load()" << std::endl;

    cfgMenuOffsetX = cfg->Bind("menu_offset_x", -195, "General");
    //cfgTimeBetweenPatterns = cfg->Bind("time_between_patterns", Patterns::m_TimeBetweenPatterns, "General");
    //cfgCoronaFpsFix = cfg->Bind("corona_fps_fix", Mod::CoronaFixFPS, "General");

    Menu::m_MenuOffset.x = (float)cfgMenuOffsetX->GetInt();
    //Patterns::m_TimeBetweenPatterns = cfgTimeBetweenPatterns->GetInt();
    //Mod::CoronaFixFPS = (eCoronaFixFPS)cfgCoronaFpsFix->GetInt();

    cfg->Bind("Author", "", "About")->SetString("Zylverse"); cfg->ClearLast();
    cfg->Bind("Discord", "", "About")->SetString("https://discord.gg/mkCDRf4zJA"); cfg->ClearLast();
    cfg->Bind("Project", "", "About")->SetString("Secret Service System"); cfg->ClearLast();
    cfg->Save();

    // CLEO is required for the SSS opcode bridge.
    Log::Level(LOG_LEVEL::LOG_BOTH) << "Loading CLEO..." << std::endl;
    cleo = (cleo_ifs_t*)GetInterface("CLEO");
    if (!cleo)
    {
        Log::Level(LOG_LEVEL::LOG_BOTH) << "CLEO interface unavailable; aborting SSS startup safely." << std::endl;
        return;
    }
    Log::Level(LOG_LEVEL::LOG_BOTH) << "CLEO loaded" << std::endl;

    //SAUtils
    Log::Level(LOG_LEVEL::LOG_BOTH) << "Loading SAUtils..." << std::endl;
    if (!(sautils = (ISAUtils*)GetInterface("SAUtils")))
    {
        Log::Level(LOG_LEVEL::LOG_BOTH) << "SAUtils was not loaded" << std::endl;
    }
    else {
        Log::Level(LOG_LEVEL::LOG_BOTH) << "SAUtils loaded" << std::endl;

        //sautils->AddClickableItem(eTypeOfSettings::SetType_Mods, "Mod Policia - Test", 0, 0, sizeofA(optionsTest) - 1, optionsTest, TestChanged);
    }

    //BASS
    //https://github.com/AndroidModLoader/GTASA_CLEO_AudioStreams
    Log::Level(LOG_LEVEL::LOG_BOTH) << "Loading BASS..." << std::endl;
    if (!(BASS = (IBASS*)GetInterface("BASS")))
    {
        Log::Level(LOG_LEVEL::LOG_BOTH) << "BASS was not loaded" << std::endl;
    }
    else {
        Log::Level(LOG_LEVEL::LOG_BOTH) << "BASS loaded: " << BASS << std::endl;

        soundsys->Init();

        /*
        std::string audiosPath = ModConfig::GetConfigFolder() + "/audios/";

        Log::Level(LOG_LEVEL::LOG_BOTH) << "Playing test audio" << std::endl;

        SoundSystem::PlayStreamFromAudiosFolder("ht.wav", false);
        SoundSystem::PlayStreamFromAudiosFolder("static.wav", false);
        */

        /*
        auto audioStream = SoundSystem::LoadStream(audiosPath + "/ht.wav", false);
        audioStream->Loop(true);
        audioStream->Play();
        */
    }

    std::string cleoVersion = CheckModVersion(
        { "net.rusjj.cleolib", "net.rusjj.cleomod" },
        { "2.0.1", "2.0.1.1", "2.0.1.2", "2.0.1.3", "2.0.1.4", "2.0.1.5" }
    );

    std::string sautilsVersion = CheckModVersion(
        { "net.rusjj.gtasa.utils" },
        { "1.1", "1.2", "1.2.1", "1.3.0", "1.3.1", "1.4", "1.4.1", "1.5.1", "1.6"}
    );
    
    std::string amlVersion = CheckModVersion(
        { "net.rusjj.aml" },
        { "1.0.0.0", "1.0.0.1", "1.0.0.2", "1.0.0.3", "1.0.0.4", "1.0.0.5", "1.0.0.6", "1.0.1", "1.0.2", "1.0.2.1", "1.0.2.2", "1.0.3", "1.0.3.1", "1.1", "1.2", "1.2.1", "1.2.2"}
    );

    Log::Level(LOG_LEVEL::LOG_BOTH) << "----------------------------" << std::endl;
    Log::Level(LOG_LEVEL::LOG_BOTH) << "Secret Service System: v" << Mod::m_Version << std::endl;
    Log::Level(LOG_LEVEL::LOG_BOTH) << "Menu: v" << Menu::m_Version << std::endl;
    Log::Level(LOG_LEVEL::LOG_BOTH) << "CLEO version: " << cleoVersion << " (recommended 2.0.1.3)" << std::endl;
    Log::Level(LOG_LEVEL::LOG_BOTH) << "SAUtils version: " << sautilsVersion << " (recommended 1.3.1)" << std::endl;
    Log::Level(LOG_LEVEL::LOG_BOTH) << "AML version: " << amlVersion << " (recommended 1.2.2)" << std::endl;
    Log::Level(LOG_LEVEL::LOG_BOTH) << "----------------------------" << std::endl;

    //
    
    // Resolve only symbols required by SSS menu/input.
    void* hGTASA = dlopen("libGTASA.so", RTLD_LAZY);
    if (!hGTASA)
    {
        Log::Level(LOG_LEVEL::LOG_BOTH) << "libGTASA.so unavailable; aborting SSS startup safely." << std::endl;
        return;
    }

    uintptr_t gameAddr = (uintptr_t)cleo->GetMainLibraryLoadAddress();
    if (!gameAddr)
    {
        Log::Level(LOG_LEVEL::LOG_BOTH) << "Invalid game base address; aborting SSS startup safely." << std::endl;
        return;
    }

    SET_TO(camera, cleo->GetMainLibrarySymbol("TheCamera"));
    if (!camera)
    {
        Log::Level(LOG_LEVEL::LOG_BOTH) << "TheCamera symbol unavailable; aborting SSS startup safely." << std::endl;
        return;
    }

    if ((uintptr_t)camera == gameAddr + 0x951FA8) nGameLoaded = 0;
    else if ((uintptr_t)camera == gameAddr + 0x595420) nGameLoaded = 1;
    else
    {
        Log::Level(LOG_LEVEL::LOG_BOTH) << "Unsupported game executable; SSS requires GTA SA 2.00." << std::endl;
        return;
    }

    SET_TO(m_vecCachedPos, aml->GetSym(hGTASA, "_ZN15CTouchInterface14m_vecCachedPosE"));
    SET_TO(ScreenGetWidth, aml->GetSym(hGTASA, "_Z17OS_ScreenGetWidthv"));
    SET_TO(ScreenGetHeight, aml->GetSym(hGTASA, "_Z18OS_ScreenGetHeightv"));

    Log::Level(LOG_LEVEL::LOG_BOTH) << "Touch position symbol: " << (void*)m_vecCachedPos << std::endl;
    Log::Level(LOG_LEVEL::LOG_BOTH) << "Screen width symbol: " << (void*)ScreenGetWidth << std::endl;
    Log::Level(LOG_LEVEL::LOG_BOTH) << "Screen height symbol: " << (void*)ScreenGetHeight << std::endl;

    Log::Level(LOG_LEVEL::LOG_BOTH) << "Registering opcodes..." << std::endl;

    __reg_op_func(PROCESS_SECRET_SERVICE_LIB, PROCESS_SECRET_SERVICE_LIB);
    __reg_op_func(GET_SSS_DRAW_ITEM_INFO, GET_SSS_DRAW_ITEM_INFO);
    __reg_op_func(SEND_SSS_TOUCH_STATE, SEND_SSS_TOUCH_STATE);
    __reg_op_func(ADD_SSS_LOG_MESSAGE, ADD_SSS_LOG_MESSAGE);
    
    ModConfig::DefineVersions();
    ModConfig::ProcessVersionChanges_PreConfigLoad();
    ModConfig::Load();
    ModConfig::ProcessVersionChanges_PostConfigLoad();
    ModConfig::Save();

    Mod::Init();

    Log::Level(LOG_LEVEL::LOG_BOTH) << "Load() END" << std::endl;
}
