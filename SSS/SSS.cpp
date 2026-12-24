#include "pch.h"
#include "SSS.h"
#include "Log.h"
#include "Input.h"
#include "../DaniloSource/ModPolicia/menu/Menu.h"
#include "../DaniloSource/ModPolicia/menu/Draw.h"

static bool g_initialized=false;
static bool g_applicationSubmitted=false;
static bool g_onDuty=false;
static bool g_assignmentActive=false;
static bool g_operationsSupport=true;
static bool g_dispatchServices=true;
static bool g_vehicleRequests=false;
static bool g_firearmsQualified=false;
static bool g_drivingQualified=false;
static bool g_firstAidQualified=false;
static bool g_statusAlerts=true;
static int g_recruitmentTrack=0;
static int g_careerGrade=0;
static int g_assignmentType=0;

static void Notify(int id) {
 if(g_statusAlerts) Menu::ShowPopup(id,0,0,2400,250.0f);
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
static void BuildRecruitment() {
 Window* p=AddPage(1010);
 p->AddText(1110);
 auto* apply=p->AddCheckbox(1111,&g_applicationSubmitted);
 apply->onValueChange=[](){Notify(g_applicationSubmitted?1910:1911);};
 auto* track=p->AddOptions(1112);
 track->AddOption(1113,1,0);
 track->AddOption(1114,2,0);
 track->AddOption(1115,3,0);
 track->optionsValue=g_recruitmentTrack;
 track->onValueChange=[track](){g_recruitmentTrack=track->optionsValue;Notify(1912);};
 p->AddText(1116);
}
static void BuildCareer() {
 Window* p=AddPage(1020);
 p->AddText(1210);
 auto* grade=p->AddOptions(1211);
 grade->AddOption(1212,1,0);
 grade->AddOption(1213,2,0);
 grade->AddOption(1214,3,0);
 grade->AddOption(1215,4,0);
 grade->optionsValue=g_careerGrade;
 grade->onValueChange=[grade](){g_careerGrade=grade->optionsValue;Notify(1920);};
 auto* duty=p->AddCheckbox(1216,&g_onDuty);
 duty->onValueChange=[](){Notify(g_onDuty?1921:1922);};
}
static void BuildAssignment() {
 Window* p=AddPage(1030);
 p->AddText(1310);
 auto* type=p->AddOptions(1311);
 type->AddOption(1312,1,0);
 type->AddOption(1313,2,0);
 type->AddOption(1314,3,0);
 type->optionsValue=g_assignmentType;
 type->onValueChange=[type](){g_assignmentType=type->optionsValue;Notify(1930);};
 auto* active=p->AddCheckbox(1315,&g_assignmentActive);
 active->onValueChange=[](){Notify(g_assignmentActive?1931:1932);};
 auto* clear=p->AddButton(1316);
 clear->onClick=[](){g_assignmentActive=false;Notify(1933);};
}
static void BuildServices() {
 Window* p=AddPage(1040);
 p->AddText(1410);
 auto* ops=p->AddCheckbox(1411,&g_operationsSupport);
 ops->onValueChange=[](){Notify(g_operationsSupport?1940:1941);};
 auto* dispatch=p->AddCheckbox(1412,&g_dispatchServices);
 dispatch->onValueChange=[](){Notify(g_dispatchServices?1942:1943);};
 auto* vehicles=p->AddCheckbox(1413,&g_vehicleRequests);
 vehicles->onValueChange=[](){Notify(g_vehicleRequests?1944:1945);};
}
static void BuildTraining() {
 Window* p=AddPage(1050);
 p->AddText(1510);
 auto* firearms=p->AddCheckbox(1511,&g_firearmsQualified);
 firearms->onValueChange=[](){Notify(g_firearmsQualified?1950:1951);};
 auto* driving=p->AddCheckbox(1512,&g_drivingQualified);
 driving->onValueChange=[](){Notify(g_drivingQualified?1952:1953);};
 auto* firstAid=p->AddCheckbox(1513,&g_firstAidQualified);
 firstAid->onValueChange=[](){Notify(g_firstAidQualified?1954:1955);};
}
static void BuildSettings() {
 Window* p=AddPage(1060);
 p->AddText(1610);
 auto* alerts=p->AddCheckbox(1611,&g_statusAlerts);
 alerts->onValueChange=[](){if(g_statusAlerts)Notify(1960);};
 auto* reset=p->AddButton(1612);
 reset->onClick=[](){
  g_applicationSubmitted=false;g_onDuty=false;g_assignmentActive=false;
  g_operationsSupport=true;g_dispatchServices=true;g_vehicleRequests=false;
  g_firearmsQualified=false;g_drivingQualified=false;g_firstAidQualified=false;
  g_recruitmentTrack=0;g_careerGrade=0;g_assignmentType=0;
  Notify(1961);
 };
}
void SSS::Init() {
 if(g_initialized)return;
 Menu::m_StyleId=0;
 Menu::m_Styles[0].COLOR_BUTTON_DEFAULT=CRGBA(18,34,55,255);
 Menu::m_Styles[0].COLOR_BUTTON_SECONDARY=CRGBA(177,139,62,255);
 Menu::m_Styles[0].COLOR_TITLE_BOX=CRGBA(8,20,36,255);
 Menu::m_Styles[0].COLOR_BACKGROUND=CRGBA(10,24,42,245);
 Menu::m_MenuOffset={0.0f,0.0f};
 Menu::m_MainWindow->width=260.0f;
 Menu::m_MainWindow->position={385.0f,105.0f};
 Menu::m_MainWindow->showTitle=false;
 Menu::m_MainWindow->showPageControls=false;
 Menu::m_MainWindow->maxItemsPerPage=7;
 auto* heading=Menu::m_MainWindow->AddText(1000);
 heading->text->color=CRGBA(218,181,103,255);
 heading->box->size.y=27.0f;
 const int ids[6]={1001,1002,1003,1004,1005,1006};
 void(*builders[6])()={BuildRecruitment,BuildCareer,BuildAssignment,BuildServices,BuildTraining,BuildSettings};
 for(int i=0;i<6;i++){
  auto* button=Menu::m_MainWindow->AddButton(ids[i]);
  button->text->color=CRGBA(232,218,184,255);
  button->box->color=CRGBA(18,34,55,255);
  button->onClick=builders[i];
 }
 g_initialized=true;
 Log::Level(LOG_BOTH)<<"SSS Main Career Command initialised"<<std::endl;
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
