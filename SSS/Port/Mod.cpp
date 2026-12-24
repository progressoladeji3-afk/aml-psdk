#include "../../DaniloSource/ModPolicia/Mod.h"
#include "../SSS.h"

#include "menu/Draw.h"
#include "menu/Menu.h"
#include "Input.h"
#include "Widgets.h"
#include "Log.h"
#include "Peds.h"
#include "Pullover.h"
#include "CleoFunctions.h"
#include "InventoryItem.h"
#include "Chase.h"
#include "ModConfig.h"
#include "Callouts.h"
#include "Vehicles.h"
#include "Scorch.h"
#include "Backup.h"
#include "Ambulance.h"
#include "PoliceDepartment.h"
#include "SoundSystem.h"
#include "Trunk.h"
#include "Stats.h"
#include "Debug.h"

#include "systems/Skins.h"
#include "systems/Camera.h"

#include "windows/WindowDocument.h"
#include "windows/WindowTest.h"
#include "windows/WindowRadio.h"

extern CVector2D *m_vecCachedPos;

extern RpClump* (*RpClumpForAllAtomics)(RpClump* clump, RpAtomicCallBack callback, void* pData);
extern RpGeometry* (*RpGeometryForAllMaterials)(RpGeometry* geometry, RpMaterialCallBack fpCallBack, void* pData);

const char* Mod::m_Version = "1.6.2";
unsigned int Mod::m_TimePassed = 0;
bool Mod::m_Enabled = false;
bool Mod::m_DevModeEnabled = false;
int Mod::m_TestWidgetId = 0;

bool hasLoadedAnimations = false;
//bool hasLoadedModels = false;
bool hasCleoInitialized = false;

CAudioStream* test3dAudio = NULL;

std::vector<int> modelsToLoad;
//std::vector<int> loadedModels;

bool appliedTest = false;

void Mod::Update(int dt)
{
    // SSS runs the original Danilo menu/input engine only.
    // Police gameplay modules are intentionally not ticked by the SSS port.
    SSS::Update(dt);
}

void Mod::Init()
{
    SSS::Init();
}

void Mod::CleoInit()
{
    Log::Level(LOG_LEVEL::LOG_BOTH) << "Cleo init" << std::endl;

    Debug::AddLine(1, 0);
    auto playerActor = CleoFunctions::GET_PLAYER_ACTOR(0);

    //models

    Log::Level(LOG_LEVEL::LOG_BOTH) << "Loading models..." << std::endl;

    RequestModelsToLoad();

    Log::Level(LOG_LEVEL::LOG_BOTH) << "Showing credits" << std::endl;

    //credits

    ShowCredits();

    if(ModConfig::EnableModWhenGameStarts)
    {
        ToggleMod(true);
    }

    //

    if(m_DevModeEnabled)
    {
        ToggleMod(true);

        //WindowRadio::ToggleRadio(true);

        int modelId = 598;
        auto spawnPosition = GetPedPositionWithOffset(playerActor, CVector(0, 4.0f, 0));
        auto vehicles = Vehicles::GetAllCarsInSphere(spawnPosition, 20.0f);
        bool hasVehicle = false;
        for(auto vehicle : vehicles)
        {
            if(vehicle->modelId == modelId)
            {
                hasVehicle = true;
                break;
            }
        }
        if(!hasVehicle)
        {
            auto carHandle = CleoFunctions::CREATE_CAR_AT(modelId, spawnPosition.x, spawnPosition.y, spawnPosition.z);
            CleoFunctions::SET_CAR_DOOR_STATUS(carHandle, 1);
            //CleoFunctions::ENABLE_CAR_SIREN(carHandle, true); //annoying
        }

        CleoFunctions::CHANGE_PLAYER_MODEL_TO(0, 280);

        ModConfig::CreateTestOptionsInRadioMenu = true;
    }

    if(ModConfig::StartGameWithRadio)
    {
        if(!Ped::PedHasWeaponId(playerActor, 10))
        {
            CleoFunctions::GIVE_ACTOR_WEAPON(playerActor, 10, 1);
        }
    }

    //


    //

    /*
    //test audio
    std::string audiosPath = ModConfig::GetConfigFolder() + "/audios/";
    auto audioStream = SoundSystem::LoadStream(audiosPath + "/ht.wav", false);
    Log::Level(LOG_LEVEL::LOG_BOTH) << "audioStream: " << audioStream << std::endl;
    audioStream->Play();
    */
}

void Mod::RequestModelsToLoad()
{
    AddModelToLoad(596); //copcarla
    AddModelToLoad(280); //ls

    AddModelToLoad(597); //copcarsf
    AddModelToLoad(281); //sf

    AddModelToLoad(598); //copcarvg
    AddModelToLoad(282); //lv

    AddModelToLoad(599); //ranger
    AddModelToLoad(283); //csher

    AddModelToLoad(523); //copbike
    AddModelToLoad(284); //lapdm1

    AddModelToLoad(490); //fbiranch
    AddModelToLoad(286); //fbi

    AddModelToLoad(497); //police maverick

    AddModelToLoad(525); //towtruck
    AddModelToLoad(50); //wmymech

    AddModelToLoad(416); //ambulance
    AddModelToLoad(274); //laemt1

    AddModelToLoad(442); //romero
    AddModelToLoad(70); //laemt1

    AddModelToLoad(528); //fbitruck
    AddModelToLoad(288); //dsher

    AddModelToLoad(601); //swat
    AddModelToLoad(285); //swatvan

    //skins
    for(auto skin : Skins::m_Skins)
    {
        AddModelToLoad(skin.modelId);
    }

    for(auto skin : PoliceDepartment::m_PartnerSkins)
    {
        AddModelToLoad(skin.pedModelId);
    }

    //stolen vehicles
    for(auto id : Callouts::m_StolenVehicleIds)
    {
        AddModelToLoad(id);
    }
    for(auto id : Callouts::m_StolenTruckIds)
    {
        AddModelToLoad(id);
    }

    //weapons
    AddModelToLoad(335); //knife
    AddModelToLoad(367); //camera

    for(auto weapon : PoliceDepartment::m_Weapons)
    {
        AddModelToLoad(weapon.weaponModelId);
    }

    //objects
    AddModelToLoad(1459); //barrier
    AddModelToLoad(2899); //spikes
    AddModelToLoad(2328); //small box

    //pickups
    //https://www.open.mp/docs/scripting/resources/pickupids
    //AddModelToLoad(1210); //Briefcase
    //AddModelToLoad(1239); //Information
    //AddModelToLoad(1242); //Body armour
    //AddModelToLoad(1314); //Two-player (crashes for Leonardo Alves)

    for(auto base : PoliceDepartment::m_Bases)
    {
        AddModelToLoad(base->m_PickupDuty->pickupModelId);
        AddModelToLoad(base->m_PickupEquipment->pickupModelId);
        AddModelToLoad(base->m_PickupPartner->pickupModelId);
    }
    
    LoadRequestedModels([] () {
        Log::Level(LOG_LEVEL::LOG_BOTH) << "Mod: Models loaded!" << std::endl;
    });
}

void Mod::LoadRequestedModels(std::function<void()> callback)
{
    Log::Level(LOG_LEVEL::LOG_BOTH) << "Mod: load requested models" << std::endl;

    CleoFunctions::LOAD_REQUESTED_MODELS();

    Log::Level(LOG_LEVEL::LOG_BOTH) << "AddWaitForFunction" << std::endl;

    CleoFunctions::AddWaitForFunction([] () {
        return CheckModelsLoaded();
    }, [callback] () {
        callback();
    });
}

void Mod::AddModelToLoad(int modelId)
{
    Log::Level(LOG_LEVEL::LOG_BOTH) << "Mod: loading model " << modelId << std::endl;

    modelsToLoad.push_back(modelId);

    CleoFunctions::LOAD_MODEL(modelId);

    /*
    CleoFunctions::AddWaitForFunction([modelId] () {
        return CleoFunctions::MODEL_AVAILABLE(modelId);
    }, [modelId] () {
        Log::Level(LOG_LEVEL::LOG_BOTH) << "Mod: Model " << modelId << " loaded!" << std::endl;
    });
    */
}

bool Mod::CheckModelsLoaded()
{
    if(modelsToLoad.size() == 0) return true;

    std::vector<int> newLoadedModels;
    for(auto modelId : modelsToLoad)
    {
        if(CleoFunctions::MODEL_AVAILABLE(modelId))
        {
            newLoadedModels.push_back(modelId);
            
            Log::Level(LOG_LEVEL::LOG_BOTH) << "Model " << modelId << " has been loaded" << std::endl;
        }
    }

    for(auto modelId : newLoadedModels)
    {
        auto it = std::find(modelsToLoad.begin(), modelsToLoad.end(), modelId);
        modelsToLoad.erase(it);

        //loadedModels.push_back(modelId);
    }

    return false;
}

bool Mod::CalculateProbability(float chance)
{
    int i = GetRandomNumber(0, 100);
    return i <= (int)(chance * 100.0f);
}

void Mod::ProcessMenuButtons(int dt)
{
    if(ModConfig::EnableTestMenu)
    {
        //test menu, 2 and 8 (LEFT, --, RIGHT)
        if (Input::GetTouchIdState(2) && Input::GetTouchIdState(8))
        {
            if (Input::GetTouchIdPressTime(8) > 500)
            {
                WindowTest::Create();
            }
        }
    }

    //test menu, 5 and 6
    if (Input::GetTouchIdState(6) && Input::GetTouchIdState(5))
    {
        if (Input::GetTouchIdPressTime(6) > 500)
        {
            
        }
    }
}

CVector Mod::GetCarPositionWithOffset(int hVehicle, CVector offset)
{
    float x = 0, y = 0, z = 0;
    CleoFunctions::STORE_COORDS_FROM_CAR_WITH_OFFSET(hVehicle, offset.x, offset.y, offset.z, &x, &y, &z);

    return CVector(x, y, z);
}

CVector Mod::GetCarPosition(int hVehicle)
{
    return GetCarPositionWithOffset(hVehicle, CVector(0, 0, 0));
}

CVector Mod::GetPedPositionWithOffset(int hPed, CVector offset)
{
    float x = 0, y = 0, z = 0;
    CleoFunctions::STORE_COORDS_FROM_ACTOR_WITH_OFFSET(hPed, offset.x, offset.y, offset.z, &x, &y, &z);

    return CVector(x, y, z);
}

CVector Mod::GetPedPosition(int hPed)
{
    return GetPedPositionWithOffset(hPed, CVector(0, 0, 0));
}

int Mod::GetPlayerActor()
{
    return CleoFunctions::GET_PLAYER_ACTOR(0);
}

double Mod::DistanceFromPed(int hPed, CVector position)
{
    auto pedPosition = GetPedPosition(hPed);
    auto distance = DistanceBetweenPoints(pedPosition, position);
    return distance;
}

bool Mod::IsActorAliveAndDefined(int hPed)
{
    return CleoFunctions::ACTOR_DEFINED(hPed) && !CleoFunctions::ACTOR_DEAD(hPed);
}

int Mod::GetVehiclePedIsUsing(int hPed)
{
    if(!CleoFunctions::IS_CHAR_IN_ANY_CAR(hPed)) return 0;

    return CleoFunctions::ACTOR_USED_CAR(hPed);
}

void Mod::ToggleMod(bool enabled)
{
    Log::Level(LOG_LEVEL::LOG_BOTH) << "Toggle mod: " << (enabled ? "Enabled" : "Disabled") << std::endl;

    m_Enabled = enabled;

    //auto playerActor = CleoFunctions::GET_PLAYER_ACTOR(0);

    if(enabled)
    {
        CleoFunctions::SET_PLAYER_IGNORED_BY_COPS(0, true);
        CleoFunctions::SET_MAX_WANTED_LEVEL_TO(0);

        ShowCredits();
    } else {
        CleoFunctions::SET_PLAYER_IGNORED_BY_COPS(0, false);
        CleoFunctions::SET_MAX_WANTED_LEVEL_TO(6);
    }
    CleoFunctions::SET_PLAYER_WANTED_LEVEL(0, 0);
}

void Mod::ShowCredits()
{
    CleoFunctions::SHOW_TEXT_BOX("MPFX140"); //mod policia credits
}

/*
if(CleoFunctions::IS_CHAR_IN_ANY_CAR(GetPlayerActor()) && !appliedTest)
{
    appliedTest = true;

    auto carHandle = CleoFunctions::ACTOR_USED_CAR(GetPlayerActor());

    auto vehicle = Vehicles::GetVehicleByHandle(carHandle);
    auto pVehicle = vehicle->pVehicle;

    Log::Level(LOG_LEVEL::LOG_BOTH) << "placement: " << CVectorToString(pVehicle->GetPlacement()->pos) << std::endl;
    Log::Level(LOG_LEVEL::LOG_BOTH) << "matrix: " << CVectorToString(pVehicle->GetMatrix()->at) << std::endl;


    Log::Level(LOG_LEVEL::LOG_BOTH) << "pos: " << CVectorToString(pVehicle->m_placement.pos) << std::endl;

    Log::Level(LOG_LEVEL::LOG_BOTH) << "at: " << CVectorToString(pVehicle->m_matrix->at) << std::endl;

    Log::Level(LOG_LEVEL::LOG_BOTH) << "m_pRwClump: " << pVehicle->m_pRwClump << std::endl;

    auto clump = pVehicle->m_pRwClump;

    RpClumpForAllAtomics(clump, [](RpAtomic* atomic, void* data) {
        Log::Level(LOG_LEVEL::LOG_BOTH) << "atomic: " << atomic << std::endl;

        if (atomic->geometry)
        {
            auto geometry = atomic->geometry;

            
            RpGeometryForAllMaterials(geometry, [](RpMaterial* material, void* data) {
                
                Log::Level(LOG_LEVEL::LOG_BOTH) << "material: " << material << std::endl;

                material->color = { 255, 0, 0, 255 };

                return material;
            }, 0);
            
        }

        return atomic;
    }, (void*)((uint32_t)(0)));
}
*/