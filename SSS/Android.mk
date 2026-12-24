LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_CPP_EXTENSION := .cpp .cc
LOCAL_CPP_FEATURES += exceptions
LOCAL_MODULE    := SSS
LOCAL_SRC_FILES := main.cpp \
    SSS.cpp \
    ../DaniloSource/ModPolicia/json_reader.cpp \
    ../DaniloSource/ModPolicia/json_value.cpp \
    ../DaniloSource/ModPolicia/json_writer.cpp \
    ../DaniloSource/ModPolicia/iniconfig/INIFile.cpp \
    ../DaniloSource/ModPolicia/iniconfig/INISection.cpp \
    ../DaniloSource/ModPolicia/mod/logger.cpp \
    ../DaniloSource/ModPolicia/mod/config.cpp \
    ../DaniloSource/ModPolicia/Log.cpp \
    ../DaniloSource/ModPolicia/Mod.cpp \
    ../DaniloSource/ModPolicia/menu/Draw.cpp \
    ../DaniloSource/ModPolicia/menu/Menu.cpp \
    ../DaniloSource/ModPolicia/menu/Item.cpp \
    ../DaniloSource/ModPolicia/menu/Window.cpp \
    ../DaniloSource/ModPolicia/Input.cpp \
    ../DaniloSource/ModPolicia/windows/WindowTest.cpp \
    ../DaniloSource/ModPolicia/CleoFunctions.cpp \
    ../DaniloSource/ModPolicia/Widgets.cpp \
    ../DaniloSource/ModPolicia/Ped.cpp \
    ../DaniloSource/ModPolicia/Peds.cpp \
    ../DaniloSource/ModPolicia/Pullover.cpp \
    ../DaniloSource/ModPolicia/windows/WindowDocument.cpp \
    ../DaniloSource/ModPolicia/InventoryItem.cpp \
    ../DaniloSource/ModPolicia/Inventory.cpp \
    ../DaniloSource/ModPolicia/windows/WindowFrisk.cpp \
    ../DaniloSource/ModPolicia/windows/WindowPullover.cpp \
    ../DaniloSource/ModPolicia/Vehicle.cpp \
    ../DaniloSource/ModPolicia/Vehicles.cpp \
    ../DaniloSource/ModPolicia/Chase.cpp \
    ../DaniloSource/ModPolicia/ModConfig.cpp \
    ../DaniloSource/ModPolicia/windows/WindowBackup.cpp \
    ../DaniloSource/ModPolicia/Callouts.cpp \
    ../DaniloSource/ModPolicia/windows/WindowCarMenu.cpp \
    ../DaniloSource/ModPolicia/Scorch.cpp \
    ../DaniloSource/ModPolicia/Backup.cpp \
    ../DaniloSource/ModPolicia/windows/WindowTicket.cpp \
    ../DaniloSource/ModPolicia/SoundSystem.cpp \
    ../DaniloSource/ModPolicia/Locations.cpp \
    ../DaniloSource/ModPolicia/Ambulance.cpp \
    ../DaniloSource/ModPolicia/windows/WindowRadio.cpp \
    ../DaniloSource/ModPolicia/Pickup.cpp \
    ../DaniloSource/ModPolicia/PoliceDepartment.cpp \
    ../DaniloSource/ModPolicia/windows/WindowPD_Menu.cpp \
    ../DaniloSource/ModPolicia/audiosystem.cpp \
    ../DaniloSource/ModPolicia/Trunk.cpp \
    ../DaniloSource/ModPolicia/TrunkData.cpp \
    ../DaniloSource/ModPolicia/windows/WindowTrunk.cpp \
    ../DaniloSource/ModPolicia/Stats.cpp \
    ../DaniloSource/ModPolicia/ModPolicia.cpp \
    ../DaniloSource/ModPolicia/systems/Dialog.cpp \
    ../DaniloSource/ModPolicia/systems/Skins.cpp \
    ../DaniloSource/ModPolicia/systems/Names.cpp \
    ../DaniloSource/ModPolicia/Debug.cpp \
    ../DaniloSource/ModPolicia/systems/Camera.cpp \
    ../DaniloSource/ModPolicia/systems/Base.cpp
LOCAL_CFLAGS += -O2 -mfloat-abi=softfp -DNDEBUG -std=c++17
LOCAL_C_INCLUDES += ../DaniloSource/include ../DaniloSource/ModPolicia
LOCAL_LDLIBS += -llog
include $(BUILD_SHARED_LIBRARY)