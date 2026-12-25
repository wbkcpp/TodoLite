# TodoLite - Visual Studio / CMake 构建配置
# 作者: 万别客 (WanBieKe)
# 用法: Visual Studio 打开本目录 (文件 > 打开 > 文件夹), 自动配置后选 x64 编译
cmake_minimum_required(VERSION 3.20)
project(TodoLite CXX)

add_executable(TodoLite WIN32
    src/main.cpp
    src/data.cpp
    src/platform.cpp
    src/ui.cpp
    imgui/imgui.cpp
    imgui/imgui_draw.cpp
    imgui/imgui_widgets.cpp
    imgui/imgui_tables.cpp
    imgui/backends/imgui_impl_win32.cpp
    imgui/backends/imgui_impl_dx11.cpp
    app.rc
)

target_include_directories(TodoLite PRIVATE . src imgui)
target_compile_features(TodoLite PRIVATE cxx_std_14)
target_compile_options(TodoLite PRIVATE /utf-8 /EHsc)
# 入口是 wWinMain (宽字符版), 子系统 Windows (无控制台窗口)
target_link_options(TodoLite PRIVATE /ENTRY:wWinMainCRTStartup /SUBSYSTEM:WINDOWS)
target_link_libraries(TodoLite PRIVATE
    d3d11 dxgi dcomp shell32 advapi32 dwmapi user32 gdi32 comctl32)
# 静态链接运行时库, exe 拷到别的电脑不用装 VC++ 运行库,Github我发布的没有静态链接运行时库,所以文件小一点
set_property(TARGET TodoLite PROPERTY
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
