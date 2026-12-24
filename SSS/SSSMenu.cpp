#include "SSSMenu.h"
#include <algorithm>

namespace SSS
{
    static Menu g_menu;
    Menu& GetMenu() { return g_menu; }
    void Menu::SetScreen(float width, float height) { if (width > 0) m_width = width; if (height > 0) m_height = height; }
    void Menu::SetTouch(const TouchPoint& touch) { m_touch = touch; if (touch.down && !m_wasDown) m_pressPending = true; m_wasDown = touch.down; }
    bool Menu::Hit(float x,float y,float w,float h) const { return m_touch.x >= x && m_touch.x <= x+w && m_touch.y >= y && m_touch.y <= y+h; }
    void Menu::Toggle() { m_open = !m_open; if (m_open) { m_page = Page::Main; m_selected = 0; } }
    void Menu::Close() { m_open = false; }
    void Menu::Activate(int item) { m_selected=item; switch(item) { case 0:m_page=Page::CareerProfile;break; case 1:m_page=Page::ActiveAssignment;break; case 2:m_page=Page::AgentCommands;break; case 3:m_page=Page::RadioDispatch;break; case 4:m_page=Page::DepartmentServices;break; case 5:Close();break; default:break; } }
    void Menu::Update()
    {
        if (!m_pressPending) return;
        m_pressPending=false;
        const float panelW=std::min(570.0f,m_width-32.0f), panelH=300.0f;
        const float left=(m_width-panelW)*0.5f, top=(m_height-panelH)*0.5f;
        if (!m_open) { if (Hit(m_width-100.0f,m_height-100.0f,84.0f,84.0f)) Toggle(); return; }
        if (Hit(left+panelW-54.0f,top+4.0f,48.0f,38.0f)) { Close(); return; }
        if (m_page!=Page::Main) { if (Hit(left+8.0f,top+panelH-48.0f,120.0f,40.0f)) m_page=Page::Main; return; }
        const float rowTop=top+48.0f,rowH=39.0f;
        for(int i=0;i<6;++i) if(Hit(left+8.0f,rowTop+i*rowH,panelW-16.0f,rowH-2.0f)) { Activate(i); break; }
    }
}
