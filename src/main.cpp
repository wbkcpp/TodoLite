#include "app.h"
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
    // 中文字体: 加载系统微软雅黑, 不嵌入文件省体积
    ImFontConfig cfg;
    cfg.OversampleH = 1; cfg.OversampleV = 1;  // 降字体图集内存
    cfg.PixelSnapH = true;
    // 字体图集容量有限: 正文用常用字集, 标题只加载用到的几个字
    // 之前正文和标题都加载完整字集, 图集溢出导致部分字被缩小替代
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\msyh.ttc", 20.0f, &cfg,
        io.Fonts->GetGlyphRangesChineseSimplifiedCommon());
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
