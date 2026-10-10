cmake_minimum_required(VERSION 3.20)
project(RayTracy VERSION 0.1.0 LANGUAGES CXX)

# ============================================================================
# 根 CMakeLists —— 只做四件事
#   1) 定路径基准      cmake/paths.cmake
#   2) 定公共编译选项  cmake/options.cmake   → raytp_options
#   3) 引三方库        cmake/deps.cmake      → raytp::* / Qt6::* / Vulkan::*
#   4) 按序进子项目    add_subdirectory
#
# 分层:
#   sdk/   自定义库(SDK 层)  —— 可 install + find_package 给外部工程消费
#   ui/    可执行程序(UI 层) —— 消费 sdk/ 与 third_party/
#
# 子项目不再 include_directories、不再自己 find_package 三方库,
# 只 target_link_libraries(<自己的 target> PRIVATE raytp::xxx)。
# ============================================================================

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")


# ---- 1) 路径基准:ThirdLib 存在性检查 + _install 产物根 ----
include(paths)

# ---- 2) 公共编译选项:C++20 与 /Zc:__cplusplus,落在 raytp_options 上 ----
include(options)

# ---- 构建开关 ----
# CPU 是需要 Qt 的 GUI 程序;VulkanRender 等子项目不依赖 Qt。
# 关掉后下面整段 Qt 探测和 add_subdirectory(ui/CPU) 都会跳过,
# 于是可以在没装 Qt 的机器上单独配置/构建其余子项目:
#     cmake -DZS_BUILD_CPU=OFF ...
option(ZS_BUILD_CPU "构建 CPU 子项目(需要 Qt)" ON)

# ---- 3) 三方库:全部落成 target,供下面所有子项目直接链接 ----
include(deps)

# ---- 4) 子项目 ----
# SDK 层必须先于 UI 层:ui/CPU 要 link raytp::VulkanRender
add_subdirectory(sdk/VulkanRender)

if(ZS_BUILD_CPU)
    add_subdirectory(ui/CPU)
endif()
