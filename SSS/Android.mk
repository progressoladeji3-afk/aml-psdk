LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_CPP_EXTENSION := .cpp
LOCAL_CPP_FEATURES += exceptions
LOCAL_MODULE := SSS
LOCAL_SRC_FILES := main.cpp pch.cpp Log.cpp Input.cpp SSS.cpp ../DaniloSource/ModPolicia/menu/Draw.cpp ../DaniloSource/ModPolicia/menu/Menu.cpp ../DaniloSource/ModPolicia/menu/Item.cpp ../DaniloSource/ModPolicia/menu/Window.cpp
LOCAL_CFLAGS += -O2 -mfloat-abi=softfp -DNDEBUG -std=c++17
LOCAL_CPPFLAGS += -std=c++17
LOCAL_C_INCLUDES += $(LOCAL_PATH) $(LOCAL_PATH)/../include $(LOCAL_PATH)/../DaniloSource/ModPolicia $(LOCAL_PATH)/../ModPolicia
LOCAL_LDLIBS += -llog -ldl
include $(BUILD_SHARED_LIBRARY)
