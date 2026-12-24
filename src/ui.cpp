#include "app.h"
// ---------- 颜色: 照原图取色 ----------
static const ImU32 COL_BG = IM_COL32(242, 242, 245, 255);
static const ImU32 COL_TEXT = IM_COL32(29, 29, 31, 255);
static const ImU32 COL_SUB = IM_COL32(134, 134, 139, 255);
static const ImU32 COL_TABBG = IM_COL32(228, 228, 233, 255);
static const ImU32 COL_BLUE = IM_COL32(0, 122, 255, 255);
static const ImU32 COL_ORANGE = IM_COL32(255, 149, 0, 255);
static const ImU32 COL_DIVIDER = IM_COL32(216, 216, 220, 255);
static const ImU32 COL_INPUT = IM_COL32(233, 233, 236, 255);
static const ImU32 COL_BORDER = IM_COL32(199, 199, 204, 255);

// ---------- 绘制一帧 UI ----------
void DrawUI() {
    ImGuiIO& io = ImGui::GetIO();
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    // 大圆角 16 卡片, 四角外透明, ImGui 抗锯齿边缘
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(WIN_W, g_winH), COL_BG, 16.0f);

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(WIN_W, g_winH));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(22, 18));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 18.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 9.0f);
    ImGui::Begin("TodoLite", NULL,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImDrawList* wdl = ImGui::GetWindowDrawList();
    float winX = ImGui::GetWindowPos().x;

    // 标题 + 右上角模式开关
    ImGui::PushFont(g_fontTitle);
    ImGui::TextColored(ImVec4(0.11f, 0.11f, 0.12f, 1),
        g_plannerMode ? L("Planner", "周计划") : L("Todo", "待办"));
    ImGui::PopFont();
    ImVec2 swPos(winX + WIN_W - 22 - 48, ImGui::GetWindowPos().y + 20);
    ImGui::SetCursorScreenPos(swPos);
    if (ImGui::InvisibleButton("modeSwitch", ImVec2(48, 28))) {
        g_plannerMode = !g_plannerMode;
    }
    bool swHover = ImGui::IsItemHovered();
    wdl->AddRectFilled(swPos, ImVec2(swPos.x + 48, swPos.y + 28),
        g_plannerMode ? COL_BLUE : IM_COL32(210, 210, 215, 255), 14.0f);
    float knobX = swPos.x + (g_plannerMode ? 23 : 3);
    wdl->AddCircleFilled(ImVec2(knobX + 11, swPos.y + 14), 11,
        IM_COL32(255, 255, 255, 255));
    if (swHover) ImGui::SetTooltip(g_plannerMode ? L("Todo", "待办") : L("Planner", "周计划"));  // 提示写点下去切到哪边

    // 分隔线
    float divY = ImGui::GetWindowPos().y + 62;
    wdl->AddLine(ImVec2(winX + 22, divY), ImVec2(winX + WIN_W - 22, divY),
        COL_DIVIDER, 1.0f);
    ImGui::SetCursorPosY(72);

    // 页签: Todo 三个 / Planner 七个星期, 左对齐不满宽
    const char* todoTabs[3] = { L("Daily", "每日"), L("Weekly", "每周"), L("Monthly", "每月") };
    const char* weekTabs[7] = { L("M","一"), L("T","二"), L("W","三"), L("Th","四"), L("F","五"), L("S","六"), L("Su","日") };
    int tabCount = g_plannerMode ? 7 : 3;
    float slotW = WIN_W - 44 - 76;   // 页签与输入框左右对齐
    ImVec2 slotPos = ImGui::GetCursorScreenPos();
    wdl->AddRectFilled(slotPos, ImVec2(slotPos.x + slotW, slotPos.y + 34),
        COL_TABBG, 9.0f);
    float tabW = slotW / tabCount;
    for (int i = 0; i < tabCount; i++) {
        ImGui::SetCursorScreenPos(ImVec2(slotPos.x + tabW * i + 2, slotPos.y + 2));
        char id[32]; sprintf_s(id, "tab%d", i);
        if (ImGui::InvisibleButton(id, ImVec2(tabW - 4, 30))) {
            if (g_plannerMode) g_weekday = i; else g_currentTab = i;
        }
        bool sel = g_plannerMode ? (g_weekday == i) : (g_currentTab == i);
        ImVec2 r0(slotPos.x + tabW * i + 2, slotPos.y + 2);
        ImVec2 r1(r0.x + tabW - 4, r0.y + 30);
        if (sel) {
            wdl->AddRectFilled(ImVec2(r0.x, r0.y + 1), ImVec2(r1.x, r1.y + 1),
                IM_COL32(0, 0, 0, 28), 8.0f);
            wdl->AddRectFilled(r0, r1, IM_COL32(255, 255, 255, 255), 8.0f);
        }
        const char* label = g_plannerMode ? weekTabs[i] : todoTabs[i];
        ImVec2 ts = ImGui::CalcTextSize(label);
        wdl->AddText(ImVec2(r0.x + (tabW - 4 - ts.x) / 2, r0.y + (30 - ts.y) / 2),
            sel ? COL_TEXT : COL_SUB, label);
    }
    ImGui::SetCursorScreenPos(ImVec2(slotPos.x, slotPos.y + 48));

    // 输入框 + Add 按钮
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12, 9));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.91f, 0.91f, 0.925f, 1));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.11f, 0.11f, 0.12f, 1));
    ImGui::SetNextItemWidth(WIN_W - 44 - 76);
    if (g_focusInput) { ImGui::SetKeyboardFocusHere(); g_focusInput = false; }
    bool entered = ImGui::InputTextWithHint("##input", L("Add a task...", "添加任务..."),
        g_input, sizeof(g_input), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopStyleColor(2);
    if (entered) AddTask();
    ImGui::SameLine(0, 10);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0.48f, 1, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.1f, 0.55f, 1, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0, 0.4f, 0.85f, 1));
    if (ImGui::Button(L("Add", "添加"), ImVec2(66, 38))) AddTask();
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar();
    ImGui::Dummy(ImVec2(0, 8));

    // 任务列表(可滚动子区, 底部留给开机自启)
    float listH = g_winH - ImGui::GetCursorPosY() - 58;
    ImGui::BeginChild("tasks", ImVec2(0, listH), false);
    ImDrawList* ldl = ImGui::GetWindowDrawList();
    std::vector<int> vis;
    for (int i = 0; i < (int)g_tasks.size(); i++)
        if (g_tasks[i].tab == CurrentTabCode()) vis.push_back(i);
    std::stable_sort(vis.begin(), vis.end(), [](int a, int b) {
        if (g_tasks[a].pinned != g_tasks[b].pinned)
            return g_tasks[a].pinned;
        return g_tasks[a].order < g_tasks[b].order;
    });
    if (vis.empty()) {
        const char* dayNames[7] = { "Monday", "Tuesday", "Wednesday",
            "Thursday", "Friday", "Saturday", "Sunday" };
        const char* dayNamesZh[7] = { "周一", "周二", "周三", "周四", "周五", "周六", "周日" };
        std::string line1 = g_chinese
            ? (g_plannerMode ? std::string(dayNamesZh[g_weekday]) + "没有任务"
                             : std::string("没有") + todoTabs[g_currentTab] + "任务")
            : (g_plannerMode ? std::string("Nothing on ") + dayNames[g_weekday]
                             : std::string("No ") + todoTabs[g_currentTab] + " tasks");
        float iconCx = ImGui::GetCursorScreenPos().x +
            ImGui::GetContentRegionAvail().x / 2;
        float iconCy = ImGui::GetCursorScreenPos().y + 34;
        ldl->AddCircle(ImVec2(iconCx, iconCy), 13, COL_SUB, 0, 1.5f);
        ImVec2 ckp[3] = { ImVec2(iconCx - 6, iconCy), ImVec2(iconCx - 2, iconCy + 5),
                          ImVec2(iconCx + 7, iconCy - 5) };
        ldl->AddPolyline(ckp, 3, COL_SUB, 0, 1.5f);
        ImVec2 ts = ImGui::CalcTextSize(line1.c_str());
        ImGui::SetCursorPos(ImVec2((ImGui::GetContentRegionAvail().x - ts.x) / 2, 62));
        ImGui::TextColored(ImVec4(0.53f, 0.53f, 0.55f, 1), "%s", line1.c_str());
        const char* line2 = L("Add something above to get started.", "在上方添加任务开始吧。");
        ts = ImGui::CalcTextSize(line2);
        ImGui::SetCursorPosX((ImGui::GetContentRegionAvail().x - ts.x) / 2);
        ImGui::TextColored(ImVec4(0.53f, 0.53f, 0.55f, 1), "%s", line2);
    }
    int deleteIndex = -1;
    float firstRowY = ImGui::GetCursorScreenPos().y;
    if (g_dragTaskId >= 0 && !vis.empty()) {
        ImVec2 mp0 = ImGui::GetMousePos();
        int insert0 = (int)((mp0.y - firstRowY) / 42.0f + 0.5f);
        if (insert0 < 0) insert0 = 0;
        if (insert0 > (int)vis.size()) insert0 = (int)vis.size();
        int from = -1;
        for (size_t k = 0; k < vis.size(); k++)
            if (g_tasks[vis[k]].id == g_dragTaskId) from = (int)k;
        if (from >= 0) {
            int ti0 = vis[from];
            vis.erase(vis.begin() + from);
            int to = insert0 > from ? insert0 - 1 : insert0;
            if (to < 0) to = 0;
            if (to > (int)vis.size()) to = (int)vis.size();
            vis.insert(vis.begin() + to, ti0);
        }
    }
    for (size_t vi = 0; vi < vis.size(); vi++) {
        int ti = vis[vi];
        Task& t = g_tasks[ti];
        ImGui::PushID(ti);
        ImVec2 rowPos = ImGui::GetCursorScreenPos();
        float rowW = ImGui::GetContentRegionAvail().x;
        bool showDueEarly = !g_plannerMode && g_currentTab > 0;
        float rowAdvance = 42;
        // 圆圈勾选
        if (ImGui::InvisibleButton("check", ImVec2(30, 40))) {
            t.done = !t.done; SaveTasks();
        }
        ImVec2 c(rowPos.x + 13, rowPos.y + 20);
        if (t.done) {
            ldl->AddCircleFilled(c, 11, IM_COL32(52, 199, 89, 255));  // 视频里完成是绿色
            ImVec2 pts[3] = { ImVec2(c.x - 5, c.y), ImVec2(c.x - 1, c.y + 4),
                              ImVec2(c.x + 6, c.y - 4) };
            ldl->AddPolyline(pts, 3, IM_COL32(255, 255, 255, 255), 0, 2.0f);
        } else {
            ldl->AddCircle(c, 11, COL_BORDER, 0, 1.5f);
        }
        // 文字: 未完成可直接点击编辑(源码 TextField), 长文字框内滚动
        //       已完成显示删除线纯文本
        std::string utf8 = ToUtf8(t.text);
        float availW = rowW - 38 - (showDueEarly ? 150 : 48);  // 文字区不收窄
        if (!t.done) {
            // 缓冲按任务 id 存: 新增/删除让下标移位也不会串行;
            // 只在第一次出现时初始化, 删空文字不会被旧内容顶回来
            if (g_editBufs.find(t.id) == g_editBufs.end())
                g_editBufs[t.id] = utf8;
            std::string& buf = g_editBufs[t.id];
            buf.resize(1024, 0);
            ImGui::SetCursorScreenPos(ImVec2(rowPos.x + 34, rowPos.y + 4));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.11f, 0.11f, 0.12f, 1));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4, 6));
            ImGui::SetNextItemWidth(availW);
            if (ImGui::InputText("##edit", &buf[0], 1024)) {
                std::wstring nt = FromUtf8(std::string(buf.c_str()));
                size_t a = nt.find_first_not_of(L" \t");
                if (a != std::wstring::npos) {
                    size_t b = nt.find_last_not_of(L" \t");
                    t.text = nt.substr(a, b - a + 1);
                    SaveTasks();
                }
            }
            bool editActive = ImGui::IsItemActive();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(2);
            // 没在编辑时缓冲跟已保存文字同步(去掉首尾空格后的样子)
            buf = editActive ? std::string(buf.c_str()) : ToUtf8(t.text);
        } else {
            // 原版已完成是 SwiftUI Text, 长文字自动换行, 行高增高
            ImVec2 ts = ImGui::CalcTextSize(utf8.c_str(), NULL, false, availW);
            ldl->AddText(ImGui::GetFont(), ImGui::GetFontSize(),
                ImVec2(rowPos.x + 38, rowPos.y + 8), COL_SUB,
                utf8.c_str(), NULL, availW);
            // 删除线只画第一行, 和原版接近
            float firstLineW = ts.x < availW ? ts.x : availW;
            ldl->AddLine(ImVec2(rowPos.x + 38, rowPos.y + 18),
                ImVec2(rowPos.x + 38 + firstLineW, rowPos.y + 18), COL_SUB, 1.0f);
            if (ts.y + 16 > 42) rowAdvance = ts.y + 16;
        }
        // Weekly/Monthly: D-n 标签 + 日历图标
        bool showDue = showDueEarly;
        if (showDue) {
            if (t.due > 0) {
                int d = DaysUntilDue(t.due);
                char label[32];
                // 原版约定: 未来 D-天数 蓝, 今天 D-Day 橙, 过期 D+天数 红
                if (d == 0) strcpy_s(label, "D-Day");
                else if (d > 0) sprintf_s(label, "D-%d", d);
                else sprintf_s(label, "D+%d", -d);
                ImVec2 ls = ImGui::CalcTextSize(label);
                ldl->AddText(ImVec2(rowPos.x + rowW - 94 - ls.x,
                    rowPos.y + (40 - ls.y) / 2),
                    d < 0 ? IM_COL32(255,59,48,255) : (d == 0 ? COL_ORANGE : COL_BLUE), label);
            }
            ImGui::SetCursorScreenPos(ImVec2(rowPos.x + rowW - 60, rowPos.y + 6));
            if (ImGui::InvisibleButton("cal", ImVec2(28, 28))) {
                // 再点一次日历是关弹窗: 只关弹窗, 这一行照常画完,
                // 不能 continue 跳过行高推进, 否则下一行会叠上来闪一下
                if (g_dateTask == ti) g_dateTask = -1;
                else g_dateTask = ti;
                SYSTEMTIME now; GetLocalTime(&now);
                g_calYear = now.wYear; g_calMonth = now.wMonth;
                if (t.due > 0) {
                    g_calYear = t.due / 10000;
                    g_calMonth = (t.due / 100) % 100;
                }
            }
            float cx = rowPos.x + rowW - 55, cy = rowPos.y + 11;
            ImU32 calCol = t.due > 0 ? COL_BLUE : COL_SUB;  // 源码: 有日期蓝, 没日期灰
            ldl->AddRect(ImVec2(cx, cy), ImVec2(cx + 18, cy + 17), calCol, 3.0f, 0, 1.5f);
            ldl->AddLine(ImVec2(cx, cy + 5), ImVec2(cx + 18, cy + 5), calCol, 1.5f);
            if (t.due > 0) {
                ImVec2 ck[3] = { ImVec2(cx + 5, cy + 11), ImVec2(cx + 8, cy + 14),
                                 ImVec2(cx + 13, cy + 8) };
                ldl->AddPolyline(ck, 3, calCol, 0, 1.5f);
            }
        }
        // 置顶图钉: 功能区最左
        float pinX = rowPos.x + rowW - (showDue ? 90 : 60);
        ImGui::SetCursorScreenPos(ImVec2(pinX, rowPos.y + 6));
        if (ImGui::InvisibleButton("pin", ImVec2(28, 28))) {
            t.pinned = !t.pinned; SaveTasks();
        }
        ImU32 pinCol = t.pinned ? COL_BLUE : COL_SUB;
        float px = pinX + 14, py = rowPos.y + 13;
        ldl->AddCircleFilled(ImVec2(px, py), 5, pinCol);
        ImVec2 body[4] = { ImVec2(px - 6, py + 5), ImVec2(px + 6, py + 5),
                           ImVec2(px + 3, py + 11), ImVec2(px - 3, py + 11) };
        ldl->AddConvexPolyFilled(body, 4, pinCol);
        ldl->AddLine(ImVec2(px, py + 11), ImVec2(px, py + 19), pinCol, 2.0f);
        // 长按功能区拖拽: 按住 350ms 后进入拖拽, 短按还是点按钮
        ImVec2 mp = ImGui::GetMousePos();
        bool inFunc = mp.x >= pinX - 70 && mp.x <= rowPos.x + rowW &&
                      mp.y >= rowPos.y && mp.y <= rowPos.y + rowAdvance;
        if (inFunc && ImGui::IsMouseClicked(0)) {
            g_pressTaskId = t.id; g_pressTick = GetTickCount();
        }
        if (g_pressTaskId == t.id && ImGui::IsMouseDown(0) &&
            GetTickCount() - g_pressTick > 200)
            g_dragTaskId = t.id;
        if (g_dragTaskId == t.id) {
            // 被拖的行跟着鼠标走: 原位置变淡, 鼠标处画浮动行
            int insert = (int)((mp.y - firstRowY) / 42.0f + 0.5f);
            if (insert < 0) insert = 0;
            if (insert > (int)vis.size()) insert = (int)vis.size();
            ImDrawList* fdl = ImGui::GetForegroundDrawList();
            // 原位置盖住, 只剩跟着鼠标的那一份
            fdl->AddRectFilled(ImVec2(rowPos.x, rowPos.y),
                ImVec2(rowPos.x + rowW, rowPos.y + 42),
                IM_COL32(242, 242, 245, 255), 8.0f);
            float ghostY = mp.y - 21;
            fdl->AddRectFilled(ImVec2(rowPos.x, ghostY),
                ImVec2(rowPos.x + rowW, ghostY + 42),
                IM_COL32(255, 255, 255, 235), 8.0f);
            fdl->AddRect(ImVec2(rowPos.x, ghostY),
                ImVec2(rowPos.x + rowW, ghostY + 42),
                IM_COL32(210, 210, 215, 255), 8.0f, 0, 1.0f);
            fdl->AddText(ImVec2(rowPos.x + 38, ghostY + 10),
                IM_COL32(28, 28, 30, 255), utf8.c_str());
            bool mouseGone = !(GetAsyncKeyState(VK_LBUTTON) & 0x8000) ||
                mp.x < 0 || mp.x > WIN_W || mp.y < 0 || mp.y > g_winH;
            if (mouseGone && ImGui::IsMouseDown(0)) {
                g_dragTaskId = -1; g_pressTaskId = -1;
            } else if (!ImGui::IsMouseDown(0)) {
                int target = insert;
                if (target > (int)vi) target--;
                if (target < 0) target = 0;
                if (target >= (int)vis.size()) target = (int)vis.size() - 1;
                int pinnedCount = 0;
                for (size_t k = 0; k < vis.size(); k++)
                    if (g_tasks[vis[k]].pinned && vis[k] != ti) pinnedCount++;
                std::vector<int> order = vis;
                order.erase(order.begin() + vi);
                order.insert(order.begin() + target, ti);
                for (size_t k = 0; k < order.size(); k++)
                    g_tasks[order[k]].order = (int)k * 10;
                t.pinned = target < pinnedCount ||
                    (t.pinned && target == pinnedCount);
                SaveTasks();
                g_dragTaskId = -1; g_pressTaskId = -1;
            }
        }
        if (!ImGui::IsMouseDown(0) && g_dragTaskId != t.id) {
            g_pressTaskId = -1;
        }
        // 删除垃圾桶
        ImGui::SetCursorScreenPos(ImVec2(rowPos.x + rowW - 30, rowPos.y + 6));
        if (ImGui::InvisibleButton("del", ImVec2(28, 28))) deleteIndex = ti;
        float tx = rowPos.x + rowW - 23, ty = rowPos.y + 13;
        ldl->AddLine(ImVec2(tx, ty), ImVec2(tx + 14, ty), COL_SUB, 1.5f);
        ldl->AddLine(ImVec2(tx + 2, ty), ImVec2(tx + 3, ty + 15), COL_SUB, 1.5f);
        ldl->AddLine(ImVec2(tx + 12, ty), ImVec2(tx + 11, ty + 15), COL_SUB, 1.5f);
        ldl->AddLine(ImVec2(tx + 3, ty + 15), ImVec2(tx + 11, ty + 15), COL_SUB, 1.5f);
        ldl->AddLine(ImVec2(tx + 5, ty - 3), ImVec2(tx + 9, ty - 3), COL_SUB, 1.5f);
        ImGui::SetCursorScreenPos(ImVec2(rowPos.x, rowPos.y + rowAdvance));
        ImGui::Dummy(ImVec2(0, 0));
        ImGui::PopID();
    }
    if (deleteIndex >= 0) {
        g_editBufs.erase(g_tasks[deleteIndex].id);
        g_tasks.erase(g_tasks.begin() + deleteIndex);
        SaveTasks();
    }
    ImGui::EndChild();

    // 底部开机自启
    float footY = g_winH - 44;
    wdl->AddLine(ImVec2(winX + 22, ImGui::GetWindowPos().y + footY - 8),
        ImVec2(winX + WIN_W - 22, ImGui::GetWindowPos().y + footY - 8),
        COL_DIVIDER, 1.0f);
    ImGui::SetCursorPosY(footY);
    bool autoStart = g_autoStart;
    // 压了几层颜色就弹几层: 必须记勾选前的值, 不能拿勾选后的值判断,
    // 否则从关到开会多弹一层(样式栈下溢), 从开到关会漏弹一层
    bool wasAutoStart = autoStart;
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.85f, 0.85f, 0.87f, 1));
    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1, 1, 1, 1));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.11f, 0.11f, 0.12f, 1));
    if (wasAutoStart)
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0.48f, 1, 1));
    if (ImGui::Checkbox(L("Launch at login", "开机自启"), &autoStart)) {
        WriteAutoStart(autoStart);
    }
    if (wasAutoStart) ImGui::PopStyleColor();
    ImGui::PopStyleColor(3);
    ImGui::End();
    ImGui::PopStyleVar(3);
    (void)io;
}

// ---------- 关于弹窗 ----------
void DrawAbout() {
    if (!g_showAbout) return;
    // 模态弹窗: 点弹窗外直接关闭, 和日历一致, 不闪烁
    static bool wasOpen = false;
    ImGui::SetNextWindowPos(ImVec2(30, 80));
    if (!wasOpen) ImGui::SetNextWindowFocus();
    wasOpen = true;
    ImGui::SetNextWindowSize(ImVec2(WIN_W - 60, 330));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(24, 20));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(1, 1, 1, 1));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.11f, 0.11f, 0.12f, 1));
    ImGui::Begin("about", NULL,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoScrollWithMouse);
    // 标题和版本固定, 不随正文滚动
    float titleY = ImGui::GetCursorPosY();
    ImGui::PushFont(g_fontTitle);
    ImGui::Text("TodoLite");
    ImGui::PopFont();
    ImGui::SameLine(0, 8);
    ImGui::SetCursorPosY(titleY + 5);   // 版本号和标题底对齐
    ImGui::TextColored(ImVec4(0.53f,0.53f,0.55f,1), "v1.0");
    ImGui::SetCursorPosY(titleY + 34);
    ImGui::Dummy(ImVec2(0, 4));
    // 正文区可滚动
    ImGui::BeginChild("aboutBody", ImVec2(-1, 190), false);
    ImGui::TextWrapped("%s", L(
        "A lightweight tray todo widget. Daily / Weekly / Monthly lists, "
        "weekly planner, due dates with D-Day labels. "
        "Data stays on your computer.",
        "轻量托盘待办小工具。每日 / 每周 / 每月清单，周计划，"
        "截止日 D-Day 标签。数据只存在你自己的电脑上。"));
    ImGui::Dummy(ImVec2(0, 10));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.53f,0.53f,0.55f,1));
    ImGui::TextWrapped("%s", L(
        "Windows version developed by WanBieKe, recreated from the macOS Todo Widget.",
        "Windows 版由万别客开发，复刻自 macOS 的 Todo Widget。"));
    ImGui::TextColored(ImVec4(0.0f, 0.48f, 1.0f, 1.0f),
        "github.com/wbkcpp/TodoLite");
    if (ImGui::IsItemClicked())
        ShellExecuteW(NULL, L"open", L"https://github.com/wbkcpp/TodoLite",
            NULL, NULL, SW_SHOWNORMAL);
    ImGui::TextWrapped("github.com/andrewcjh27/Todo-Widget");
    ImGui::PopStyleColor();
    ImGui::EndChild();
    ImGui::Dummy(ImVec2(0, 6));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0.48f, 1, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.1f, 0.55f, 1, 1));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, 1));
    if (ImGui::Button(L("Close", "关闭"), ImVec2(-1, 36))) {
        g_showAbout = false; wasOpen = false;
    }
    ImGui::PopStyleColor(3);
    ImGui::End();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
}

// ---------- 截止日月历弹窗 (ImGui 自绘) ----------
void DrawDatePicker() {
    // 弹窗开着时任务被删掉, 下标会失效: 先挡住, 免得写到不存在的任务上
    if (g_dateTask < 0 || g_dateTask >= (int)g_tasks.size()) {
        g_dateTask = -1;
        return;
    }
    // 先算本月几行, 弹窗高度动态, 不空一行也不遮挡
    SYSTEMTIME first0 = {};
    first0.wYear = (WORD)g_calYear; first0.wMonth = (WORD)g_calMonth; first0.wDay = 1;
    FILETIME ft0; SystemTimeToFileTime(&first0, &ft0);
    SYSTEMTIME back0; FileTimeToSystemTime(&ft0, &back0);
    int firstWd0 = (back0.wDayOfWeek + 6) % 7;
    static const int mdays0[12] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    int days0 = mdays0[g_calMonth - 1];
    if (g_calMonth == 2 &&
        ((g_calYear % 4 == 0 && g_calYear % 100 != 0) || g_calYear % 400 == 0))
        days0 = 29;
    int rows = (firstWd0 + days0 + 6) / 7;
    float pickerH = 78 + rows * 30 + 44;
    ImGui::SetNextWindowPos(ImVec2(WIN_W - 272, 140));
    ImGui::SetNextWindowSize(ImVec2(252, pickerH));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 14.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14, 12));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(1, 1, 1, 1));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.11f, 0.11f, 0.12f, 1));
    ImGui::Begin("datePicker", NULL,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);
    if (ImGui::Button("<##prev", ImVec2(36, 30))) {
        g_calMonth--; if (g_calMonth < 1) { g_calMonth = 12; g_calYear--; }
    }
    ImGui::SameLine();
    char title[32];
    sprintf_s(title, "%d-%02d", g_calYear, g_calMonth);
    float tw = ImGui::CalcTextSize(title).x;
    ImGui::SetCursorPosX((252 - tw) / 2);
    ImGui::Text("%s", title);
    ImGui::SameLine(252 - 50);
    if (ImGui::Button(">##next", ImVec2(36, 30))) {
        g_calMonth++; if (g_calMonth > 12) { g_calMonth = 1; g_calYear++; }
    }
    const char* wd[7] = { "M", "T", "W", "Th", "F", "S", "Su" };
    for (int i = 0; i < 7; i++) {
        if (i) ImGui::SameLine(14 + i * 32);
        ImGui::TextColored(ImVec4(0.53f, 0.53f, 0.55f, 1), "%s", wd[i]);
    }
    SYSTEMTIME first = {};
    first.wYear = (WORD)g_calYear; first.wMonth = (WORD)g_calMonth; first.wDay = 1;
    FILETIME ft; SystemTimeToFileTime(&first, &ft);
    SYSTEMTIME back; FileTimeToSystemTime(&ft, &back);
    int firstWeekday = (back.wDayOfWeek + 6) % 7;
    static const int mdays[12] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    int days = mdays[g_calMonth - 1];
    if (g_calMonth == 2 &&
        ((g_calYear % 4 == 0 && g_calYear % 100 != 0) || g_calYear % 400 == 0))
        days = 29;
    SYSTEMTIME now; GetLocalTime(&now);
    for (int cell = 0; cell < 42; cell++) {
        int day = cell - firstWeekday + 1;
        int col = cell % 7, row = cell / 7;
        ImGui::SetCursorPos(ImVec2(14 + col * 32, 78 + row * 30));
        if (day < 1 || day > days) continue;
        char label[8]; sprintf_s(label, "%d", day);
        bool isToday = now.wYear == g_calYear && now.wMonth == g_calMonth &&
                       now.wDay == day;
        if (isToday) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0.48f, 1, 1));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, 1));
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.93f,0.93f,0.95f,1));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.88f,0.88f,0.91f,1));
        }
        ImGui::PushID(cell);
        if (ImGui::Button(label, ImVec2(28, 26))) {
            g_tasks[g_dateTask].due = g_calYear * 10000 + g_calMonth * 100 + day;
            SaveTasks();
            g_dateTask = -1;
        }
        ImGui::PopID();
        ImGui::PopStyleColor(isToday ? 2 : 3);
    }
    ImGui::SetCursorPos(ImVec2(14, 78 + rows * 30 + 6));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.95f,0.95f,0.96f,1));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.9f,0.9f,0.92f,1));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,0.23f,0.19f,1));
    if (ImGui::Button(L("Clear date", "清除日期"))) {
        g_tasks[g_dateTask].due = 0;
        SaveTasks();
        g_dateTask = -1;
    }
    ImGui::PopStyleColor(4);
    ImGui::End();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
    if (ImGui::IsMouseClicked(0)) {
        ImVec2 mp = ImGui::GetMousePos();
        bool inside = mp.x >= WIN_W - 272 && mp.x <= WIN_W - 20 &&
                      mp.y >= 140 && mp.y <= 140 + pickerH;
        if (!inside) g_dateTask = -1;
    }
}

