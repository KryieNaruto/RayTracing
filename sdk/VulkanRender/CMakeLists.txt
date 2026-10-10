# ============================================================================
# SDK 层 · VulkanRender —— 纯渲染库,不依赖 Qt
#
# 目录约定:
#   include/   公开头 —— 会被 install 出去,外部 exe 工程能看到
#   src/       实现与私有头 —— 不外露,不 install
#
# 【⚠ 硬约束】target 名必须字面等于 VulkanRender,不能随意改:
#   include/PreInclude.h 靠 CMake 自动注入的 VulkanRender_EXPORTS 宏区分
#   dllexport / dllimport。CMake 只对「正在构建的 SHARED 库自身」注入
#   <targetname>_EXPORTS,所以目标名一变,导出宏就静默失效 ——
#   库照样编得过、链得上,但一个符号都不导出,消费方全部报 LNK2019。
#
# 【复用方式】复制本目录新建同类 SDK:
#   1. 改下面 RAYTP_LIB_NAME
#   2. 同步改 include/PreInclude.h 里的 <RAYTP_LIB_NAME>_EXPORTS 宏 —— 漏改就是上面那个坑
# ============================================================================
set(RAYTP_LIB_NAME VulkanRender)

# ---- 实现:只收 src/。本目录根的散件(如 main.cpp)不参与编译 ----
# CONFIGURE_DEPENDS:构建期重跑 glob,文件增删会自动触发重新生成构建系统
file(GLOB_RECURSE LIB_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cxx"
)

file(GLOB_RECURSE LIB_HEADS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hxx"
)
# ---- 公开头清单:install 时按这个列表拷到 _install/include/ ----
# 同时也作为 target 源文件列进去,纯粹为了让 IDE 可见 ——
# VS 的解决方案资源管理器只显示 target 源文件列表里的文件,
# 不是磁盘上有什么就显示什么。头文件被列入 target 不会参与编译。
set(RAYTP_PUBLIC_HEADERS
    ${LIB_HEADS}
)

add_library(${RAYTP_LIB_NAME} SHARED
    ${LIB_SOURCES}
    ${LIB_HEADS}
    ${RAYTP_PUBLIC_HEADERS}
)
add_library(raytp::${RAYTP_LIB_NAME} ALIAS ${RAYTP_LIB_NAME})

# ---- 包含目录 ----
#   BUILD_INTERFACE   :树内消费方(ui/CPU 等)直接吃源码目录,改了立马生效
#   INSTALL_INTERFACE :装完之后的外部消费方吃 _install/include
#   PRIVATE src/      :私有头只给自己编译用,不外露 —— 这正是 SDK 层的边界
target_include_directories(${RAYTP_LIB_NAME}
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:include>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

# ---- 三方依赖:由根 cmake/deps.cmake 统一提供成 target ----
# 全部 PRIVATE:公开头里没有出现 GLFW/Vulkan 类型,依赖不往消费方传播。
# SHARED 库的 PRIVATE 依赖也不会进导出接口(所以下面的 install(EXPORT) 不会报错)。
target_link_libraries(${RAYTP_LIB_NAME}
    PRIVATE
        raytp::tinyobj
        raytp::glfw
        Vulkan::Vulkan
        raytp_options
        raytp::imgui          # 即时 UI 静态库(自带 glfw/vulkan 后端与 FreeType)
                              # 目前还没有代码引用它 → 链接器不会拉入 imgui 的目标文件
)

# ---- 产物输出:dll 进 _install/bin,导入库 .lib 进 _install/lib ----
# Debug/Release 同目录,不带 Debug 子文件夹
set_target_properties(${RAYTP_LIB_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_DEBUG   "${RAYTP_INSTALL_BIN}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${RAYTP_INSTALL_BIN}"
    LIBRARY_OUTPUT_DIRECTORY_DEBUG   "${RAYTP_INSTALL_LIB}"
    LIBRARY_OUTPUT_DIRECTORY_RELEASE "${RAYTP_INSTALL_LIB}"
    ARCHIVE_OUTPUT_DIRECTORY_DEBUG   "${RAYTP_INSTALL_LIB}"
    ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${RAYTP_INSTALL_LIB}"
)

# ============================================================================
# 安装:二进制 + 公开头 + CMake 包配置
# ============================================================================
# 注意:这里不写 `INCLUDES DESTINATION include`。
# 导出接口里的包含目录已经由上面 target_include_directories 的
# `$<INSTALL_INTERFACE:include>` 提供;两处都写会让生成的
# RayTracingSDKTargets.cmake 出现重复项
# (INTERFACE_INCLUDE_DIRECTORIES ".../include;.../include")。
install(TARGETS ${RAYTP_LIB_NAME}
    EXPORT      RayTracingSDKTargets
    RUNTIME     DESTINATION bin
    LIBRARY     DESTINATION lib
    ARCHIVE     DESTINATION lib
)

# 公开头按扁平布局装到 _install/include/
# 消费方写 #include <VulkanApplication.h>
install(FILES ${RAYTP_PUBLIC_HEADERS} DESTINATION include)

# 导出 target:外部工程可 target_link_libraries(app PRIVATE RayTracing::VulkanRender)
install(EXPORT RayTracingSDKTargets
    NAMESPACE   RayTracing::
    FILE        RayTracingSDKTargets.cmake
    DESTINATION lib/cmake/RayTracingSDK
)

# 包配置文件:让外部工程能 find_package(RayTracingSDK REQUIRED)
include(CMakePackageConfigHelpers)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/RayTracingSDKConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/RayTracingSDKConfig.cmake"
    INSTALL_DESTINATION lib/cmake/RayTracingSDK
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/RayTracingSDKConfigVersion.cmake"
    VERSION       ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/RayTracingSDKConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/RayTracingSDKConfigVersion.cmake"
    DESTINATION lib/cmake/RayTracingSDK
)
