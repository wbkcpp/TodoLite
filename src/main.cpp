#include "app.h"
#include <set>

// ---------- 字体 ----------
// ImGui 画字靠一张预先烤好的字形图集: 没烤进去的字只能显示成问号。
// 正文只烤 2500 个常用字省内存, 履/恻/苯这类生僻字不在里面就会变问号
// (文字本身没丢, UTF-8 存得好好的, 只是没字形可画)。
// 全烤 2 万多字图集要 32MB, 太伤轻量; 改成按需补: 发现缺字就把
// 任务和输入框里实际用到的字一起补烤一遍, 内存基本不变。
static ImVector<ImWchar> g_bodyRanges;   // 正文要烤的字, 须比图集活得久
static std::set<int> g_triedGlyphs;      // 补过但雅黑也没有的字, 别反复重烤

static void BuildFonts() {
    ImGuiIO& io = ImGui::GetIO();
    ImFontGlyphRangesBuilder builder;
    builder.AddRanges(io.Fonts->GetGlyphRangesChineseSimplifiedCommon());
    builder.AddText(g_input);
    for (size_t i = 0; i < g_tasks.size(); i++)
        builder.AddText(ToUtf8(g_tasks[i].text).c_str());
    for (std::map<int, std::string>::iterator it = g_editBufs.begin();
         it != g_editBufs.end(); ++it)
        builder.AddText(it->second.c_str());
    g_bodyRanges.clear();   // BuildRanges 只追加不清空, 不清的话新字排在旧表终止符后面读不到
    builder.BuildRanges(&g_bodyRanges);

    io.Fonts->Clear();
    // 中文字体: 加载系统微软雅黑, 不嵌入文件省体积
    ImFontConfig cfg;
    cfg.OversampleH = 1; cfg.OversampleV = 1;  // 降字体图集内存
    cfg.PixelSnapH = true;
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\msyh.ttc", 20.0f, &cfg,
        g_bodyRanges.Data);
    static const ImWchar titleRanges[] = {
        0x0020, 0x00FF,   // 英文 Todo / Planner
        0x5F85, 0x5F85,   // 待
        0x529E, 0x529E,   // 办
        0x5468, 0x5468,   // 周
        0x8BA1, 0x8BA1,   // 计
        0x5212, 0x5212,   // 划
        0x4E07, 0x4E07,   // 万
        0x522B, 0x522B,   // 别
        0x5BA2, 0x5BA2,   // 客
        0x5F00, 0x5F00,   // 开
        0x53D1, 0x53D1,   // 发
        0,
    };
    g_fontTitle = io.Fonts->AddFontFromFileTTF(
        "C:\\Windows\\Fonts\\msyhbd.ttc", 24.0f, &cfg, titleRanges);
}

// 一个码点缺字形就记下来 (去重, 补过没用的不再记)
static void NoteMissing(ImFont* font, int cp, std::vector<int>& out) {
    if (cp < 0x20 || cp > 0xFFFF) return;
    if (cp >= 0xD800 && cp <= 0xDFFF) return;   // 代理对, 表情符号之类
    if (g_triedGlyphs.count(cp)) return;
    if (!font->FindGlyphNoFallback((ImWchar)cp) &&
        std::find(out.begin(), out.end(), cp) == out.end())
        out.push_back(cp);
}

// 扫一段 UTF-8 文字 (输入框/编辑框), 手工解码出码点
static void ScanUtf8(ImFont* font, const char* s, std::vector<int>& out) {
    while (*s) {
        unsigned char c = (unsigned char)*s;
        int cp, len;
        if (c < 0x80) { cp = c; len = 1; }
        else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; len = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; len = 3; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; len = 4; }
        else break;   // 坏字节, 停
        bool ok = true;
        for (int k = 1; k < len; k++) {
            unsigned char cc = (unsigned char)s[k];
            if ((cc & 0xC0) != 0x80) { ok = false; break; }
            cp = (cp << 6) | (cc & 0x3F);
        }
        if (!ok) break;
        s += len;
        NoteMissing(font, cp, out);
    }
}

// 收集当前所有文字里图集缺的字
static void CollectMissingGlyphs(ImFont* font, std::vector<int>& out) {
    // 任务文字是宽字符, 一个单元就是一个码点
    for (size_t i = 0; i < g_tasks.size(); i++) {
        const std::wstring& t = g_tasks[i].text;
        for (size_t k = 0; k < t.size(); k++)
            NoteMissing(font, (int)t[k], out);
    }
    ScanUtf8(font, g_input, out);
    for (std::map<int, std::string>::iterator it = g_editBufs.begin();
         it != g_editBufs.end(); ++it)
        ScanUtf8(font, it->second.c_str(), out);
}

// 有缺字就重烤图集并重建 DX11 字体纹理; 只能在帧与帧之间调用
static void EnsureGlyphs() {
    ImGuiIO& io = ImGui::GetIO();
    if (io.Fonts->Fonts.empty()) return;
    std::vector<int> missing;
    CollectMissingGlyphs(io.Fonts->Fonts[0], missing);
    if (missing.empty()) return;
    BuildFonts();
    ImGui_ImplDX11_InvalidateDeviceObjects();
    ImGui_ImplDX11_CreateDeviceObjects();
    // 补完还缺的说明雅黑没这个字, 记下来别每帧重烤
    ImFont* body = io.Fonts->Fonts[0];
    for (size_t i = 0; i < missing.size(); i++)
        if (!body->FindGlyphNoFallback((ImWchar)missing[i]))
            g_triedGlyphs.insert(missing[i]);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR cmdLine, int) {
    HANDLE mutex = CreateMutexW(NULL, TRUE, L"TodoLiteSingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        // 已经在托盘里了: 通知它弹出, 而不是点了没反应
        HWND existing = FindWindowW(L"TodoLiteImGui", NULL);
        if (existing) PostMessageW(existing, WM_SHOW_POPUP, 0, 0);
        return 0;
    }
    bool startHidden = cmdLine && wcsstr(cmdLine, L"--hidden") != NULL;
    // PerMonitorV2 DPI, 防高分屏拉伸发虚
    HMODULE user32 = LoadLibraryW(L"user32.dll");
    typedef BOOL(WINAPI * SetCtxFn)(HANDLE);
    SetCtxFn setCtx = user32 ? (SetCtxFn)GetProcAddress(user32,
        "SetProcessDpiAwarenessContext") : NULL;
    if (setCtx) setCtx((HANDLE)-4);
    else SetProcessDPIAware();

    LoadTasks();
    LoadSettings();
    g_autoStart = ReadAutoStart();
    SYSTEMTIME nowSt; GetLocalTime(&nowSt);
    g_weekday = (nowSt.wDayOfWeek + 6) % 7;   // 默认停在今天

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.lpszClassName = L"TodoLiteImGui";
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(101));
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    RegisterClassExW(&wc);
    g_hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOREDIRECTIONBITMAP,
        L"TodoLiteImGui", L"Todo", WS_POPUP,
        0, 0, WIN_W, WIN_H, NULL, NULL, inst, NULL);
    // 圆角: DirectComposition 透明合成, ImGui 画大圆角抗锯齿无毛边

    if (!CreateDevice(g_hwnd)) return 1;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = NULL;
    io.FontGlobalScale = 1.0f;
    BuildFonts();   // 常用字 + 已有任务里用到的生僻字
    ImGui::StyleColorsLight();
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_device, g_context);

    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = g_hwnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAY;
    g_nid.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(101));  // 自绘清单图标
    wcscpy_s(g_nid.szTip, L"TodoLite");
    Shell_NotifyIconW(NIM_ADD, &g_nid);

    if (!startHidden) ShowPopup();   // 开机自启(--hidden)只进托盘
    bool running = true;
    while (running) {
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT) running = false;
        }
        if (!running) break;
        if (!IsWindowVisible(g_hwnd)) {
            // 隐藏时不渲染, 省 CPU, 等消息唤醒
            WaitMessage();
            continue;
        }
        // 弹出动画: 上滑 16 像素
        if (g_anim < 1.0f) {
            g_anim += 0.12f;
            if (g_anim > 1.0f) g_anim = 1.0f;
            float ease = 1.0f - (1.0f - g_anim) * (1.0f - g_anim);
            SetWindowPos(g_hwnd, HWND_TOPMOST, g_targetX,
                g_targetY + (int)(16 * (1.0f - ease)), WIN_W, g_winH,
                SWP_NOACTIVATE);
        }
        // 静止降帧: 没鼠标键盘活动时睡 30ms, CPU 接近 0
        static DWORD lastInputTick = 0;
        if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) lastInputTick = GetTickCount();
        if (g_anim >= 1.0f && GetTickCount() - lastInputTick > 500)
            Sleep(30);
        static DWORD lastTrim = 0;
        if (GetTickCount() - lastTrim > 3000) {
            lastTrim = GetTickCount();
            SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
        }
        EnsureGlyphs();   // 输入了生僻字就先补字形, 再画这一帧
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        DrawUI();
        DrawDatePicker();
        DrawAbout();
        ImGui::Render();
        float clear[4] = { 0, 0, 0, 0 };  // 透明清屏, 圆角外透出桌面
        g_context->OMSetRenderTargets(1, &g_rtv, NULL);
        g_context->ClearRenderTargetView(g_rtv, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_swapChain->Present(1, 0);
    }
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CloseHandle(mutex);
    return 0;
}
