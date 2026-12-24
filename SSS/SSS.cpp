#include "pch.h"
#include "SSS.h"
#include "../DaniloSource/ModPolicia/Log.h"
#include "../DaniloSource/ModPolicia/Input.h"
#include "../DaniloSource/ModPolicia/menu/Menu.h"
#include "../DaniloSource/ModPolicia/menu/Draw.h"
#include "../DaniloSource/ModPolicia/mod/amlmod.h"

static bool g_initialized=false;
static bool g_menuOpen=false;
static Window* g_welcomeWindow=nullptr;
static const CVector2D g_floatingPos={20.0f,365.0f};
static const CVector2D g_floatingSize={190.0f,48.0f};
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

static std::string DataFilePath() {
 if(!aml)return std::string();
 const char* root=aml->GetDataPath();
 if(!root||!root[0])return std::string();
 return std::string(root)+"/SSS_Career.dat";
}
static void SaveCareerData() {
 const std::string path=DataFilePath();
 if(path.empty())return;
 std::ofstream out(path.c_str(),std::ios::out|std::ios::trunc);
 if(!out)return;
 out<<g_applicationSubmitted<<' '<<g_onDuty<<' '<<g_assignmentActive<<' '
    <<g_operationsSupport<<' '<<g_dispatchServices<<' '<<g_vehicleRequests<<' '
    <<g_firearmsQualified<<' '<<g_drivingQualified<<' '<<g_firstAidQualified<<' '
    <<g_statusAlerts<<' '<<g_recruitmentTrack<<' '<<g_careerGrade<<' '<<g_assignmentType;
}
static void LoadCareerData() {
 const std::string path=DataFilePath();
 if(path.empty())return;
 std::ifstream in(path.c_str());
 if(!in)return;
 in>>g_applicationSubmitted>>g_onDuty>>g_assignmentActive
   >>g_operationsSupport>>g_dispatchServices>>g_vehicleRequests
   >>g_firearmsQualified>>g_drivingQualified>>g_firstAidQualified
   >>g_statusAlerts>>g_recruitmentTrack>>g_careerGrade>>g_assignmentType;
 if(!in)return;
 g_recruitmentTrack=std::max(0,std::min(2,g_recruitmentTrack));
 g_careerGrade=std::max(0,std::min(3,g_careerGrade));
 g_assignmentType=std::max(0,std::min(2,g_assignmentType));
}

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
 apply->onValueChange=[](){Notify(g_applicationSubmitted?1910:1911);SaveCareerData();};
 auto* track=p->AddOptions(1112);
 track->AddOption(1113,1,0);
 track->AddOption(1114,2,0);
 track->AddOption(1115,3,0);
 track->optionsValue=g_recruitmentTrack;
 track->onValueChange=[track](){g_recruitmentTrack=track->optionsValue;Notify(1912);SaveCareerData();};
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
 grade->onValueChange=[grade](){g_careerGrade=grade->optionsValue;Notify(1920);SaveCareerData();};
 auto* duty=p->AddCheckbox(1216,&g_onDuty);
 duty->onValueChange=[](){Notify(g_onDuty?1921:1922);SaveCareerData();};
}
static void BuildAssignment() {
 Window* p=AddPage(1030);
 p->AddText(1310);
 auto* type=p->AddOptions(1311);
 type->AddOption(1312,1,0);
 type->AddOption(1313,2,0);
 type->AddOption(1314,3,0);
 type->optionsValue=g_assignmentType;
 type->onValueChange=[type](){g_assignmentType=type->optionsValue;Notify(1930);SaveCareerData();};
 auto* active=p->AddCheckbox(1315,&g_assignmentActive);
 active->onValueChange=[](){Notify(g_assignmentActive?1931:1932);SaveCareerData();};
 auto* clear=p->AddButton(1316);
 clear->onClick=[](){g_assignmentActive=false;Notify(1933);SaveCareerData();};
}
static void BuildServices() {
 Window* p=AddPage(1040);
 p->AddText(1410);
 auto* ops=p->AddCheckbox(1411,&g_operationsSupport);
 ops->onValueChange=[](){Notify(g_operationsSupport?1940:1941);SaveCareerData();};
 auto* dispatch=p->AddCheckbox(1412,&g_dispatchServices);
 dispatch->onValueChange=[](){Notify(g_dispatchServices?1942:1943);SaveCareerData();};
 auto* vehicles=p->AddCheckbox(1413,&g_vehicleRequests);
 vehicles->onValueChange=[](){Notify(g_vehicleRequests?1944:1945);SaveCareerData();};
}
static void BuildTraining() {
 Window* p=AddPage(1050);
 p->AddText(1510);
 auto* firearms=p->AddCheckbox(1511,&g_firearmsQualified);
 firearms->onValueChange=[](){Notify(g_firearmsQualified?1950:1951);SaveCareerData();};
 auto* driving=p->AddCheckbox(1512,&g_drivingQualified);
 driving->onValueChange=[](){Notify(g_drivingQualified?1952:1953);SaveCareerData();};
 auto* firstAid=p->AddCheckbox(1513,&g_firstAidQualified);
 firstAid->onValueChange=[](){Notify(g_firstAidQualified?1954:1955);SaveCareerData();};
}
static void BuildSettings() {
 Window* p=AddPage(1060);
 p->AddText(1610);
 auto* alerts=p->AddCheckbox(1611,&g_statusAlerts);
 alerts->onValueChange=[](){if(g_statusAlerts)Notify(1960);SaveCareerData();};
 auto* reset=p->AddButton(1612);
 reset->onClick=[](){
  g_applicationSubmitted=false;g_onDuty=false;g_assignmentActive=false;
  g_operationsSupport=true;g_dispatchServices=true;g_vehicleRequests=false;
  g_firearmsQualified=false;g_drivingQualified=false;g_firstAidQualified=false;
  g_recruitmentTrack=0;g_careerGrade=0;g_assignmentType=0;
  SaveCareerData();Notify(1961);
 };
}
static void CloseInterface() {
 Menu::m_MainWindow->visible=false;
 for(auto* window : Menu::m_Windows) {
  window->visible=false;
  window->canBeRemoved=true;
 }
 g_welcomeWindow=nullptr;
 g_menuOpen=false;
}
static void OpenWelcome() {
 if(g_menuOpen)return;
 g_menuOpen=true;
 g_welcomeWindow=Menu::AddWindow(1700,Menu::m_MainWindow);
 g_welcomeWindow->width=300.0f;
 g_welcomeWindow->position={365.0f,95.0f};
 g_welcomeWindow->showTitle=true;
 g_welcomeWindow->showPageControls=false;
 g_welcomeWindow->maxItemsPerPage=6;
 g_welcomeWindow->AddText(1710);
 g_welcomeWindow->AddText(1711);
 auto* accept=g_welcomeWindow->AddButton(1712);
 accept->onClick=[](){
  if(g_welcomeWindow){g_welcomeWindow->visible=false;g_welcomeWindow->RemoveThisWindow();g_welcomeWindow=nullptr;}
  Menu::m_MainWindow->visible=true;
 };
 auto* decline=g_welcomeWindow->AddButton(1713,CRGBA(95,35,35,255));
 decline->onClick=[](){CloseInterface();};
}
void SSS::Init() {
 if(g_initialized)return;
 LoadCareerData();
 Menu::m_StyleId=0;
 Menu::m_Styles[0].COLOR_BUTTON_DEFAULT=CRGBA(18,34,55,255);
 Menu::m_Styles[0].COLOR_BUTTON_SECONDARY=CRGBA(177,139,62,255);
 Menu::m_Styles[0].COLOR_TITLE_BOX=CRGBA(8,20,36,255);
 Menu::m_Styles[0].COLOR_BACKGROUND=CRGBA(10,24,42,245);
 Menu::m_MenuOffset={0.0f,0.0f};
 Menu::m_MainWindow->width=260.0f;
 Menu::m_MainWindow->position={385.0f,105.0f};
 Menu::m_MainWindow->visible=false;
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
 auto* close=Menu::m_MainWindow->AddButton(1007,CRGBA(95,35,35,255));
 close->onClick=[](){CloseInterface();};
 g_initialized=true;
 Log::Level(LOG_BOTH)<<"SSS Main Career Command initialised"<<std::endl;
}
void SSS::Update(int dt) {
 if(!g_initialized)Init();
 if(dt<0)dt=0;
 if(dt>60)dt=60;
 while(Draw::m_DrawItems.size()>0) {
  auto* item=Draw::m_DrawItems[0];
  Draw::m_DrawItems.erase(Draw::m_DrawItems.begin());
  delete item;
 }
 // Follow Danilo's frame order: update menu and process press edges first,
 // then advance Input so the press/release flags are cleared/set for next frame.
 Menu::Update(dt);
 if(!g_menuOpen && Input::hasTouchBeenPressedThisFrame &&
    Input::IsPointInsideRect(Input::GetTouchPos(),g_floatingPos,g_floatingSize)) {
  OpenWelcome();
 }
 Menu::Draw();
 if(!g_menuOpen) {
  Draw::DrawBox(g_floatingPos,g_floatingSize,CRGBA(8,20,36,245));
  Draw::DrawGxtText(1701,0,0,{g_floatingPos.x+g_floatingSize.x/2.0f,g_floatingPos.y+17.0f},
    CRGBA(218,181,103,255),eTextAlign::ALIGN_CENTER);
  Draw::DrawGxtText(1702,0,0,{g_floatingPos.x+g_floatingSize.x/2.0f,g_floatingPos.y+36.0f},
    CRGBA(232,232,232,255),eTextAlign::ALIGN_CENTER);
 }
 Input::Update((float)dt);
}
bool SSS::IsInitialized(){return g_initialized;}
