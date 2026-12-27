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
