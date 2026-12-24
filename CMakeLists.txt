# ==============================================================================
# SpaceZ-3D-Native
#
# 目录约定
#   Core\        平台无关的核心代码，递归收集，编成静态库 SpaceZ_Core
#   Debug\       调试/控制台入口，递归收集，与 SpaceZ_Core 链接成 .exe
#   UnityPlugin\ Unity 原生插件导出层，递归收集，与 SpaceZ_Core 链接成动态库 SpaceZ_3D_Native
#   cmake\       构建辅助模块
#   .tools\      构建入口：build.bat（控制台程序）、build-unity.ps1（转调 CMake 编 Unity 插件）
#   .build\      CMake 构建目录，GENERATED，不进版本库
#
# 三个源码目录各自独立收集、独立编译，互不共享中间文件：
#   Core        -> .build\lib\<Config>\SpaceZ_Core.lib
#   Debug       -> .build\CMakeFiles\SpaceZ-3D-Native.dir\Debug\...  (obj 按相对路径分层)
#   链接        -> .build\bin\<Config>\SpaceZ-3D-Native.exe
#   UnityPlugin -> SpaceZ_3D_Native.dll 单独构建：构建树 UnityPlugin\build\temp（obj、CMakeFiles、
#                  编译器 pdb、缓存全部在里面），产物落 UnityPlugin\build\<debug|release>\
#
# 注意：message() 的文案一律用 ASCII。cmd.exe 控制台按系统代码页（中文 Windows
# 为 cp936）解码，CMake 输出的是 UTF-8 字节流，中文提示会变成乱码；注释不受影响。
# ==============================================================================

cmake_minimum_required(VERSION 3.25)

project(SpaceZ3DNative
        VERSION 0.1.0
        DESCRIPTION "SpaceZ-3D native core / console debug target"
        LANGUAGES CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# ------------------------------------------------------------------------------
# 只支持 64 位
#   SIMD 基线与指针宽度都按 x64 规划（x86 上 /arch:AVX2 的语义与可用寄存器都不同），
#   误配 32 位会在链接阶段才炸出难懂的错误，这里提前拦下。
# ------------------------------------------------------------------------------
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR
            "Only 64-bit builds are supported (got ${CMAKE_SIZEOF_VOID_P}-byte pointers). "
            "Configure with '-A x64', or call .tools\\build.bat instead of running cmake by hand.")
endif()

# ------------------------------------------------------------------------------
# 语言标准
# ------------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 调试版用 /MDd，其余用 /MD：cl 与 link 的 CRT 必须一致，交给 CMake 统一决定
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

# ------------------------------------------------------------------------------
# 输出布局：所有产物都收在 .build 下
#
#   CMAKE_BINARY_DIR 就是 .build（由 .tools\build.bat 的 -B 指定）。
#   RUNTIME/ARCHIVE 设成相对路径，多配置生成器会自动追加 <Config> 子目录，
#   即 .build\bin\Debug\... 与 .build\bin\Release\...，两套配置互不覆盖。
#   obj 与编译期 pdb 留在 .build\CMakeFiles 下，不散落到源码目录。
# ------------------------------------------------------------------------------
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

# ------------------------------------------------------------------------------
# 源码收集：递归，且不进入点号目录
#
#   CONFIGURE_DEPENDS 让生成的 VS/Ninja 工程在每次构建前重新 glob，
#   新增 .cpp 不需要手动重跑 cmake。
#   点号过滤是硬需求：.build\.tools\.vs 都在工程根下，递归会撞进去。
# ------------------------------------------------------------------------------
function(spacez_collect_sources out_var dir)
    if(NOT IS_DIRECTORY "${dir}")
        set(${out_var} "" PARENT_SCOPE)
        return()
    endif()

    if(ARGC GREATER 2)
        # 可选第 3 参数：不给 CONFIGURE_DEPENDS。插件目录必须走这条：它以
        # UnityPlugin\build\temp 作构建树时，CONFIGURE_DEPENDS 的构建前 glob 校验
        # 比对的是过滤前的原始结果，会看到编译器探测生成的 .cpp（CompilerIdCXX、
        # _CMakeLTOTest），每次全新配置后的首次构建都白跑一次 reconfigure。
        # 插件树的入口脚本每次都会先 cmake -S -B，新增 .cpp 依然能被收集到。
        file(GLOB_RECURSE _sources "${dir}/*.cpp" "${dir}/*.cc" "${dir}/*.cxx")
    else()
        file(GLOB_RECURSE _sources CONFIGURE_DEPENDS
             "${dir}/*.cpp" "${dir}/*.cc" "${dir}/*.cxx")
    endif()

    # 路径形如 D:/.../Core/Sub/Foo.cpp，匹配任意一级「以点开头」的目录
    list(FILTER _sources EXCLUDE REGEX "/\\.[^/]+/")
    list(SORT _sources)

    set(${out_var} "${_sources}" PARENT_SCOPE)
endfunction()

spacez_collect_sources(SPACEZ_CORE_SOURCES  "${CMAKE_CURRENT_SOURCE_DIR}/Core")
spacez_collect_sources(SPACEZ_DEBUG_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/Debug")
spacez_collect_sources(SPACEZ_UNITY_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/UnityPlugin" NO_CONFIGURE_DEPENDS)

# 插件输出/中间目录也在 UnityPlugin 下，递归 glob 必须把它们剔掉：否则以
# UnityPlugin\build\temp 为构建树时，重新 configure 会把编译器探测生成的
# CMakeFiles\...\CompilerIdCXX\CMakeCXXCompilerId.cpp 当成插件源码编进去。
list(FILTER SPACEZ_UNITY_SOURCES EXCLUDE REGEX "/UnityPlugin/build/")

list(LENGTH SPACEZ_CORE_SOURCES  _core_count)
list(LENGTH SPACEZ_DEBUG_SOURCES _debug_count)
list(LENGTH SPACEZ_UNITY_SOURCES _unity_count)

# ------------------------------------------------------------------------------
# 公共编译选项（INTERFACE，被 Core 与 exe 同时消费）
# ------------------------------------------------------------------------------
add_library(SpaceZ_BuildOptions INTERFACE)

# 以工程根为 include 基准：统一写 #include <Core/Math/Vec3.h>
target_include_directories(SpaceZ_BuildOptions INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")

target_compile_definitions(SpaceZ_BuildOptions INTERFACE
    $<$<CONFIG:Debug>:_DEBUG>
#    $<$<CONFIG:Debug>:AUTO_ENABLE_DEBUG_HEAP>
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG>)

if(WIN32)
    target_compile_definitions(SpaceZ_BuildOptions INTERFACE
        NOMINMAX                # 防止 windows.h 的 min/max 宏污染 std::min
        WIN32_LEAN_AND_MEAN
        _CRT_SECURE_NO_WARNINGS
        UNICODE
        _UNICODE)
endif()

option(SPACEZ_FAST_MATH
       "Enable fast-math floating point. Faster, but breaks IEEE semantics and bit-exact determinism." OFF)

option(SPACEZ_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# ------------------------------------------------------------------------------
# 跨翻译单元内联（LTO / MSVC 的 /GL + /LTCG）
#
#   Vector3 / Vector4 / Matrix4x4 的运算符都定义在 .cpp 里，不开 LTO 时
#   「a + b」是一次真实函数调用加一次 16 字节栈往返：实测 10.8 ns/op，
#   同一算式写成内联标量是 0.4 ns/op（27 倍）。开了 LTO 这两者才等价。
#
#   只作用于优化配置。Debug 刻意不开：/GL 会把短函数整体折掉，
#   断点与调用栈随之消失，得不偿失。
# ------------------------------------------------------------------------------
option(SPACEZ_LTO
       "Enable whole-program optimization (/GL + /LTCG) in optimized configs, for cross-TU inlining." ON)

set(SPACEZ_IPO_SUPPORTED OFF)
if(SPACEZ_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT SPACEZ_IPO_SUPPORTED OUTPUT _ipo_msg LANGUAGES CXX)
    if(NOT SPACEZ_IPO_SUPPORTED)
        message(WARNING
                "SPACEZ_LTO=ON but this toolchain does not support IPO (${_ipo_msg}); "
                "cross-TU inlining stays off. Pass -DSPACEZ_LTO=OFF to silence this.")
    endif()
endif()

if(MSVC)
    target_compile_options(SpaceZ_BuildOptions INTERFACE
        /utf-8                  # 源码是 UTF-8（含中文注释），必须显式告诉 cl
        /permissive-            # 标准一致性：两阶段名字查找等
        /Zc:__cplusplus         # 让 __cplusplus 反映真实标准，否则恒为 199711L
        /Zc:preprocessor        # 符合标准的预处理器
        /W4
        /MP                     # 多进程并行编译，与 --parallel 协同
        /bigobj)                # 模板重的空间/数学代码很容易超过默认 obj 段数上限
    if(SPACEZ_FAST_MATH)
        target_compile_options(SpaceZ_BuildOptions INTERFACE /fp:fast)
    endif()
    if(SPACEZ_WARNINGS_AS_ERRORS)
        target_compile_options(SpaceZ_BuildOptions INTERFACE /WX)
    endif()
else()
    target_compile_options(SpaceZ_BuildOptions INTERFACE -Wall -Wextra)
    if(SPACEZ_FAST_MATH)
        target_compile_options(SpaceZ_BuildOptions INTERFACE -ffast-math)
    endif()
    if(SPACEZ_WARNINGS_AS_ERRORS)
        target_compile_options(SpaceZ_BuildOptions INTERFACE -Werror)
    endif()
endif()

# ------------------------------------------------------------------------------
# SIMD 基线：定义 INTERFACE 目标 SpaceZ_Simd
#   SPACEZ_SIMD = NONE|SSE2|AVX|AVX2(default)|AVX512|NATIVE
# ------------------------------------------------------------------------------
include(SpaceZSimd)

# ------------------------------------------------------------------------------
# Core -> 静态库
#   目录为空时只提示、不报错：允许先搭好构建骨架，再往里填代码。
# ------------------------------------------------------------------------------
if(_core_count GREATER 0)
    add_library(SpaceZ_Core STATIC ${SPACEZ_CORE_SOURCES})
    set_target_properties(SpaceZ_Core PROPERTIES
        OUTPUT_NAME "SpaceZ_Core"
        # 静态库里的符号默认可能被链接器整段丢弃，/Gy+/OPT:REF 之外再显式说明
        LINKER_LANGUAGE CXX)
    target_link_libraries(SpaceZ_Core PUBLIC SpaceZ_BuildOptions SpaceZ_Simd)
else()
    message(STATUS "Core/: no .cpp found, static library SpaceZ_Core is skipped")
endif()

# ------------------------------------------------------------------------------
# Debug -> 可执行文件
# ------------------------------------------------------------------------------
if(_debug_count EQUAL 0)
    message(FATAL_ERROR
            "Debug/: no .cpp found. The executable needs at least one translation unit "
            "(expected an entry point such as Debug/Main.cpp).")
endif()

add_executable(SpaceZ-3D-Native ${SPACEZ_DEBUG_SOURCES})
set_target_properties(SpaceZ-3D-Native PROPERTIES OUTPUT_NAME "SpaceZ-3D-Native")
target_link_libraries(SpaceZ-3D-Native PRIVATE SpaceZ_BuildOptions SpaceZ_Simd)

if(TARGET SpaceZ_Core)
    # 静态库 PUBLIC 依赖会带过来，这里显式写一遍以便工程文件里顺序直观
    target_link_libraries(SpaceZ-3D-Native PRIVATE SpaceZ_Core)
endif()

if(MSVC)
    # 链接期 pdb 与 obj 目录跟着构建树走，绝不落到源码目录
    set_target_properties(SpaceZ-3D-Native PROPERTIES
        COMPILE_PDB_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/pdb")
endif()

# ------------------------------------------------------------------------------
# UnityPlugin -> Unity 原生插件动态库 SpaceZ_3D_Native.dll
#
#   单独用 UnityPlugin\build\temp 当构建树（.tools\build-unity.ps1 指定 -B），
#   中间文件（obj、CMakeFiles、编译器 pdb、import lib、exp）就都留在 temp 下；
#   唯一需要重定向的是最终产物：按配置名小写落到 UnityPlugin\build\<debug|release>\。
#   LOWER_CASE 是生成器表达式，所以多配置生成器不会再自动追加 <Config> 子目录。
#   与 SpaceZ_Core 共用 SpaceZ_BuildOptions / SpaceZ_Simd 和全局 CRT 设置。
# ------------------------------------------------------------------------------
if(_unity_count GREATER 0)
    add_library(SpaceZ_3D_Native SHARED ${SPACEZ_UNITY_SOURCES})
    target_link_libraries(SpaceZ_3D_Native PRIVATE SpaceZ_BuildOptions SpaceZ_Simd)
    if(TARGET SpaceZ_Core)
        # WHOLE_ARCHIVE：静态库成员无条件进链接。普通静态库链接只拉被引用的 obj，
        # 未引用的翻译单元（含其静态初始化/注册代码）会被静默丢掉；WHOLE_ARCHIVE
        # (MSVC /WHOLEARCHIVE:) 保证 Core 的全部对象都在 dll 里。Release 下 /OPT:REF
        # 仍会裁掉未引用的函数，所以最终只保留真正用到的代码。
        target_link_libraries(SpaceZ_3D_Native PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,SpaceZ_Core>")
    endif()

    set(_unity_out_dir "${CMAKE_CURRENT_SOURCE_DIR}/UnityPlugin/build/$<LOWER_CASE:$<CONFIG>>")
    set_target_properties(SpaceZ_3D_Native PROPERTIES
        OUTPUT_NAME "SpaceZ_3D_Native"
        RUNTIME_OUTPUT_DIRECTORY "${_unity_out_dir}"
        LIBRARY_OUTPUT_DIRECTORY "${_unity_out_dir}")
    if(MSVC)
        # 链接期 pdb 与 dll 放一起，连同 dll 拷进 Unity Plugins 即可断点调试
        set_target_properties(SpaceZ_3D_Native PROPERTIES
            PDB_OUTPUT_DIRECTORY "${_unity_out_dir}")
    endif()
else()
    message(STATUS "UnityPlugin/: no .cpp found, plugin target SpaceZ_3D_Native is skipped")
endif()

# ------------------------------------------------------------------------------
# LTO：必须同时作用在 SpaceZ_Core、exe 与插件 dll 上
#   /GL 编译出的 obj 里只有 IL、没有机器码，跨模块内联只在链接期发生。
#   任何一边漏掉，链接器都会照常产出 exe/dll，只是内联静默不发生——所以三个目标
#   一起设，不做条件拆分。静态库的 /GL 与 exe/dll 的 /LTCG 由 CMake 按目标类型补全
#   （实测 Release 下：Vector3.cpp 编译行带 /O2 /Ob2 /GL，链接行带 /LTCG:incremental）。
# ------------------------------------------------------------------------------
if(SPACEZ_LTO AND SPACEZ_IPO_SUPPORTED)
    set(_ipo_targets SpaceZ_Core SpaceZ-3D-Native)
    if(TARGET SpaceZ_3D_Native)
        list(APPEND _ipo_targets SpaceZ_3D_Native)
    endif()
    set_target_properties(${_ipo_targets} PROPERTIES
        INTERPROCEDURAL_OPTIMIZATION_DEBUG          OFF
        INTERPROCEDURAL_OPTIMIZATION_RELEASE        ON
        INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO ON
        INTERPROCEDURAL_OPTIMIZATION_MINSIZEREL     ON)
endif()

# 双击 .build\SpaceZ3DNative.sln 时默认启动项就是控制台程序
set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
             PROPERTY VS_STARTUP_PROJECT SpaceZ-3D-Native)

# ------------------------------------------------------------------------------
# 配置摘要
# ------------------------------------------------------------------------------
message(STATUS "---------------------------------------------------------------")
message(STATUS "build tree   : ${CMAKE_BINARY_DIR}")
message(STATUS "generator    : ${CMAKE_GENERATOR} (${CMAKE_GENERATOR_PLATFORM})")
message(STATUS "Core  sources: ${_core_count}  -> lib/<Config>/SpaceZ_Core.lib")
message(STATUS "Debug sources: ${_debug_count}  -> bin/<Config>/SpaceZ-3D-Native.exe")
if(_unity_count GREATER 0)
    message(STATUS "Unity sources: ${_unity_count}  -> UnityPlugin/build/<debug|release>/SpaceZ_3D_Native.dll")
else()
    message(STATUS "Unity sources: 0  (plugin target skipped)")
endif()
if(SPACEZ_LTO AND SPACEZ_IPO_SUPPORTED)
    message(STATUS "LTO          : ON  (/GL + /LTCG) for Release/MinSizeRel/RelWithDebInfo only")
else()
    message(STATUS "LTO          : OFF (Vector3 operators stay out-of-line, no cross-TU inlining)")
endif()
message(STATUS "---------------------------------------------------------------")
