# ============================================================================
# 路径基准 —— 全工程只在这里出现一次
# 由根 CMakeLists.txt 用 include(paths) 引入,必须在 add_subdirectory 之前
#
# 【当前环境】Ubuntu 24.04 (x86_64)。CMake / Ninja 已由 pipx 提供
#   （当前 cmake 4.5.1 / ninja 1.13.2，位于 ~/.local/bin，已在 PATH 上）；
#   版本兼容性以 `command -v cmake ninja` 及实际 configure 结果实测为准。
#   其余构建依赖（Vulkan / Qt6 等）见 cmake/deps.cmake。以下路径按 Ubuntu 原生目录书写。
# ============================================================================

# CMAKE_SOURCE_DIR = 项目根 = /home/qiansenwei/workspace/RayTracing

# ---------------------------------------------------------------------------
# ThirdLib:第三方库根目录
# 它是 RayTracing 的兄弟目录(workspace/thirdlib),被 workspace 下多个工程共用,
# 因此**不搬进项目内**,只在此登记路径;真正的 target 包装见 third_party/CMakeLists.txt。
# 注意:Ubuntu 文件系统区分大小写,仓库检出的兄弟目录名是小写 `thirdlib`,
#   而本文件默认值是 `../ThirdLib`。当前需显式覆盖默认值:
#   cmake -S . -B build -DRAYTP_THIRDLIB_DIR=/home/qiansenwei/workspace/thirdlib
# 也可用 -DRAYTP_THIRDLIB_DIR=<path> 覆盖成任意路径。
# ---------------------------------------------------------------------------
set(RAYTP_THIRDLIB_DIR "${CMAKE_SOURCE_DIR}/../ThirdLib"
    CACHE PATH "第三方库根目录(glm / tinyobj / VMA / GLFW)")

# 缺失立即报错,不静默继续
if(NOT IS_DIRECTORY "${RAYTP_THIRDLIB_DIR}")
    message(FATAL_ERROR
        "ThirdLib 目录不存在: ${RAYTP_THIRDLIB_DIR}\n"
        "用 -DRAYTP_THIRDLIB_DIR=<完整路径> 显式指定。")
endif()

# ---------------------------------------------------------------------------
# 产物根:固定在 build 同级的 _install,不分 Debug/Release 子目录
# ---------------------------------------------------------------------------
set(CMAKE_INSTALL_PREFIX "${CMAKE_SOURCE_DIR}/_install"
    CACHE STRING "Install root" FORCE)

# 产物落点,给各子项目复用(免得每处重复拼 CMAKE_SOURCE_DIR/_install)
set(RAYTP_INSTALL_BIN "${CMAKE_INSTALL_PREFIX}/bin")
set(RAYTP_INSTALL_LIB "${CMAKE_INSTALL_PREFIX}/lib")
