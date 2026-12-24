#include "CleoMenu.h"
std::map<int,SSMenuWindow*> CleoMenu::m_Windows;
std::map<int,SSMenuItem*> CleoMenu::m_Items;
SSMenuWindow* CleoMenu::GetWindowById(int id){auto i=m_Windows.find(id);return i==m_Windows.end()?nullptr:i->second;}
SSMenuItem* CleoMenu::GetItemById(int id){auto i=m_Items.find(id);return i==m_Items.end()?nullptr:i->second;}
int CleoMenu::AddWindow(int g,float x,float y,float w){int id=1;while(m_Windows.count(id))++id;auto*p=new SSMenuWindow();p->id=id;p->gxtId=g;p->x=x;p->y=y;p->width=w;m_Windows[id]=p;return id;}
void CleoMenu::RemoveWindow(int id){auto*w=GetWindowById(id);if(!w)return;for(auto*p:w->items){m_Items.erase(p->id);delete p;}m_Windows.erase(id);delete w;}
int CleoMenu::AddButton(int g,int wid,int n1,int n2){auto*w=GetWindowById(wid);if(!w)return 0;int id=1;while(m_Items.count(id))++id;auto*p=new SSMenuItem();p->id=id;p->gxtId=g;p->num1=n1;p->num2=n2;w->items.push_back(p);m_Items[id]=p;return id;}
bool CleoMenu::HasButtonJustBeenPressed(int id){auto*p=GetItemById(id);return p&&p->hasPressedThisFrame;}
void CleoMenu::SetButtonColor(int id,int r,int g,int b){auto*p=GetItemById(id);if(p)p->color={r,g,b,255};}
bool CleoMenu::HitTest(int wid,float x,float y,int*out){auto*w=GetWindowById(wid);if(!w)return false;for(auto*p:w->items)if(x>=p->left&&x<=p->right&&y>=p->top&&y<=p->bottom){if(out)*out=p->id;return true;}return false;}