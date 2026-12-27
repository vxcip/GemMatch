cmake_minimum_required(VERSION 3.16)
if(POLICY CMP0141)
    # MSVC 调试信息写入各自的对象文件，避免并行编译依赖共享 PDB 服务。
    cmake_policy(SET CMP0141 NEW)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")
endif()

project(gem_match LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# 核心算法库可供界面程序和测试程序共同使用。
add_library(gem STATIC gem.c gem.h)
target_include_directories(gem PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

# 控制台游戏和自动测试分别拥有自己的 main 函数。
add_executable(gem_console main.c boards.c boards.h)
target_link_libraries(gem_console PRIVATE gem)

add_executable(gem_tests tests.c boards.c boards.h)
target_link_libraries(gem_tests PRIVATE gem)

# CLion 默认从构建目录启动程序，复制数据文件后也可直接运行 gem_tests。
configure_file(boards.txt boards.txt COPYONLY)

if(MSVC)
    target_compile_options(gem PRIVATE /utf-8 /W4)
    target_compile_options(gem_console PRIVATE /utf-8 /W4)
    target_compile_options(gem_tests PRIVATE /utf-8 /W4)
endif()

enable_testing()
add_test(NAME gem_regression COMMAND gem_tests --core)
add_test(NAME gem_boards COMMAND gem_tests --boards boards.txt)
add_test(NAME gem_showcase COMMAND gem_tests --showcase)

# B 组交互逻辑保持为 C11，不依赖图形库，可独立测试。
add_library(gem_ui STATIC ui.c ui.h presets.c presets.h)
target_link_libraries(gem_ui PUBLIC gem)
if(MSVC)
    target_compile_options(gem_ui PRIVATE /utf-8 /W4)
endif()

# 窗口和资源只在 Windows 构建。只有 GDI+ 绘图适配层使用 C++。
option(GEM_BUILD_GUI "Build the Windows game window" ON)
if(WIN32 AND GEM_BUILD_GUI)
    enable_language(CXX)
    enable_language(RC)
    add_executable(gem_gui WIN32 win_main.c draw.cpp draw.h assets.rc)
    set_target_properties(gem_gui PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED YES)
    target_link_libraries(gem_gui PRIVATE gem_ui gdiplus shlwapi user32 gdi32)
    if(MSVC)
        target_compile_options(gem_gui PRIVATE "$<$<COMPILE_LANGUAGE:C,CXX>:/utf-8;/W4>")
    elseif(MINGW)
        # 让 exe 可单独分发，无需额外安装 MinGW 运行库。
        target_link_options(gem_gui PRIVATE -static)
    endif()
endif()

add_executable(gem_ui_tests ui_tests.c)
target_link_libraries(gem_ui_tests PRIVATE gem_ui)
if(MSVC)
    target_compile_options(gem_ui_tests PRIVATE /utf-8 /W4)
endif()
add_test(NAME gem_interaction COMMAND gem_ui_tests)
