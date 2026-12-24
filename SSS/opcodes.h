#pragma once
#include <cstdint>
#include "../include/cleo.h"
#include "SSS.h"
#include "Input.h"
extern cleo_ifs_t* g_cleo;
#define SSS_PROCESS 0x0F20
#define SSS_GET_DRAW 0x0F21
#define SSS_TOUCH 0x0F22
#define SSS_LOG 0x0F23
#define SSS_READ(h) reinterpret_cast<cleo_ifs_t::data_t*>(g_cleo->ReadParam(h))
#define SSS_VAR(h) reinterpret_cast<cleo_ifs_t::data_t*>(g_cleo->GetPointerToScriptVar(h))
