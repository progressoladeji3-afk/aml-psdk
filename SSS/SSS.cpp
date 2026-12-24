#include "pch.h"
#include "SSS.h"
#include "Log.h"
#include "Input.h"
#include "../DaniloSource/ModPolicia/menu/Menu.h"
#include "../DaniloSource/ModPolicia/menu/Draw.h"

static bool g_initialized=false;
static bool g_available=true;
static bool g_identityVerified=true;
static bool g_protectiveDetail=false;
static bool g_surveillance=false;
static bool g_securePerimeter=false;
static bool g_transportSecurity=false;
static bool g_radioEnabled=true;
static bool g_dispatchLinked=false;
static bool g_statusAlerts=true;
static int g_radioChannel=0;

static void Notify(int messageId) {
 if(g_statusAlerts) Menu::ShowPopup(messageId,0,0,2200,240.0f);
}
static Window* AddPage(int title) {
 Window* page=Menu::AddWindow(title,Menu::m_MainWindow);
 page->width=260.0f;
 page->position={385.0f,105.0f};
 page->showPageControls=true;
 page->maxItemsPerPage=5;
 page->btnBack->onClick=[page](){page->GoToPrevWindow();};
 return page;
}
static void BuildProfile() {
 Window* p=AddPage(1010);
 p->AddText(1110);
 auto* available=p->AddCheckbox(1111,&g_available);
 available->onValueChange=[](){Notify(g_available?1190:1191);};
 auto* verified=p->AddCheckbox(1112,&g_identityVerified);
 verified->onValueChange=[](){Notify(g_identityVerified?1192:1193);};
 p->AddText(1113);
}
static void BuildOperations() {
 Window* p=AddPage(1020);
 auto* protection=p->AddCheckbox(1210,&g_protectiveDetail);
 protection->onValueChange=[](){Notify(g_protectiveDetail?1290:1291);};
 auto* surveillance=p->AddCheckbox(1211,&g_surveillance);
 surveillance->onValueChange=[](){Notify(g_surveillance?1292:1293);};
 auto* perimeter=p->AddCheckbox(1212,&g_securePerimeter);
 perimeter->onValueChange=[](){Notify(g_securePerimeter?1294:1295);};
 auto* transport=p->AddCheckbox(1213,&g_transportSecurity);
 transport->onValueChange=[](){Notify(g_transportSecurity?1296:1297);};
 auto* clear=p->AddButton(1214);
 clear->onClick=[](){
  g_protectiveDetail=false;g_surveillance=false;g_securePerimeter=false;g_transportSecurity=false;
  Notify(1298);
 };
}
static void BuildCommunications() {
 Window* p=AddPage(1030);
 auto* radio=p->AddCheckbox(1310,&g_radioEnabled);
 radio->onValueChange=[](){Notify(g_radioEnabled?1390:1391);};
 auto* dispatch=p->AddCheckbox(1311,&g_dispatchLinked);
 dispatch->onValueChange=[](){Notify(g_dispatchLinked?1392:1393);};
 auto* channel=p->AddOptions(1312);
 channel->AddOption(1313,1,0);
 channel->AddOption(1314,2,0);
 channel->AddOption(1315,3,0);
 channel->AddOption(1316,4,0);
 channel->onValueChange=[channel](){g_radioChannel=channel->optionsValue;Notify(1394+g_radioChannel);};
}
static void BuildSettings() {
 Window* p=AddPage(1040);
 auto* theme=p->AddOptions(1410);
 theme->AddOption(1411,0,0);
 theme->AddOption(1412,0,0);
 theme->optionsValue=Menu::m_StyleId;
 theme->onValueChange=[theme](){Menu::m_StyleId=theme->optionsValue;Notify(1490+Menu::m_StyleId);};
 auto* alerts=p->AddCheckbox(1413,&g_statusAlerts);
 alerts->onValueChange=[](){if(g_statusAlerts)Notify(1492);};
 auto* reset=p->AddButton(1414);
 reset->onClick=[](){
  g_available=true;g_identityVerified=true;g_protectiveDetail=false;g_surveillance=false;
  g_securePerimeter=false;g_transportSecurity=false;g_radioEnabled=true;g_dispatchLinked=false;
  g_radioChannel=0;Menu::m_StyleId=0;Notify(1493);
 };
}
void SSS::Init() {
 if(g_initialized)return;
 Menu::m_StyleId=0;
 Menu::m_MenuOffset={0.0f,0.0f};
 Menu::m_MainWindow->width=260.0f;
 Menu::m_MainWindow->position={385.0f,105.0f};
 Menu::m_MainWindow->titleGtxId=1000;
 Menu::m_MainWindow->showTitle=false;
 Menu::m_MainWindow->showPageControls=false;
 Menu::m_MainWindow->maxItemsPerPage=5;
 Menu::m_MainWindow->AddText(1000);
 auto* profile=Menu::m_MainWindow->AddButton(1001);
 profile->onClick=BuildProfile;
 auto* operations=Menu::m_MainWindow->AddButton(1002);
 operations->onClick=BuildOperations;
 auto* communications=Menu::m_MainWindow->AddButton(1003);
 communications->onClick=BuildCommunications;
 auto* settings=Menu::m_MainWindow->AddButton(1004);
 settings->onClick=BuildSettings;
 g_initialized=true;
 Log::Level(LOG_BOTH)<<"SSS menu initialised"<<std::endl;
}
void SSS::Update(int dt) {
 if(!g_initialized)Init();
 if(dt<0)dt=0;
 if(dt>100)dt=100;
 for(auto* item:Draw::m_DrawItems)delete item;
 Draw::m_DrawItems.clear();
 Input::Update((float)dt);
 Menu::Update(dt);
 Menu::Draw();
}
bool SSS::IsInitialized(){return g_initialized;}
