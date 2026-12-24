LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_CPP_EXTENSION := .cpp .cc
LOCAL_CPP_FEATURES += exceptions
LOCAL_MODULE := SSS

# Menu-only build: Danilo's original menu engine + SSS's own menu content.
# Police gameplay, police configuration, audio hooks and gameplay hooks are not compiled.
LOCAL_SRC_FILES := \
    main.cpp \
    SSS.cpp \
    Input.cpp \
    Port/Mod.cpp \
    Plugin/Log.cpp \
    Plugin/menu/Draw.cpp \
    Plugin/menu/Menu.cpp \
    Plugin/menu/Item.cpp \
    Plugin/menu/Window.cpp

LOCAL_CFLAGS += -O2 -mfloat-abi=softfp -DNDEBUG -std=c++17
LOCAL_C_INCLUDES += $(LOCAL_PATH)/../include $(LOCAL_PATH)/Plugin $(LOCAL_PATH)
LOCAL_LDLIBS += -llog -ldl
include $(BUILD_SHARED_LIBRARY)
