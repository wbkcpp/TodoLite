#pragma once
// ============================================================
// TodoLite - 托盘待办小窗 (ImGui 版)
// 作者: 万别客 (WanBieKe)
// 说明: 复刻 Mac 菜单栏 Todo 小工具, 按演示视频逐帧对功能:
//       右上角开关切换 Todo / Planner 模式
//       Todo: Daily / Weekly / Monthly, Weekly/Monthly 带截止日 D-n
//       Planner: 周一到周日每天一个清单, 默认停在今天
//       UI 用 Dear ImGui + DirectX11 绘制, 圆角抗锯齿接近原图
// ============================================================
#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <dcomp.h>
#include <string>
#include <vector>
#include <fstream>
#include <algorithm>
#include <map>
#include <ctime>
#include <commctrl.h>
#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_win32.h"
#include "imgui/backends/imgui_impl_dx11.h"

const int WIN_W = 480;  // 加宽, 文字和 D 标签不重叠
const int WIN_H = 460;
extern int g_winH;   // 窗口高度随任务多少变, 原版行为
const UINT WM_TRAY = WM_APP + 1;
const UINT WM_SHOW_POPUP = WM_APP + 2;   // 二次启动时通知已运行实例弹出

// ---------- 数据 ----------
struct Task {
    int id;             // 运行时唯一编号, 编辑框缓冲按它对号, 不随增删移位
    int tab;            // 0=Daily 1=Weekly 2=Monthly, 10-16=Planner 周一到周日
    std::wstring text;
    bool done;
    int due;            // 截止日 YYYYMMDD, 0=没设
    long long createdAt;  // 创建时间 Unix 秒, 原版有此字段
    bool pinned;        // 置顶
    int order;          // 手动拖拽顺序, 越小越靠前
};
extern std::vector<Task> g_tasks;
extern int g_nextTaskId ;
extern std::map<int, std::string> g_editBufs;
extern int g_dragTaskId ;      // 正在拖拽的任务 id
extern DWORD g_pressTick ;      // 功能区按下时刻, 长按才拖
extern int g_pressTaskId ;   // 任务 id -> 编辑框文字
extern bool g_plannerMode ;
extern int g_currentTab ;
extern int g_weekday ;
extern bool g_autoStart ;
extern bool g_chinese ;
extern bool g_showAbout ;   // 界面语言: false=English true=简体中文
extern HWND g_hwnd ;
extern NOTIFYICONDATAW g_nid ;
extern DWORD g_lastHideTick ;
extern float g_anim ;          // 弹出动画 0 到 1
extern int g_targetX ;
extern char g_input[512] ;
extern bool g_focusInput ;
extern int g_dateTask ;          // 正在选截止日的任务下标
extern int g_calYear ;

// 各模块函数声明
std::string ToUtf8(const std::wstring& w);
std::wstring FromUtf8(const std::string& s);
void SaveTasks(); void LoadTasks();
void LoadSettings(); void SaveSettings();
const char* L(const char* en, const char* zh);
bool ReadAutoStart(); void WriteAutoStart(bool on);
int CurrentTabCode(); int DaysUntilDue(int due); void AddTask();
bool CreateDevice(HWND hwnd); void CreateRTV();
void ResizeSwapChain(int h); int DesiredHeight();
void ShowPopup(); void HidePopup();
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
void DrawUI(); void DrawAbout(); void DrawDatePicker();
extern ID3D11Device* g_device;
extern ID3D11DeviceContext* g_context;
extern IDXGISwapChain1* g_swapChain;
extern ID3D11RenderTargetView* g_rtv;
extern ImFont* g_fontTitle;
extern int g_targetY;
extern int g_calMonth;
