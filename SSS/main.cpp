#include "pch.h"
#include "SSS.h"
#include "Log.h"
#include "opcodes.h"
#include "../DaniloSource/ModPolicia/menu/Draw.h"
#include "../DaniloSource/ModPolicia/menu/Menu.h"
#include "../DaniloSource/ModPolicia/menu/eDrawInfoType.h"
#include "mod/amlmod.h"
#include "ibass.h"
#include "isautils.h"
#include <cerrno>
MYMOD(com.zylverse.secretservicesystem, SecretServiceSystem, 0.1.0, Zylverse)
BEGIN_DEPLIST()
 ADD_DEPENDENCY(net.rusjj.aml)
 ADD_DEPENDENCY(net.rusjj.cleolib)
 ADD_DEPENDENCY(net.rusjj.gtasa.utils)
 ADD_DEPENDENCY(net.rusjj.basslib)
END_DEPLIST()
cleo_ifs_t* g_cleo=nullptr;
ISAUtils* g_sautils=nullptr;
IBASS* g_bass=nullptr;
CVector2D* m_vecCachedPos=nullptr;
int (*ScreenGetWidth)()=nullptr;
int (*ScreenGetHeight)()=nullptr;
static bool g_readyToastShown=false;
static bool g_drawOpcodeSeen=false;
static bool g_touchOpcodeSeen=false;
static void SSSLog(const char* message){ if(g_cleo && g_cleo->PrintToCleoLog) g_cleo->PrintToCleoLog(message); }
extern "C" void OnModPreLoad(){
 if(!aml) return;
 const char* base=aml->GetConfigPath();
 if(!base || !*base) return;
 std::string folder=std::string(base)+"/SecretServiceSystem";
 if(mkdir(folder.c_str(),0775)!=0 && errno!=EEXIST) return;
 std::string file=folder+"/settings.ini";
 std::ifstream in(file.c_str());
 if(!in.good()){ std::ofstream out(file.c_str()); out << "[General]\\nmenu_enabled=1\\nmenu_offset_x=-195\\ndeep_log=1\\n"; }
 SSSLog("SSS: configuration folder ready");
}
static void OpProcess(void* h,uint32_t*,uint16_t,const char*){
 int dt=SSS_READ(h)->i;
 SSS::Update(dt);
 // This opcode is called by the CLEO loop only after its player-ready gate.
 // Show the startup notification once, after gameplay has actually begun.
 if(!g_readyToastShown && aml){
  aml->ShowToast(false,"Secret Service System loaded");
  g_readyToastShown=true;
 }
}
static void OpDraw(void* h,uint32_t*,uint16_t,const char*){
 if(!g_drawOpcodeSeen){g_drawOpcodeSeen=true;SSSLog("SSS: draw opcode reached");}
 int type=SSS_READ(h)->i;int id=SSS_READ(h)->i;auto out=SSS_VAR(h);if(!out)return;
 if(type==AMOUNT_OF_DRAWITEMS){out->i=(int)Draw::m_DrawItems.size();return;}
 if(type==MENU_OFFSET_X){out->f=Menu::m_MenuOffset.x;return;}
 if(id<0||(size_t)id>=Draw::m_DrawItems.size()){out->i=0;return;}
 auto*d=Draw::m_DrawItems[id];if(!d){out->i=0;return;}
 switch((eDrawInfoType)type){
 case TYPE:out->i=(int)d->type;break;case POS_X:out->f=d->pos.x+d->size.x/2.0f;break;
 case POS_Y:out->f=d->pos.y+d->size.y/2.0f;break;case SIZE_X:out->f=d->size.x;break;
 case SIZE_Y:out->f=d->size.y;break;case COLOR_R:out->i=d->color.r;break;
 case COLOR_G:out->i=d->color.g;break;case COLOR_B:out->i=d->color.b;break;
 case COLOR_A:out->i=d->color.a;break;case GXT_ID:out->i=d->gxtId;break;
 case NUM_1:out->i=d->num1;break;case NUM_2:out->i=d->num2;break;
 case ALIGN:out->i=(int)d->textAlign;break;case SPRITE_ID:out->i=d->spriteId;break;
 default:out->i=0;break;
 }
}
static void OpTouch(void*h,uint32_t*,uint16_t,const char*){if(!g_touchOpcodeSeen){g_touchOpcodeSeen=true;SSSLog("SSS: touch opcode reached");} int id=SSS_READ(h)->i;int state=SSS_READ(h)->i;Input::SetTouchState(id,state==1);}
static void OpLog(void*h,uint32_t*,uint16_t,const char*){int stage=SSS_READ(h)->i; char message[96]; std::snprintf(message,sizeof(message),"SSS: CLEO stage %d",stage); SSSLog(message);}
extern "C" void OnModLoad(){
 g_cleo=(cleo_ifs_t*)GetInterface("CLEO");
 g_sautils=(ISAUtils*)GetInterface("SAUtils");
 g_bass=(IBASS*)GetInterface("BASS");
 if(!g_cleo){if(aml)aml->ShowToast(true,"SSS: CLEO interface unavailable");return;}
 bool p=g_cleo->RegisterOpcode(SSS_PROCESS,OpProcess) && g_cleo->RegisterOpcodeFunction("PROCESS_SECRET_SERVICE_LIB",OpProcess);
 bool d=g_cleo->RegisterOpcode(SSS_GET_DRAW,OpDraw) && g_cleo->RegisterOpcodeFunction("GET_SSS_DRAW_ITEM_INFO",OpDraw);
 bool t=g_cleo->RegisterOpcode(SSS_TOUCH,OpTouch) && g_cleo->RegisterOpcodeFunction("SEND_SSS_TOUCH_STATE",OpTouch);
 bool l=g_cleo->RegisterOpcode(SSS_LOG,OpLog) && g_cleo->RegisterOpcodeFunction("ADD_SSS_LOG_MESSAGE",OpLog);
 SSSLog(p?"SSS: process opcode registered":"SSS ERROR: process opcode registration failed");
 SSSLog(d?"SSS: draw opcode registered":"SSS ERROR: draw opcode registration failed");
 SSSLog(t?"SSS: touch opcode registered":"SSS ERROR: touch opcode registration failed");
 SSSLog(l?"SSS: log opcode registered":"SSS ERROR: log opcode registration failed");
 void*game=aml?aml->GetLibHandle("libGTASA.so"):nullptr;
 if(game){
  m_vecCachedPos=(CVector2D*)aml->GetSym(game,"_ZN15CTouchInterface14m_vecCachedPosE");
  ScreenGetWidth=(int(*)())aml->GetSym(game,"_Z17OS_ScreenGetWidthv");
  ScreenGetHeight=(int(*)())aml->GetSym(game,"_Z18OS_ScreenGetHeightv");
 }
 SSS::Init();
}
extern "C" void OnModUnload(){}
