#include "pch.h"
#include "SSS.h"
#include "../DaniloSource/ModPolicia/Log.h"
#include "../DaniloSource/ModPolicia/Input.h"
#include "../DaniloSource/ModPolicia/menu/Menu.h"
#include "../DaniloSource/ModPolicia/menu/Draw.h"
#include "../DaniloSource/ModPolicia/mod/amlmod.h"

static bool g_initialized = false;
static bool g_menuOpen = false;
static bool g_applicationSubmitted = false;
static bool g_onDuty = false;
static bool g_assignmentActive = false;
static bool g_operationsSupport = true;
static bool g_dispatchServices = true;
static bool g_vehicleRequests = false;
static bool g_firearmsQualified = false;
static bool g_drivingQualified = false;
static bool g_firstAidQualified = false;
static bool g_statusAlerts = true;
static int g_careerGrade = 0;
static int g_assignmentType = 0;
static int g_assignmentsCompleted = 0;

static Window* g_launcherWindow = nullptr;
static Window* g_welcomeWindow = nullptr;
static Window* g_recordParent = nullptr;
static Window* g_resetParent = nullptr;
static bool g_openWelcomePending = false;

static std::string DataFilePath()
{
    if (!aml) return std::string();
    const char* root = aml->GetDataPath();
    if (!root || !root[0]) return std::string();
    return std::string(root) + "/SSS_Career.dat";
}

static void SaveCareerData()
{
    const std::string path = DataFilePath();
    if (path.empty()) return;

    std::ofstream out(path.c_str(), std::ios::out | std::ios::trunc);
    if (!out) return;

    out << g_applicationSubmitted << ' ' << g_onDuty << ' ' << g_assignmentActive << ' '
        << g_operationsSupport << ' ' << g_dispatchServices << ' ' << g_vehicleRequests << ' '
        << g_firearmsQualified << ' ' << g_drivingQualified << ' ' << g_firstAidQualified << ' '
        << g_statusAlerts << ' ' << g_careerGrade << ' ' << g_assignmentType << ' '
        << g_assignmentsCompleted;
}

static void RefreshCareerRank()
{
    const int qualifications = (g_firearmsQualified ? 1 : 0)
        + (g_drivingQualified ? 1 : 0)
        + (g_firstAidQualified ? 1 : 0);
    g_careerGrade = std::min(3, qualifications);
}

static void LoadCareerData()
{
    const std::string path = DataFilePath();
    if (path.empty()) return;

    std::ifstream in(path.c_str());
    if (!in) return;

    in >> g_applicationSubmitted >> g_onDuty >> g_assignmentActive
       >> g_operationsSupport >> g_dispatchServices >> g_vehicleRequests
       >> g_firearmsQualified >> g_drivingQualified >> g_firstAidQualified
       >> g_statusAlerts >> g_careerGrade >> g_assignmentType;

    if (!(in >> g_assignmentsCompleted)) g_assignmentsCompleted = 0;

    g_careerGrade = std::max(0, std::min(3, g_careerGrade));
    g_assignmentType = std::max(0, std::min(2, g_assignmentType));
    g_assignmentsCompleted = std::max(0, g_assignmentsCompleted);
    RefreshCareerRank();
}

static void Notify(int id)
{
    if (g_statusAlerts) Menu::ShowPopup(id, 0, 0, 2400, 250.0f);
}

static Window* AddPage(int title)
{
    Window* page = Menu::AddWindow(title, Menu::m_MainWindow);
    page->showPageControls = true;
    page->btnBack->onClick = [page]() { page->GoToPrevWindow(); };
    return page;
}

static void BuildCareerRecord(Window* parent)
{
    if (!parent) return;
    Window* page = Menu::AddWindow(1220, parent);
    page->showPageControls = true;
    page->btnBack->onClick = [page]() { page->GoToPrevWindow(); };

    auto* rank = page->AddText(1221);
    rank->text->num1 = g_careerGrade + 1;
    auto* completed = page->AddText(1222);
    completed->text->num1 = g_assignmentsCompleted;
    auto* firearms = page->AddText(1223);
    firearms->text->num1 = g_firearmsQualified ? 1 : 0;
    auto* driving = page->AddText(1224);
    driving->text->num1 = g_drivingQualified ? 1 : 0;
    auto* firstAid = page->AddText(1225);
    firstAid->text->num1 = g_firstAidQualified ? 1 : 0;
}

static void ResetCareer()
{
    g_applicationSubmitted = false;
    g_onDuty = false;
    g_assignmentActive = false;
    g_operationsSupport = true;
    g_dispatchServices = true;
    g_vehicleRequests = false;
    g_firearmsQualified = false;
    g_drivingQualified = false;
    g_firstAidQualified = false;
    g_statusAlerts = true;
    g_careerGrade = 0;
    g_assignmentType = 0;
    g_assignmentsCompleted = 0;
    SaveCareerData();
    Notify(1961);
}

static void BuildCareerProfile()
{
    Window* page = AddPage(1020);
    page->AddText(1210);
    auto* rank = page->AddText(1211);
    rank->text->num1 = g_careerGrade + 1;

    auto* record = page->AddButton(1217);
    record->onClick = [page]() { g_recordParent = page; };

    auto* save = page->AddButton(1218);
    save->onClick = []() { SaveCareerData(); Notify(1962); };

    auto* duty = page->AddCheckbox(1216, &g_onDuty);
    duty->onValueChange = []() {
        Notify(g_onDuty ? 1921 : 1922);
        SaveCareerData();
    };

    auto* reset = page->AddButton(1612);
    reset->onClick = [page]() { g_resetParent = page; };
}

static void BuildActiveAssignment()
{
    Window* page = AddPage(1030);
    page->AddText(1310);

    auto* type = page->AddOptions(1311);
    type->AddOption(1312, 1, 0);
    type->AddOption(1313, 2, 0);
    type->AddOption(1314, 3, 0);
    type->optionsValue = g_assignmentType;
    type->onValueChange = [type]() {
        g_assignmentType = type->optionsValue;
        Notify(1930);
        SaveCareerData();
    };

    auto* active = page->AddCheckbox(1315, &g_assignmentActive);
    active->onValueChange = []() {
        Notify(g_assignmentActive ? 1931 : 1932);
        SaveCareerData();
    };

    auto* clear = page->AddButton(1316);
    clear->onClick = []() {
        if (g_assignmentActive) ++g_assignmentsCompleted;
        g_assignmentActive = false;
        Notify(1933);
        SaveCareerData();
    };
}

static void BuildAgentCommands()
{
    Window* page = AddPage(1040);
    page->AddText(1510);

    auto* firearms = page->AddCheckbox(1511, &g_firearmsQualified);
    firearms->onValueChange = []() {
        RefreshCareerRank();
        Notify(g_firearmsQualified ? 1950 : 1951);
        SaveCareerData();
    };

    auto* driving = page->AddCheckbox(1512, &g_drivingQualified);
    driving->onValueChange = []() {
        RefreshCareerRank();
        Notify(g_drivingQualified ? 1952 : 1953);
        SaveCareerData();
    };

    auto* firstAid = page->AddCheckbox(1513, &g_firstAidQualified);
    firstAid->onValueChange = []() {
        RefreshCareerRank();
        Notify(g_firstAidQualified ? 1954 : 1955);
        SaveCareerData();
    };
}

static void BuildRadioDispatch()
{
    Window* page = AddPage(1050);
    page->AddText(1410);

    auto* dispatch = page->AddCheckbox(1412, &g_dispatchServices);
    dispatch->onValueChange = []() {
        Notify(g_dispatchServices ? 1942 : 1943);
        SaveCareerData();
    };

    auto* alerts = page->AddCheckbox(1611, &g_statusAlerts);
    alerts->onValueChange = []() {
        if (g_statusAlerts) Notify(1960);
        SaveCareerData();
    };
}

static void BuildDepartmentServices()
{
    Window* page = AddPage(1060);
    page->AddText(1410);

    auto* operations = page->AddCheckbox(1411, &g_operationsSupport);
    operations->onValueChange = []() {
        Notify(g_operationsSupport ? 1940 : 1941);
        SaveCareerData();
    };

    auto* vehicles = page->AddCheckbox(1413, &g_vehicleRequests);
    vehicles->onValueChange = []() {
        Notify(g_vehicleRequests ? 1944 : 1945);
        SaveCareerData();
    };
}

static bool RankAllows(int rank)
{
    return g_careerGrade >= rank;
}

static void CloseInterface()
{
    Menu::m_MainWindow->visible = false;

    for (auto* window : Menu::m_Windows)
    {
        if (window == g_launcherWindow) continue;
        window->visible = false;
        window->canBeRemoved = true;
    }

    g_welcomeWindow = nullptr;
    g_menuOpen = false;
    if (g_launcherWindow) g_launcherWindow->visible = true;
}

static void OpenWelcome()
{
    if (g_menuOpen) return;

    g_menuOpen = true;
    if (g_launcherWindow) g_launcherWindow->visible = false;

    g_welcomeWindow = Menu::AddWindow(1700, Menu::m_MainWindow);
    g_welcomeWindow->showTitle = true;
    g_welcomeWindow->maxItemsPerPage = 7;
    g_welcomeWindow->AddText(1710);
    g_welcomeWindow->AddText(1714);
    g_welcomeWindow->AddText(1715);
    g_welcomeWindow->AddText(1716);

    if (g_applicationSubmitted)
    {
        auto* resume = g_welcomeWindow->AddButton(1717);
        resume->onClick = []() {
            if (g_welcomeWindow)
            {
                g_welcomeWindow->GoToPrevWindow();
                g_welcomeWindow = nullptr;
            }
            Menu::m_MainWindow->visible = true;
        };

        auto* close = g_welcomeWindow->AddButton(1703);
        close->onClick = []() { CloseInterface(); };
    }
    else
    {
        auto* accept = g_welcomeWindow->AddButton(1712);
        accept->onClick = []() {
            g_applicationSubmitted = true;
            SaveCareerData();
            if (g_welcomeWindow)
            {
                g_welcomeWindow->GoToPrevWindow();
                g_welcomeWindow = nullptr;
            }
            Menu::m_MainWindow->visible = true;
        };

        auto* decline = g_welcomeWindow->AddButton(1713);
        decline->onClick = []() { CloseInterface(); };
    }
}

void SSS::Init()
{
    if (g_initialized) return;

    LoadCareerData();

    // Keep Danilo's original menu engine, default style, window layout,
    // item rendering and touch behavior. Only the Secret Service labels
    // and menu actions are supplied here.
    Menu::m_MainWindow->titleGtxId = 1000;
    Menu::m_MainWindow->visible = false;
    Menu::m_MainWindow->showTitle = true;
    Menu::m_MainWindow->showPageControls = false;
    Menu::m_MainWindow->maxItemsPerPage = 6;

    const int ids[6] = {1001, 1002, 1003, 1004, 1005, 1006};
    for (int i = 0; i < 6; ++i)
    {
        auto* button = Menu::m_MainWindow->AddButton(ids[i]);
        button->onClick = [i]() {
            if (i == 0) BuildCareerProfile();
            else if (i == 1)
            {
                if (RankAllows(1)) BuildActiveAssignment();
                else Notify(1964);
            }
            else if (i == 2) BuildAgentCommands();
            else if (i == 3) BuildRadioDispatch();
            else if (i == 4)
            {
                if (RankAllows(2)) BuildDepartmentServices();
                else Notify(1964);
            }
            else if (i == 5) CloseInterface();
        };
    }

    // The launcher is a native Danilo menu item, not a separately
    // hit-tested custom rectangle. Its touch uses the same Item::Update()
    // path as every other menu button.
    g_launcherWindow = Menu::AddWindow(0);
    g_launcherWindow->showTitle = false;
    g_launcherWindow->showPageControls = false;
    auto* launcher = g_launcherWindow->AddFloatingButton(
        1701, 0, 0, CVector2D(20.0f, 365.0f), CVector2D(190.0f, 48.0f));
    launcher->onClick = []() { g_openWelcomePending = true; };

    g_initialized = true;
    Log::Level(LOG_BOTH) << "Secret Service menu initialized with Danilo 1.6.2 menu engine" << std::endl;
}

void SSS::Update(int dt)
{
    if (!g_initialized) Init();
    if (dt < 0) dt = 0;
    if (dt > 60) dt = 60;

    while (!Draw::m_DrawItems.empty())
    {
        auto* item = Draw::m_DrawItems[0];
        Draw::m_DrawItems.erase(Draw::m_DrawItems.begin());
        delete item;
    }

    // Preserve Danilo's original update order: menu update/draw first,
    // then Input::Update at the end of the frame.
    Menu::Update(dt);

    // Create child windows only after Menu::Update has finished iterating
    // its window list, avoiding vector invalidation from button callbacks.
    if (g_openWelcomePending)
    {
        g_openWelcomePending = false;
        OpenWelcome();
    }

    if (g_recordParent)
    {
        Window* parent = g_recordParent;
        g_recordParent = nullptr;
        BuildCareerRecord(parent);
    }

    if (g_resetParent)
    {
        Window* parent = g_resetParent;
        g_resetParent = nullptr;
        Menu::AddConfirmWindow(parent, 1963, []() { ResetCareer(); }, []() {});
    }

    Menu::Draw();
    Input::Update((float)dt);
}

bool SSS::IsInitialized()
{
    return g_initialized;
}
