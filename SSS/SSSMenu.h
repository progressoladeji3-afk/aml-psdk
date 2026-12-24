#pragma once

#include <cstdint>

namespace SSS
{
    enum class Page : uint8_t { Main = 0, CareerProfile, ActiveAssignment, AgentCommands, RadioDispatch, DepartmentServices };
    struct TouchPoint { float x = 0.0f; float y = 0.0f; bool down = false; };

    class Menu
    {
    public:
        void SetScreen(float width, float height);
        void SetTouch(const TouchPoint& touch);
        void Update();
        void Toggle();
        void Close();
        bool IsOpen() const { return m_open; }
        Page CurrentPage() const { return m_page; }
        int SelectedItem() const { return m_selected; }
    private:
        bool Hit(float x, float y, float w, float h) const;
        void Activate(int item);
        float m_width = 1030.0f, m_height = 448.0f;
        TouchPoint m_touch{};
        bool m_open = false, m_wasDown = false, m_pressPending = false;
        int m_selected = 0;
        Page m_page = Page::Main;
    };
    Menu& GetMenu();
}
