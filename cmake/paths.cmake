# ============================================================================
# 路径基准 —— 全工程只在这里出现一次
# 由根 CMakeLists.txt 用 include(paths) 引入,必须在 add_subdirectory 之前
# ============================================================================

# CMAKE_SOURCE_DIR = 项目根 = D:/workspace/myspace/RayTracing

# ---------------------------------------------------------------------------
# ThirdLib:第三方库根目录
# 它是 RayTracing 的兄弟目录(myspace/ThirdLib),被 myspace 下多个工程共用,
# 因此**不搬进项目内**,只在此登记路径;真正的 target 包装见 third_party/CMakeLists.txt。
# 可用 -DRAYTP_THIRDLIB_DIR=<path> 覆盖。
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
