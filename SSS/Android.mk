LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_CPP_EXTENSION := .cpp .cc
LOCAL_CPP_FEATURES += exceptions
LOCAL_MODULE := SSS
LOCAL_SRC_FILES := \
    Plugin/main.cpp \
    Plugin/json_reader.cpp Plugin/json_value.cpp Plugin/json_writer.cpp \
    Plugin/iniconfig/INIFile.cpp Plugin/iniconfig/INISection.cpp \
    Plugin/mod/logger.cpp Plugin/mod/config.cpp \
    Plugin/Log.cpp Plugin/Mod.cpp \
    Plugin/menu/Draw.cpp Plugin/menu/Menu.cpp Plugin/menu/Item.cpp Plugin/menu/Window.cpp \
    Plugin/Input.cpp Plugin/windows/WindowTest.cpp Plugin/CleoFunctions.cpp Plugin/Widgets.cpp \
    Plugin/Ped.cpp Plugin/Peds.cpp Plugin/Pullover.cpp Plugin/windows/WindowDocument.cpp \
    Plugin/InventoryItem.cpp Plugin/Inventory.cpp Plugin/windows/WindowFrisk.cpp \
    Plugin/windows/WindowPullover.cpp Plugin/Vehicle.cpp Plugin/Vehicles.cpp Plugin/Chase.cpp \
    Plugin/ModConfig.cpp Plugin/windows/WindowBackup.cpp Plugin/Callouts.cpp \
    Plugin/windows/WindowCarMenu.cpp Plugin/Scorch.cpp Plugin/Backup.cpp \
    Plugin/windows/WindowTicket.cpp Plugin/SoundSystem.cpp Plugin/Locations.cpp \
    Plugin/Ambulance.cpp Plugin/windows/WindowRadio.cpp Plugin/Pickup.cpp \
    Plugin/PoliceDepartment.cpp Plugin/windows/WindowPD_Menu.cpp Plugin/audiosystem.cpp \
    Plugin/Trunk.cpp Plugin/TrunkData.cpp Plugin/windows/WindowTrunk.cpp Plugin/Stats.cpp \
    Plugin/ModPolicia.cpp Plugin/systems/Dialog.cpp Plugin/systems/Skins.cpp \
    Plugin/systems/Names.cpp Plugin/Debug.cpp Plugin/systems/Camera.cpp Plugin/systems/Base.cpp
LOCAL_CFLAGS += -O2 -mfloat-abi=softfp -DNDEBUG -std=c++17
LOCAL_C_INCLUDES += $(LOCAL_PATH)/../include $(LOCAL_PATH)/Plugin
LOCAL_LDLIBS += -llog -ldl
include $(BUILD_SHARED_LIBRARY)
