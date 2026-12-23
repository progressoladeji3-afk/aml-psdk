LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE := SecretServiceCareer
LOCAL_SRC_FILES := main.cpp aml-src/mod/logger.cpp
LOCAL_CXXFLAGS += -O2 -mfloat-abi=softfp -DNDEBUG -std=c++17
LOCAL_C_INCLUDES += $(LOCAL_PATH)/aml-src
LOCAL_LDLIBS += -llog

include $(BUILD_SHARED_LIBRARY)
