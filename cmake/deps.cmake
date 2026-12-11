# ============================================================================
# 三方库唯一真源 —— 全工程的三方依赖只在这条链上声明一次
#
#   third_party/CMakeLists.txt   把 ../ThirdLib 里的库包成 raytp::* target
#   Qt / Vulkan                  能被 find_package 找到的,在这里 find 一次
#
# 由根 CMakeLists.txt 在 add_subdirectory(子项目) **之前** include,
# 这样任何子项目里都能直接用 raytp::glm / Qt6::Widgets / Vulkan::Vulkan。
# ============================================================================

# ---- 1) 外部 ThirdLib:包成 raytp::glm / raytp::tinyobj / raytp::vma / raytp::glfw ----
add_subdirectory("${CMAKE_SOURCE_DIR}/third_party" third_party)

# ---- 2) Vulkan ----
# main.cpp 用 #define GLFW_INCLUDE_VULKAN + <GLFW/glfw3.h> 拉进 <vulkan/vulkan.h>,
# 并调用 vkEnumerateInstanceExtensionProperties。
# CMake 自带的 FindVulkan 认 VULKAN_SDK 环境变量；Ubuntu 上通常由系统包
# libvulkan-dev 提供（本机当前未安装 Vulkan SDK / libvulkan-dev，迁移待补齐）。
find_package(Vulkan REQUIRED)
message(STATUS "[Vulkan] ${Vulkan_VERSION}  ${Vulkan_INCLUDE_DIR}")

# ---- 3) Qt ----
# CPU 是需要 Qt 的 GUI 程序;ZS_BUILD_CPU=OFF 时整段跳过,
# 于是可以在没装 Qt 的机器上单独配置/构建其余子项目。
if(ZS_BUILD_CPU)
    # 【平台注意】以下用 windeployqt 做 Qt 运行库部署，是 Windows/MSVC 的实现。
    #   Ubuntu 原生不存在 windeployqt.exe；迁移到 Linux 需改用系统 Qt6
    #   （apt 的 qt6-base-dev 等）并替换本段部署逻辑。
    #   当前 Ubuntu 环境 CMake 已由 pipx 提供（4.5.1），但 Qt6 尚未安装（迁移待补齐），此分支尚不可用。
    #
    # 从系统 PATH 定位 windeployqt,不写死任何路径
    # (find_program 不传 HINTS/PATHS,否则等于又写死了)
    find_program(WINDEPLOYQT_EXE NAMES windeployqt windeployqt6)
    if(NOT WINDEPLOYQT_EXE)
        message(FATAL_ERROR
            "系统 PATH 中找不到 windeployqt；它是 Windows/MSVC 的 Qt 部署工具。\n"
            "Ubuntu 上请改用系统 Qt6（例如 apt 安装 qt6-base-dev），并替换本段部署逻辑。\n"
            "也可以在 configure 时显式指定:-DWINDEPLOYQT_EXE=<完整路径>")
    endif()

    # .../bin/windeployqt 退两层 → Qt 根目录
    get_filename_component(_qt_bin  "${WINDEPLOYQT_EXE}" DIRECTORY)
    get_filename_component(QT_ROOT "${_qt_bin}"          DIRECTORY)
    message(STATUS "[Qt] 从系统 PATH 找到: ${QT_ROOT}")

    # 必须在子项目 find_package(Qt6) 之前设好;用 APPEND 而不是覆盖,
    # 这样不会丢掉用户从命令行传进来的 CMAKE_PREFIX_PATH
    list(APPEND CMAKE_PREFIX_PATH "${QT_ROOT}")

    # Qt6 也归这里 find 一次,子项目只管链 Qt6::Widgets
    find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
endif()
