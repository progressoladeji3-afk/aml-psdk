LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := SSS
LOCAL_CPP_EXTENSION := .cpp
LOCAL_CPP_FEATURES += exceptions
LOCAL_SRC_FILES := main.cpp SSSMenu.cpp SSSRender.cpp ../DaniloSource/ModPolicia/mod/logger.cpp
LOCAL_CFLAGS += -O2 -mfloat-abi=softfp -DNDEBUG -std=c++17
LOCAL_C_INCLUDES += $(LOCAL_PATH)/../DaniloSource/include $(LOCAL_PATH)/../DaniloSource/ModPolicia
LOCAL_LDLIBS += -llog -ldl
include $(BUILD_SHARED_LIBRARY)
