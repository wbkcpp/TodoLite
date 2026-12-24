# TodoLite

作者: 万别客 (WanBieKe)

Windows 托盘待办小工具, 复刻自 macOS 的 Todo Widget
(原项目: github.com/andrewcjh27/Todo-Widget)。
C++ + Dear ImGui + DirectX11, 单 exe 约 1MB, 实测内存约 3MB。

## 用法
- 点托盘图标打开/关闭小窗, 点别处自动隐藏; 右键托盘有打开/语言/关于/退出
- 右上角开关切换 Todo / Planner
  - Todo: Daily / Weekly / Monthly (每日 / 每周 / 每月)
  - Planner: 周一到周日, 默认停在今天
- Weekly / Monthly 点日历图标选截止日:
  未来显示 D-天数(蓝), 今天 D-Day(橙), 过期 D+天数(红)
- 输入回车或 Add 添加; 任务文字可直接点击编辑; 圆圈勾选完成, 垃圾桶删除
- 图钉置顶; 长按右侧功能区拖拽排序, 拖动时实时让位
- Launch at login 开机自启 (开机只进托盘, 不弹窗)
- 托盘右键可切换 English / 简体中文
- 生僻字也能正常显示(用到时自动补字形, 不预加载全字集省内存)

## 演示
<img width="720" height="765" alt="demo" src="https://github.com/user-attachments/assets/be5d956c-2b8a-45e9-889c-d5327b8bcb89" />

## 数据
%APPDATA%\TodoLite\ (任务和设置都在这里, 不联网)

## 源码结构
- src/app.h 全局状态与声明
- src/data.cpp 任务存取、设置、开机自启
- src/platform.cpp DirectX11、窗口、托盘
- src/ui.cpp 界面绘制、拖拽、关于、日历
- src/main.cpp 入口与主循环

## 编译
需要 Dear ImGui v1.91.5 源码放 imgui/ 目录, 然后:
zig c++ -target x86_64-windows-gnu -O2 -std=c++14 -municode -s -o TodoLite.exe src/main.cpp src/data.cpp src/platform.cpp src/ui.cpp imgui/imgui.cpp imgui/imgui_draw.cpp imgui/imgui_widgets.cpp imgui/imgui_tables.cpp imgui/backends/imgui_impl_win32.cpp imgui/backends/imgui_impl_dx11.cpp app.res -Isrc -Iimgui -ld3d11 -ldxgi -ld3dcompiler_47 -lshell32 -ladvapi32 -ldwmapi -ldcomp -luser32 -lgdi32 -lcomctl32 -Wl,--subsystem,windows

GitHub Actions 会自动编译, imgui 源码已随仓库提供。

## 许可
MIT, 见 LICENSE。

感谢 [Linux.do](https://linux.do/) 社区。
