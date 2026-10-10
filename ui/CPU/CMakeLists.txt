# ============================================================================
# UI 层 · CPU —— 两个 target
#   raytp_cpu_core : RayTracing.{h,cpp} 编成静态库(依赖 glm + Qt Widgets)
#   CPU            : 可执行入口,只含 main.cpp
#
# 本文件不调用 project()、不做 find_package、不 include_directories:
# Qt / glm / GLFW / Vulkan / SDK 全部由根 cmake/deps.cmake 与 sdk/ 层提供成 target。
# ============================================================================

# ---- Qt 元对象/资源。这是目录属性,必须在创建 target 之前设好才有用 ----
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# ============================================================================
# 1) 光线追踪核心(静态库)
# ============================================================================
# 源码收集:递归扫描 src/ 下的 C++ 源、头文件与 Qt 资源文件。
#
# 为什么 .h / .ui / .qrc 都要收:
#   .h   不收 → VS 解决方案资源管理器里看不到它
#              (VS 只显示 target 源文件列表里的文件,不是磁盘上有什么就显示什么)
#   .ui  不收 → AUTOUIC 没有输入,界面代码不会生成
#   .qrc 不收 → AUTORCC 没有输入,资源不会编进去
#
# 为什么只扫 src/、不扫本目录根:
#   本目录根的 main.cpp 是 exe 的入口,已经显式列在下面的 add_executable 里。
#   若把它也 glob 进静态库,就会出现「同一份 main.cpp 同时进库和进 exe」→ 重复符号。
#
# CONFIGURE_DEPENDS:构建期重跑这个 glob,发现文件增删就重新生成构建系统。
#   它依赖生成器在构建时真的执行该检查(VS 生成器靠 ZERO_CHECK 工程);
#   若某个生成器不执行该检查,就会退化成「增删文件后需要手动重新 configure」。
file(GLOB_RECURSE CPU_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.ui"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.qrc"
)

list(LENGTH CPU_SOURCES CPU_SOURCES_COUNT)
message(STATUS "[CPU] 自动收集到 ${CPU_SOURCES_COUNT} 个源文件")

add_library(raytp_cpu_core STATIC ${CPU_SOURCES})
add_library(raytp::cpu_core ALIAS raytp_cpu_core)

target_include_directories(raytp_cpu_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

# RayTracing.h 里 #include <glm/glm.hpp> 和 <QtWidgets/qwidget.h>,
# 属于「公开头文件里的依赖」→ 必须 PUBLIC,否则下游编译时找不到头。
target_link_libraries(raytp_cpu_core
    PUBLIC
        Qt6::Widgets
        raytp::glm
    PRIVATE
        raytp_options
)

# ============================================================================
# 2) 可执行入口
# ============================================================================
add_executable(CPU main.cpp)

target_link_libraries(CPU
    PRIVATE
        raytp::cpu_core       # RayTracing 的实现
        raytp::VulkanRender   # SDK 层:写 #include <VulkanApplication.h> 即可用
        raytp::imgui          # imgui DLL(自带 glfw/vulkan 后端与 FreeType)
                              # main.cpp 直接用它的公开 API(ImGui::Begin/End)
        raytp::glfw           # 保留仅为传递 GLFW 头 / GLFW_DLL 定义;ui/CPU 自身没有 glfw 调用
        Vulkan::Vulkan        # SDK 公开头里用到 Vulkan 类型,故保留
        raytp_options
)

# Debug/Release 全部输出到 _install/bin,不带 Debug 子文件夹
set_target_properties(CPU PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_DEBUG   "${RAYTP_INSTALL_BIN}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${RAYTP_INSTALL_BIN}"
)

# ============================================================================
# 3) 运行时资源(res/)
# ============================================================================
# 模型文件(bunny.obj / cornell_box.obj)在项目根的 res/ 下,很小(约 272KB),
# 运行时按 exe 同目录的 res/ 查找。这里做两件事:
#   构建后 → 拷到 $<TARGET_FILE_DIR:CPU>/res,让 VS 里 F5 直接跑得起来
#   install → 一并装到 _install/bin/res
set(RAYTP_RES_DIR "${CMAKE_SOURCE_DIR}/res")

if(IS_DIRECTORY "${RAYTP_RES_DIR}")
    add_custom_command(TARGET CPU POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${RAYTP_RES_DIR}"
                "$<TARGET_FILE_DIR:CPU>/res"
        COMMENT "拷贝 res/ 到输出目录"
        VERBATIM
    )
    install(DIRECTORY "${RAYTP_RES_DIR}/" DESTINATION bin/res)
else()
    message(WARNING "[CPU] res/ 目录不存在,跳过资源拷贝: ${RAYTP_RES_DIR}")
endif()

# ============================================================================
# 部署第三方 DLL 到输出目录
# ============================================================================
# imgui 与 GLFW 都改成 DLL 了,CPU.exe 运行时必须在同目录找到 imgui.dll / glfw3.dll。
# 骨架照抄上面 res/ 那段:POST_BUILD + $<TARGET_FILE_DIR:...>。
#
# 用 $<TARGET_FILE:...> 而不是硬编码路径 —— 它按当前配置解析到对应的那一份
# (Debug 拿 imgui_d.dll / glfw3 的 Debug 版,Release 拿另一份)。
# copy_if_different 幂等且零成本,所以不需要 Qt 那套"已存在就跳过"的守卫。
add_custom_command(TARGET CPU POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:imgui::imgui>" "$<TARGET_FILE_DIR:CPU>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:glfw>"         "$<TARGET_FILE_DIR:CPU>"
    COMMENT "部署 imgui.dll / glfw3.dll 到输出目录"
    VERBATIM
)

# ============================================================================
# 编译完自动执行 windeployqt,F5 直接可用
# ============================================================================
# 守卫判据:本次配置对应的 Qt Core DLL 是否已在部署目录;已存在就跳过,避免每次重灌 190MB
# 多配置生成器下 CMAKE_BUILD_TYPE 是空的,所以一律用 $<CONFIG> 生成器表达式区分 Debug/Release
set(QT_MARKER_DEBUG   "${RAYTP_INSTALL_BIN}/Qt6Cored.dll")
set(QT_MARKER_RELEASE "${RAYTP_INSTALL_BIN}/Qt6Core.dll")

# 生成守卫脚本:真正的存在性判断留到 cmake -P 运行时做,这样才能吃到生成器表达式
set(_guard "${CMAKE_CURRENT_BINARY_DIR}/qt_deploy_guard.cmake")
# 用 [=[ ]=] 方括号字面量:里面的 ${...} 配置期不展开,留到脚本运行时才展开
file(WRITE "${_guard}" [=[
# 本文件由 CMake 生成，勿手改
if(EXISTS "${QT_MARKER}")
    message(STATUS "[Qt] 运行库已存在，跳过部署: ${QT_MARKER}")
else()
    message(STATUS "[Qt] 未部署，执行 windeployqt (${QT_CONFIG}) ...")
    execute_process(COMMAND "${WINDEPLOYQT_EXE}" ${QT_WINDEPLOY_ARGS} "${QT_TARGET_EXE}"
                    RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "[Qt] windeployqt 失败，返回码 ${_rc}")
    endif()
endif()
]=])

add_custom_command(TARGET CPU POST_BUILD
    COMMAND ${CMAKE_COMMAND}
            "-DQT_MARKER=$<IF:$<CONFIG:Debug>,${QT_MARKER_DEBUG},${QT_MARKER_RELEASE}>"
            "-DQT_CONFIG=$<CONFIG>"
            "-DWINDEPLOYQT_EXE=${WINDEPLOYQT_EXE}"
            "-DQT_WINDEPLOY_ARGS=$<IF:$<CONFIG:Debug>,--debug,--release>"
            "-DQT_TARGET_EXE=$<TARGET_FILE:CPU>"
            -P "${_guard}"
    COMMENT "检查 Qt 运行库"
    VERBATIM
)

# Install 规则（打包发布用）
install(TARGETS CPU
    RUNTIME DESTINATION bin
)
install(FILES
    "$<TARGET_FILE:imgui::imgui>"
    "$<TARGET_FILE:glfw>"
    DESTINATION bin
)

qt_generate_deploy_app_script(
    TARGET CPU
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)

# install 阶段守卫:运行库已存在就跳过,否则才 include 真正的部署脚本
set(_install_guard "${CMAKE_CURRENT_BINARY_DIR}/install_qt_guard.cmake")
# 用普通引号:\${...} 转义后留到安装时展开;${deploy_script} 在配置期就展开成真实路径
file(WRITE "${_install_guard}" "
# 本文件由 CMake 生成，勿手改
if(CMAKE_INSTALL_CONFIG_NAME MATCHES \"[Dd]ebug\")
    set(_marker \"\${CMAKE_INSTALL_PREFIX}/bin/Qt6Cored.dll\")
else()
    set(_marker \"\${CMAKE_INSTALL_PREFIX}/bin/Qt6Core.dll\")
endif()
if(EXISTS \"\${_marker}\")
    message(STATUS \"[Qt] 运行库已存在，跳过 install 部署: \${_marker}\")
else()
    include(\"${deploy_script}\")
endif()
")
install(SCRIPT "${_install_guard}")
