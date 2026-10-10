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
# CMake 自带的 FindVulkan 认 VULKAN_SDK 环境变量(本机 = D:\env\VulkanSDK\1.4.357.0)。
find_package(Vulkan REQUIRED)
message(STATUS "[Vulkan] ${Vulkan_VERSION}  ${Vulkan_INCLUDE_DIR}")

# ---- 3) Qt ----
# CPU 是需要 Qt 的 GUI 程序;ZS_BUILD_CPU=OFF 时整段跳过,
# 于是可以在没装 Qt 的机器上单独配置/构建其余子项目。
if(ZS_BUILD_CPU)
    # 从系统 PATH 定位 windeployqt,不写死任何路径
    # (find_program 不传 HINTS/PATHS,否则等于又写死了)
    find_program(WINDEPLOYQT_EXE NAMES windeployqt windeployqt6)
    if(NOT WINDEPLOYQT_EXE)
        message(FATAL_ERROR
            "系统 PATH 中找不到 windeployqt.exe。\n"
            "请把 Qt 的 bin 目录加入系统 PATH,例如:\n"
            "    D:/env/qt/6.9.3/6.9.3/msvc2022_64/bin\n"
            "也可以在 configure 时显式指定:-DWINDEPLOYQT_EXE=<完整路径>")
    endif()

    # .../msvc2022_64/bin/windeployqt.exe 退两层 → .../msvc2022_64
    get_filename_component(_qt_bin  "${WINDEPLOYQT_EXE}" DIRECTORY)
    get_filename_component(QT_ROOT "${_qt_bin}"          DIRECTORY)
    message(STATUS "[Qt] 从系统 PATH 找到: ${QT_ROOT}")

    # 必须在子项目 find_package(Qt6) 之前设好;用 APPEND 而不是覆盖,
    # 这样不会丢掉用户从命令行传进来的 CMAKE_PREFIX_PATH
    list(APPEND CMAKE_PREFIX_PATH "${QT_ROOT}")

    # Qt6 也归这里 find 一次,子项目只管链 Qt6::Widgets
    find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
endif()
