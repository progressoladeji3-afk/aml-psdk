#include "pch.h"
#include "SSS.h"
#include "Log.h"
#include "Input.h"
#include "../DaniloSource/ModPolicia/menu/Menu.h"
#include "../DaniloSource/ModPolicia/menu/Draw.h"
static bool g_initialized=false;
static Window* AddPage(int title) {
 Window* page=Menu::AddWindow(title,Menu::m_MainWindow);
 page->width=260.0f; page->position={385.0f,105.0f}; page->showPageControls=true; page->maxItemsPerPage=5;
 page->btnBack->onClick=[page](){page->GoToPrevWindow();}; return page;
}
void SSS::Init() {
 if(g_initialized)return;
 Menu::m_StyleId=0; Menu::m_MenuOffset={0.0f,0.0f};
 Menu::m_MainWindow->width=260.0f; Menu::m_MainWindow->position={385.0f,105.0f};
 Menu::m_MainWindow->titleGtxId=1000; Menu::m_MainWindow->showTitle=true;
 Menu::m_MainWindow->showPageControls=false; Menu::m_MainWindow->maxItemsPerPage=5;
 auto a=Menu::m_MainWindow->AddButton(1001); a->onClick=[](){auto p=AddPage(1010);p->AddText(1011);p->AddText(1012);};
 auto b=Menu::m_MainWindow->AddButton(1002); b->onClick=[](){auto p=AddPage(1020);p->AddText(1021);p->AddText(1022);};
 auto c=Menu::m_MainWindow->AddButton(1003); c->onClick=[](){auto p=AddPage(1030);p->AddText(1031);p->AddText(1032);};
 auto d=Menu::m_MainWindow->AddButton(1004); d->onClick=[](){auto p=AddPage(1040);p->AddText(1041);p->AddText(1042);};
 g_initialized=true; Log::Level(LOG_BOTH)<<"SSS menu initialised"<<std::endl;
}
void SSS::Update(int dt) {
 if(!g_initialized)Init(); if(dt<0)dt=0; if(dt>100)dt=100;
 for(auto* item:Draw::m_DrawItems)delete item; Draw::m_DrawItems.clear();
 Input::Update((float)dt); Menu::Update(dt); Menu::Draw();
}
bool SSS::IsInitialized(){return g_initialized;}
