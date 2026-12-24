#include "app.h"
// ---------- DirectX11 ----------
void CreateRTV() {
    ID3D11Texture2D* back = NULL;
    g_swapChain->GetBuffer(0, IID_PPV_ARGS(&back));
    g_device->CreateRenderTargetView(back, NULL, &g_rtv);
    back->Release();
}
IDCompositionDevice* g_dcomp = NULL;
IDCompositionTarget* g_dcompTarget = NULL;
IDCompositionVisual* g_dcompVisual = NULL;
bool CreateDevice(HWND hwnd) {
    D3D_FEATURE_LEVEL level;
    const D3D_FEATURE_LEVEL levels[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    if (D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL,
        D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels, 2, D3D11_SDK_VERSION,
        &g_device, &level, &g_context) != S_OK) return false;
    IDXGIDevice* dxgiDevice = NULL;
    g_device->QueryInterface(IID_PPV_ARGS(&dxgiDevice));
    IDXGIAdapter* adapter = NULL;
    dxgiDevice->GetAdapter(&adapter);
    IDXGIFactory2* factory = NULL;
    adapter->GetParent(IID_PPV_ARGS(&factory));
    DXGI_SWAP_CHAIN_DESC1 sd = {};
    sd.Width = WIN_W;
    sd.Height = WIN_H;
    sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    sd.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;   // 透明合成关键
    if (factory->CreateSwapChainForComposition(g_device, &sd, NULL,
        &g_swapChain) != S_OK) return false;
    // DirectComposition 把透明交换链贴到窗口上
    if (DCompositionCreateDevice(dxgiDevice, IID_PPV_ARGS(&g_dcomp)) != S_OK)
        return false;
    g_dcomp->CreateTargetForHwnd(hwnd, TRUE, &g_dcompTarget);
    g_dcomp->CreateVisual(&g_dcompVisual);
    g_dcompVisual->SetContent(g_swapChain);
    g_dcompTarget->SetRoot(g_dcompVisual);
    g_dcomp->Commit();
    factory->Release(); adapter->Release(); dxgiDevice->Release();
    CreateRTV();
    return true;
}

// ---------- 显示/隐藏 ----------
void ResizeSwapChain(int h) {
    if (!g_swapChain || h == g_winH) return;
    g_winH = h;
    if (g_rtv) { g_rtv->Release(); g_rtv = NULL; }
    g_swapChain->ResizeBuffers(2, WIN_W, h, DXGI_FORMAT_B8G8R8A8_UNORM, 0);
    CreateRTV();
    if (g_dcomp) g_dcomp->Commit();
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    g_targetY = work.bottom - g_winH - 12;
    SetWindowPos(g_hwnd, HWND_TOPMOST, g_targetX, g_targetY,
        WIN_W, g_winH, SWP_NOACTIVATE);
}
int DesiredHeight() {
    int count = 0;
    for (size_t i = 0; i < g_tasks.size(); i++)
        if (g_tasks[i].tab == CurrentTabCode()) count++;
    int listH = count == 0 ? 120 : count * 42;
    if (listH > 260) listH = 260;   // 原版列表最高 260, 超出滚动
    return 210 + listH;
}
void ShowPopup() {
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    g_targetX = work.right - WIN_W - 12;
    g_targetY = work.bottom - g_winH - 12;
    g_anim = 0.0f;
    SetWindowPos(g_hwnd, HWND_TOPMOST, g_targetX, g_targetY + 16,
        WIN_W, g_winH, SWP_SHOWWINDOW);
    SetForegroundWindow(g_hwnd);
    g_focusInput = true;
}
void HidePopup() {
    ShowWindow(g_hwnd, SW_HIDE);
    // 隐藏时把工作集还给系统, 托盘常驻内存降下来
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
    g_lastHideTick = GetTickCount();
    g_dateTask = -1;
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
    HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp)) return TRUE;
    switch (msg) {
    case WM_SHOW_POPUP:
        ShowPopup();
        return 0;
    case WM_TRAY:
        if (lp == WM_LBUTTONUP) {
            if (IsWindowVisible(hwnd)) HidePopup();
            else if (GetTickCount() - g_lastHideTick > 300) ShowPopup();
        } else if (lp == WM_RBUTTONUP) {
            HMENU menu = CreatePopupMenu();
            AppendMenuW(menu, MF_STRING, 2002, g_chinese ? L"打开 TodoLite" : L"Open TodoLite");
            HMENU lang = CreatePopupMenu();
            AppendMenuW(lang, MF_STRING | (!g_chinese ? MF_CHECKED : 0), 2003, L"English");
            AppendMenuW(lang, MF_STRING | (g_chinese ? MF_CHECKED : 0), 2004, L"简体中文");
            AppendMenuW(menu, MF_POPUP, (UINT_PTR)lang,
                g_chinese ? L"语言" : L"Language");
            AppendMenuW(menu, MF_STRING, 2005, g_chinese ? L"关于" : L"About");
            AppendMenuW(menu, MF_STRING, 2001, g_chinese ? L"退出" : L"Quit");
            POINT pt; GetCursorPos(&pt);
            SetForegroundWindow(hwnd);
            int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTALIGN,
                pt.x, pt.y, 0, hwnd, NULL);
            DestroyMenu(menu);
            if (cmd == 2002) ShowPopup();
            else if (cmd == 2001) DestroyWindow(hwnd);
            else if (cmd == 2003) { g_chinese = false; SaveSettings(); }
            else if (cmd == 2004) { g_chinese = true; SaveSettings(); }
            else if (cmd == 2005) { g_showAbout = true; ShowPopup(); }
        }
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE && IsWindowVisible(hwnd)) HidePopup();
        return 0;
    case WM_DESTROY:
        Shell_NotifyIconW(NIM_DELETE, &g_nid);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

