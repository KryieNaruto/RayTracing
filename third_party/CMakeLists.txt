# ============================================================================
# third_party —— 把外部 ThirdLib 包成带命名空间的 target
#
# 这里**不放源码**:ThirdLib 是 myspace/ThirdLib,被多个工程共用,位置不动。
# 本文件只负责把它里面的库暴露成 raytp::<名字>,让子项目只认名字,
# 不关心它到底在哪、是 header-only 还是预编译二进制。
#
# 命名与形态对应:
#   header-only            → INTERFACE 库  (raytp::glm / raytp::tinyobj / raytp::vma)
#   预编译二进制 / DLL 包  → 由包的 find_package 提供,再 ALIAS 成 raytp::<名字>
#                            (raytp::glfw / raytp::imgui)
# ============================================================================

# 【为什么需要 CMAKE_FIND_PACKAGE_TARGETS_GLOBAL】
# 它必须出现在本文件**第一个 find_package 之前**,本文件两个包(下面 GLFW 段的
# glfw3、末尾的 imgui)都吃这个开关。
#
# 两个包 export 出来的 IMPORTED target 都没带 GLOBAL,会同时踩两个坑:
#   ① IMPORTED target 默认是**目录作用域**,只在创建它的目录(third_party/)及以下可见;
#      消费方在 ui/CPU,是**兄弟目录**,会解析不到。
#   ② CMake 规定「只有 GLOBAL 的 IMPORTED target 才能被 ALIAS」,
#      所以下面 add_library(raytp::glfw ALIAS glfw) 与 add_library(raytp::imgui ALIAS ...)
#      都会直接报错。
# 打开这个变量能让这些 find_package 产生的所有 IMPORTED target 一起变 GLOBAL ——
# 包括 imguiConfig 里 find_dependency 拉进来的 Vulkan::Vulkan、Freetype::Freetype。
# 一次解决上面两个问题。**需要 CMake >= 3.24。**
set(CMAKE_FIND_PACKAGE_TARGETS_GLOBAL TRUE)

# ---------- glm(header-only) ----------
# ThirdLib/glm/glm.hpp  →  #include <glm/glm.hpp>,包含根是 ThirdLib 本身
add_library(raytp_glm INTERFACE)
target_include_directories(raytp_glm SYSTEM INTERFACE "${RAYTP_THIRDLIB_DIR}")
add_library(raytp::glm ALIAS raytp_glm)

# ---------- tinyobj(header-only) ----------
# ThirdLib/tinyobj/tiny_obj_loader.h  →  #include "tiny_obj_loader.h"
add_library(raytp_tinyobj INTERFACE)
target_include_directories(raytp_tinyobj SYSTEM INTERFACE "${RAYTP_THIRDLIB_DIR}/tinyobj")
add_library(raytp::tinyobj ALIAS raytp_tinyobj)

# ---------- VulkanMemoryAllocator(单头文件) ----------
# ThirdLib/VMA/vk_mem_alloc.h
add_library(raytp_vma INTERFACE)
target_include_directories(raytp_vma SYSTEM INTERFACE "${RAYTP_THIRDLIB_DIR}/VMA")
add_library(raytp::vma ALIAS raytp_vma)

# ---------- GLFW(现在是 DLL) ----------
# ThirdLib/GLFW/dist 是 GLFW 自己的构建工程 install 出来的(见 ThirdLib/GLFW/_build-dll)。
# 它自带 CMake 包:glfw3Config.cmake / glfw3Targets.cmake,所以这里不用手写 IMPORTED ——
# 和下面 imgui 那段一样,find_package 一次即可。
#
# 导出的 target 名就是 `glfw`(GLFW 的 install(EXPORT glfwTargets) 没带 NAMESPACE)。
# 它自己带 target_compile_definitions(glfw INTERFACE GLFW_DLL),消费方会自动拿到
# GLFW_DLL,glfw3.h 据此把 GLFWAPI 展开成 __declspec(dllimport) —— 我们不用额外做什么。
#
# ⚠ 不要再退回 ThirdLib/GLFW 下那两个静态 glfw3.lib/glfw3d.lib:
#   imgui 也是 DLL 了,两边必须共用同一份 glfw3.dll,否则进程里会出现两份 GLFW 状态,
#   未 glfwInit 的那份里 glfwGetTime() 恒返回 0(GLFW 内部 _GLFW_REQUIRE_INIT_OR_RETURN(0.0)),
#   imgui 的 io.DeltaTime 会静默退化成 1e-5。
find_package(glfw3 CONFIG REQUIRED HINTS "${RAYTP_THIRDLIB_DIR}/GLFW/dist")

# ---- 配置映射:必须在消费侧补 ----
# 实测 ThirdLib/GLFW/dist/lib/cmake/glfw3/glfw3Targets*.cmake:只声明了
# IMPORTED_CONFIGURATIONS = DEBUG;RELEASE,**没有任何 MAP_IMPORTED_CONFIG_*。
# CMake 在配置名与 IMPORTED_CONFIGURATIONS 都对不上时,会**回退取列表里的第一个**,
# 也就是 DEBUG —— 于是 RelWithDebInfo / MinSizeRel 会链到 Debug 那份导入库
# (它编的是 /MDd),而这两个配置用的是 /MD:一个进程里混两套 CRT 堆,
# 链接期 LNK4098,运行时更坏(堆被踩)。
# 这两个配置与 Release 同为 /MD,所以映射到 Release 那份。
#
# ⚠ 只能设在**导入目标**上(设在没有 location 的 INTERFACE 壳子上是静默空操作),
#   且必须在 find_package 之后 —— 目标是它创建的。
set_target_properties(glfw PROPERTIES
    MAP_IMPORTED_CONFIG_RELWITHDEBINFO Release
    MAP_IMPORTED_CONFIG_MINSIZEREL     Release
)

add_library(raytp::glfw ALIAS glfw)

# ---------- imgui(DLL + 自带 CMake 包) ----------
# ThirdLib/imgui/dist 是 ThirdLib/imgui 那个独立工程 install 出来的,自带
# imguiConfig.cmake / imguiTargets.cmake,所以这里不用像上面那样手写 IMPORTED ——
# find_package 一次即可。imgui 现在是 SHARED,它的 PRIVATE 依赖(GLFW / FreeType)不会经
# 接口外传:链 raytp::imgui 只带来 imgui.dll 的导入库 + Vulkan(PUBLIC 依赖),
# GLFW / FreeType 已被编进 imgui.dll 内部,消费方不需要再为它们准备什么。
#
# 后端是**编译期绑定**的(这一套固定 glfw + vulkan);换图形 API 要改
# ThirdLib/imgui/CMakeLists.txt 重编,不是换个链接就行。

set(RAYTP_IMGUI_DIST "${RAYTP_THIRDLIB_DIR}/imgui/dist")
if(NOT EXISTS "${RAYTP_IMGUI_DIST}/lib/cmake/imgui/imguiConfig.cmake")
    message(FATAL_ERROR
        "找不到 imgui 包配置:${RAYTP_IMGUI_DIST}/lib/cmake/imgui/imguiConfig.cmake\n"
        "请先在 ThirdLib/imgui 里配置并 install,生成 dist/。")
endif()

find_package(imgui CONFIG REQUIRED HINTS "${RAYTP_IMGUI_DIST}")
add_library(raytp::imgui ALIAS imgui::imgui)
