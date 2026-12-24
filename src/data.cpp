#include "app.h"
// 全局状态定义 (声明在 app.h)
int g_winH = 460;
std::vector<Task> g_tasks;
int g_nextTaskId = 1;
std::map<int, std::string> g_editBufs;
int g_dragTaskId = -1;
DWORD g_pressTick = 0;
int g_pressTaskId = -1;
bool g_plannerMode = false;
int g_currentTab = 0;
int g_weekday = 0;
bool g_autoStart = false;
bool g_chinese = false;
bool g_showAbout = false;
HWND g_hwnd = NULL;
NOTIFYICONDATAW g_nid = {};
DWORD g_lastHideTick = 0;
float g_anim = 0.0f;
int g_targetX = 0, g_targetY = 0;
char g_input[512] = "";
bool g_focusInput = false;
int g_dateTask = -1;
int g_calYear = 2026, g_calMonth = 12;
ID3D11Device* g_device = NULL;
ID3D11DeviceContext* g_context = NULL;
IDXGISwapChain1* g_swapChain = NULL;
ID3D11RenderTargetView* g_rtv = NULL;
ImFont* g_fontTitle = NULL;

// ---------- 编码转换 ----------
std::string ToUtf8(const std::wstring& w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, NULL, 0, NULL, NULL);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, NULL, NULL);
    if (!s.empty() && s.back() == 0) s.pop_back();
    return s;
}
std::wstring FromUtf8(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, NULL, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n);
    if (!w.empty() && w.back() == 0) w.pop_back();
    return w;
}

// ---------- 存取 ----------
std::wstring DataFile() {
    wchar_t buf[MAX_PATH];
    GetEnvironmentVariableW(L"APPDATA", buf, MAX_PATH);
    std::wstring dir = std::wstring(buf) + L"\\TodoLite";
    CreateDirectoryW(dir.c_str(), NULL);
    return dir + L"\\tasks.txt";
}
void SaveTasks() {
    std::ofstream f(ToUtf8(DataFile()), std::ios::binary);
    for (size_t i = 0; i < g_tasks.size(); i++) {
        std::wstring t = g_tasks[i].text;
        for (size_t j = 0; j < t.size(); j++)
            if (t[j] == L'|' || t[j] == L'\n' || t[j] == L'\r') t[j] = L' ';
        f << g_tasks[i].tab << "|" << (g_tasks[i].done ? 1 : 0) << "|"
          << g_tasks[i].due << "|" << g_tasks[i].createdAt << "|"
          << (g_tasks[i].pinned ? 1 : 0) << "|" << g_tasks[i].order << "|"
          << ToUtf8(t) << "\n";
    }
}
std::wstring SettingsFile() {
    wchar_t buf[MAX_PATH];
    GetEnvironmentVariableW(L"APPDATA", buf, MAX_PATH);
    return std::wstring(buf) + L"\\TodoLite\\settings.txt";
}
void LoadSettings() {
    std::ifstream f(ToUtf8(SettingsFile()));
    std::string line;
    while (std::getline(f, line))
        if (line.rfind("language=", 0) == 0)
            g_chinese = line.substr(9) == "zh";
}
void SaveSettings() {
    std::ofstream f(ToUtf8(SettingsFile()));
    f << "language=" << (g_chinese ? "zh" : "en") << "\n";
}
const char* L(const char* en, const char* zh) {
    return g_chinese ? zh : en;
}
void LoadTasks() {
    std::ifstream f(ToUtf8(DataFile()), std::ios::binary);
    bool fileExisted = f.good();   // 文件在但任务删光了, 不再塞示例任务
    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t p1 = line.find('|');
        size_t p2 = p1 == std::string::npos ? p1 : line.find('|', p1 + 1);
        size_t p3 = p2 == std::string::npos ? p2 : line.find('|', p2 + 1);
        if (p3 == std::string::npos) continue;
        size_t p4 = line.find('|', p3 + 1);
        Task t;
        t.id = g_nextTaskId++;
        t.tab = atoi(line.substr(0, p1).c_str());
        t.done = atoi(line.substr(p1 + 1, p2 - p1 - 1).c_str()) != 0;
        t.due = atoi(line.substr(p2 + 1, p3 - p2 - 1).c_str());
        t.pinned = false; t.order = t.id * 10;
        if (p4 != std::string::npos) {
            t.createdAt = atoll(line.substr(p3 + 1, p4 - p3 - 1).c_str());
            size_t p5 = line.find('|', p4 + 1);
            size_t p6 = p5 == std::string::npos ? p5 : line.find('|', p5 + 1);
            if (p6 != std::string::npos) {
                t.pinned = atoi(line.substr(p4 + 1, p5 - p4 - 1).c_str()) != 0;
                t.order = atoi(line.substr(p5 + 1, p6 - p5 - 1).c_str());
                t.text = FromUtf8(line.substr(p6 + 1));
            } else {
                t.text = FromUtf8(line.substr(p4 + 1));
            }
        } else {
            t.createdAt = (long long)time(NULL);
            t.text = FromUtf8(line.substr(p3 + 1));
        }
        if (!((t.tab >= 0 && t.tab <= 2) || (t.tab >= 10 && t.tab <= 16))) t.tab = 0;
        if (!t.text.empty()) g_tasks.push_back(t);
    }
    if (g_tasks.empty() && !fileExisted) {
        Task t; t.id = g_nextTaskId++; t.tab = 0; t.text = L"Finish problem set 6";
        t.done = false; t.due = 0; t.createdAt = (long long)time(NULL);
        t.pinned = false; t.order = 0;
        g_tasks.push_back(t);
    }
}

// ---------- 开机自启 ----------
bool ReadAutoStart() {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
        0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) return false;
    wchar_t buf[MAX_PATH]; DWORD size = sizeof(buf);
    LONG r = RegQueryValueExW(key, L"TodoLite", NULL, NULL, (LPBYTE)buf, &size);
    RegCloseKey(key);
    return r == ERROR_SUCCESS;
}
void WriteAutoStart(bool on) {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
        0, KEY_SET_VALUE, &key) != ERROR_SUCCESS) return;
    if (on) {
        wchar_t path[MAX_PATH];
        GetModuleFileNameW(NULL, path, MAX_PATH);
        // --hidden: 开机自启只进托盘, 不弹窗打扰
        std::wstring v = L"\"" + std::wstring(path) + L"\" --hidden";
        RegSetValueExW(key, L"TodoLite", 0, REG_SZ,
            (const BYTE*)v.c_str(), (DWORD)((v.size() + 1) * sizeof(wchar_t)));
    } else {
        RegDeleteValueW(key, L"TodoLite");
    }
    RegCloseKey(key);
    g_autoStart = ReadAutoStart();   // 写完读回验证, 状态以注册表为准
}

// ---------- 工具 ----------
int CurrentTabCode() { return g_plannerMode ? 10 + g_weekday : g_currentTab; }
int DaysUntilDue(int due) {
    if (due <= 0) return -9999;
    SYSTEMTIME now; GetLocalTime(&now);
    now.wHour = 0; now.wMinute = 0; now.wSecond = 0; now.wMilliseconds = 0;
    SYSTEMTIME st = {};
    st.wYear = (WORD)(due / 10000);
    st.wMonth = (WORD)((due / 100) % 100);
    st.wDay = (WORD)(due % 100);
    FILETIME f1, f2;
    SystemTimeToFileTime(&now, &f1);
    SystemTimeToFileTime(&st, &f2);
    ULARGE_INTEGER u1, u2;
    u1.LowPart = f1.dwLowDateTime; u1.HighPart = f1.dwHighDateTime;
    u2.LowPart = f2.dwLowDateTime; u2.HighPart = f2.dwHighDateTime;
    long long diff = (long long)u2.QuadPart - (long long)u1.QuadPart;
    return (int)(diff / (86400LL * 10000000LL));
}
void AddTask() {
    std::wstring text = FromUtf8(g_input);
    size_t a = text.find_first_not_of(L" \t");
    if (a == std::wstring::npos) return;
    size_t b = text.find_last_not_of(L" \t");
    text = text.substr(a, b - a + 1);
    Task t; t.id = g_nextTaskId++; t.tab = CurrentTabCode(); t.text = text; t.done = false; t.due = 0;
    t.createdAt = (long long)time(NULL);
    t.pinned = false;
    t.order = 0;
    for (size_t i = 0; i < g_tasks.size(); i++)
        if (g_tasks[i].tab == t.tab && g_tasks[i].order <= t.order)
            t.order = g_tasks[i].order - 10;
    g_tasks.insert(g_tasks.begin(), t);   // 源码: 新任务在最上面
    SaveTasks();
    g_input[0] = 0;
    g_focusInput = true;
}

