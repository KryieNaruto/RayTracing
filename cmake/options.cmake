# ============================================================================
# 公共编译选项 —— 挂在一个 INTERFACE target 上,而不是用全局变量
#
# 为什么不用 set(CMAKE_CXX_STANDARD ...) / add_compile_options()?
#   那两种写法会连第三方库一起污染。改成 target 后,
#   由各子项目显式 target_link_libraries(<target> PRIVATE raytp_options) 选取。
# ============================================================================

add_library(raytp_options INTERFACE)

# C++20:以前是全局 set(CMAKE_CXX_STANDARD 20),现在只对显式链接本 target 者生效
target_compile_features(raytp_options INTERFACE cxx_std_20)

if(MSVC)
    # 让 __cplusplus 宏跟随实际标准(否则 MSVC 恒为 199711L)
    target_compile_options(raytp_options INTERFACE "/Zc:__cplusplus")
endif()
