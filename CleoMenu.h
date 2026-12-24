#pragma once
#include <map>
#include <vector>
struct SSMenuColor { int r, g, b, a; };
struct SSMenuItem {
 int id=0, gxtId=0, num1=0, num2=0;
 float left=0, top=0, right=0, bottom=0;
 SSMenuColor color{55,55,55,255};
 bool hasPressedThisFrame=false;
};
struct SSMenuWindow {
 int id=0, gxtId=0; float x=0, y=0, width=0;
 bool showPageControls=true;
 std::vector<SSMenuItem*> items;
};
class CleoMenu {
public:
 static SSMenuWindow* GetWindowById(int);
 static SSMenuItem* GetItemById(int);
 static int AddWindow(int,float,float,float);
 static void RemoveWindow(int);
 static int AddButton(int,int,int,int);
 static bool HasButtonJustBeenPressed(int);
 static void SetButtonColor(int,int,int,int);
 static bool HitTest(int,float,float,int* = nullptr);
private:
 static std::map<int,SSMenuWindow*> m_Windows;
 static std::map<int,SSMenuItem*> m_Items;
};