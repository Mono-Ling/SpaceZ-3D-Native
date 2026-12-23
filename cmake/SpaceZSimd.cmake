# ==============================================================================
# SpaceZSimd.cmake —— SIMD 编译基线
#
# 一条缓存变量 SPACEZ_SIMD 决定整个工程的 SIMD 基线，映射到各编译器的正确标志，
# 同时以宏的形式暴露给代码，使 #if 不依赖编译器私有的宏。
#
#   SPACEZ_SIMD = NONE | SSE2 | AVX | AVX2（默认）| AVX512 | NATIVE
#
# 由本模块创建 INTERFACE 目标 SpaceZ_Simd，Core 与 exe 都链接它，因此
# 「库和调用方使用同一套 SIMD 基线」这件事是结构保证的，不靠人记得加 flag。
#
# 编译器预定义的 ISA 宏（__SSE__ / __AVX__ / __AVX2__）不归本模块管：
#   Core/Framework/SIMD/SIMD.h 直接拿它们选实现分支。实测 cl.exe 只在
#   /arch:AVX 及以上定义 __AVX__ / __AVX2__，__SSE__ 从不定义，
#   所以 NONE / SSE2 档需要在下面显式补齐，见文件末尾。
# 对外契约仍是一套自己的宏，同一份 #if 在 MSVC 与 GCC/Clang 上表现一致：
#     SPACEZ_SIMD_LEVEL            数值档位（0/10/20/30/40），可做大小比较
#     SPACEZ_HAS_<SSE2|AVX|AVX2|AVX512>=1   该 ISA 及其全部下级可用
#     SPACEZ_SIMD_TOKEN            裸 token（AVX2 等），打印时字符串化使用
#     SPACEZ_SIMD_NATIVE=1         仅非 MSVC 的 NATIVE 场景：档位由编译器猜，故无数值档位
#   SPACEZ_* 契约本身不依赖编译器私有宏；SIMD.h 用到的预定义宏见文件末尾的补齐逻辑。
# ==============================================================================

include(CheckCXXCompilerFlag)

set(SPACEZ_SIMD "AVX2" CACHE STRING
    "SIMD baseline for every translation unit: NONE|SSE2|AVX|AVX2|AVX512|NATIVE")
set_property(CACHE SPACEZ_SIMD PROPERTY STRINGS NONE SSE2 AVX AVX2 AVX512 NATIVE)

option(SPACEZ_SIMD_ALLOW_FALLBACK
       "Fall back to a lower SIMD baseline when the compiler rejects the requested one" ON)

string(TOUPPER "${SPACEZ_SIMD}" _SIMD_REQUEST)
string(STRIP "${_SIMD_REQUEST}" _SIMD_REQUEST)

# 从低到高；NATIVE 不在这条链上，单独处理（它不是「某一档」而是「由编译器猜」）
set(_SIMD_ORDER NONE SSE2 AVX AVX2 AVX512)
set(_SIMD_KNOWN NONE SSE2 AVX AVX2 AVX512 NATIVE)
if(NOT _SIMD_REQUEST IN_LIST _SIMD_KNOWN)
    message(FATAL_ERROR
            "SPACEZ_SIMD='${SPACEZ_SIMD}' is invalid. Valid values: NONE, SSE2, AVX, AVX2, AVX512, NATIVE")
endif()

# ------------------------------------------------------------------------------
# 标志表
#
# MSVC 的 SSE2 映射成空串：x64 目标本来就强制启用 SSE2，
# 显式传 /arch:SSE2 会被 cl 当成未知选项并抛 warning D9002。
# ------------------------------------------------------------------------------
if(MSVC)
    set(_SIMD_FLAGS_NONE    "")
    set(_SIMD_FLAGS_SSE2    "")
    set(_SIMD_FLAGS_AVX     "/arch:AVX")
    set(_SIMD_FLAGS_AVX2    "/arch:AVX2")
    set(_SIMD_FLAGS_AVX512  "/arch:AVX512")
    set(_SIMD_FLAGS_NATIVE  "/arch:AVX2")
else()
    set(_SIMD_FLAGS_NONE    "")
    set(_SIMD_FLAGS_SSE2    "-msse2")
    set(_SIMD_FLAGS_AVX     "-mavx")
    set(_SIMD_FLAGS_AVX2    "-mavx2;-mfma")
    set(_SIMD_FLAGS_AVX512  "-mavx512f;-mavx512dq;-mavx512bw;-mavx512vl")
    set(_SIMD_FLAGS_NATIVE  "-march=native")
endif()

# ------------------------------------------------------------------------------
# 单条标志探测
#   空标志（NONE / MSVC-SSE2）视为总是可用，不必浪费一次 try_compile。
#   结果进 cache，重复配置时不会重复编译。
# ------------------------------------------------------------------------------
function(_spacez_flag_supported flag out_var)
    if("${flag}" STREQUAL "")
        set(${out_var} TRUE PARENT_SCOPE)
        return()
    endif()

    string(MAKE_C_IDENTIFIER "SPACEZ_HAVE_FLAG_${flag}" _cache_var)
    if(NOT DEFINED ${_cache_var})
        check_cxx_compiler_flag("${flag}" ${_cache_var})
    endif()
    set(${out_var} ${${_cache_var}} PARENT_SCOPE)
endfunction()

# ------------------------------------------------------------------------------
# 选档
# ------------------------------------------------------------------------------
set(_SIMD_CHOSEN "")
set(_SIMD_FLAG_LIST "")

if(_SIMD_REQUEST STREQUAL "NATIVE")
    if(MSVC)
        # MSVC 没有 /arch:native，无法按本机 CPU 自动定档。
        # 这里刻意不「按编译器上限猜」——/arch:AVX512 能编过并不代表本机能跑，
        # 猜到超出 CPU 的档位会在别人机器上直接崩。默认停在 AVX2。
        message(STATUS "SIMD: MSVC has no /arch:native; NATIVE resolves to AVX2")
        set(_SIMD_CHOSEN "AVX2")
        set(_SIMD_FLAG_LIST "${_SIMD_FLAGS_AVX2}")
    else()
        _spacez_flag_supported("-march=native" _ok)
        if(NOT _ok)
            message(FATAL_ERROR "SIMD: this compiler rejects -march=native; use an explicit level instead")
        endif()
        set(_SIMD_CHOSEN "NATIVE")
        set(_SIMD_FLAG_LIST "${_SIMD_FLAGS_NATIVE}")
    endif()
else()
    list(FIND _SIMD_ORDER "${_SIMD_REQUEST}" _idx)
    while(_idx GREATER -1)
        list(GET _SIMD_ORDER ${_idx} _candidate)
        set(_candidate_ok TRUE)
        foreach(_f IN LISTS _SIMD_FLAGS_${_candidate})
            _spacez_flag_supported("${_f}" _f_ok)
            if(NOT _f_ok)
                set(_candidate_ok FALSE)
            endif()
        endforeach()

        if(_candidate_ok)
            set(_SIMD_CHOSEN "${_candidate}")
            set(_SIMD_FLAG_LIST "${_SIMD_FLAGS_${_candidate}}")
            break()
        endif()

        math(EXPR _idx "${_idx} - 1")
    endwhile()

    if(NOT _SIMD_CHOSEN)
        # 连 NONE 都不可用时才会走到这里（实际等价于编译器坏了）
        message(FATAL_ERROR "SIMD: no usable baseline, not even NONE")
    endif()

    if(NOT _SIMD_CHOSEN STREQUAL _SIMD_REQUEST)
        set(_msg "SIMD: requested ${_SIMD_REQUEST} but ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION} rejects it")
        if(SPACEZ_SIMD_ALLOW_FALLBACK)
            message(WARNING "${_msg}; falling back to ${_SIMD_CHOSEN}. "
                            "Silent SIMD downgrade is a real performance risk: check this line when benchmarking.")
        else()
            message(FATAL_ERROR "${_msg}. Set SPACEZ_SIMD_ALLOW_FALLBACK=ON to downgrade instead of failing.")
        endif()
    endif()

    if(NOT _SIMD_CHOSEN STREQUAL _SIMD_REQUEST)
        set(SPACEZ_SIMD "${_SIMD_CHOSEN}" CACHE STRING
            "SIMD baseline for every translation unit: NONE|SSE2|AVX|AVX2|AVX512|NATIVE" FORCE)
    endif()
endif()

# ------------------------------------------------------------------------------
# 档位 -> 数值，供代码做 #if SPACEZ_SIMD_LEVEL >= SPACEZ_SIMD_LEVEL_AVX2
# ------------------------------------------------------------------------------
set(_LEVEL_NONE   0)
set(_LEVEL_SSE2  10)
set(_LEVEL_AVX   20)
set(_LEVEL_AVX2  30)
set(_LEVEL_AVX512 40)

# ------------------------------------------------------------------------------
# INTERFACE 目标
# ------------------------------------------------------------------------------
add_library(SpaceZ_Simd INTERFACE)

foreach(_f IN LISTS _SIMD_FLAG_LIST)
    target_compile_options(SpaceZ_Simd INTERFACE "${_f}")
endforeach()

target_compile_definitions(SpaceZ_Simd INTERFACE
    SPACEZ_SIMD_LEVEL_AVX2=30
    SPACEZ_SIMD_LEVEL_AVX512=40)

if(_SIMD_CHOSEN STREQUAL "NATIVE")
    # 非 MSVC 的 NATIVE：档位由编译器按本机 CPU 决定，这里无法反推，
    # 于是不定义 SPACEZ_SIMD_LEVEL，只留一个标记，代码要靠编译器自带宏自己判断。
    target_compile_definitions(SpaceZ_Simd INTERFACE SPACEZ_SIMD_NATIVE=1)
else()
    set(_level ${_LEVEL_${_SIMD_CHOSEN}})
    # 名字用裸 token 而不是 "AVX2"（带引号）。
    # 带引号的宏在 Ninja/Make 下由 shell 反转义恰好能用，但 MSBuild 是直接
    # CreateProcess 起 cl、不经过 shell，引号会被 cl 自己吃掉，宏退化成标识符，
    # 于是 return SPACEZ_SIMD_NAME; 变成「未声明的标识符」——同一个 CMakeLists
    # 在不同生成器下行为不同，这种坑不值得踩。要打印名字就字符串化：
    #   #define SPACEZ_STR_(x) #x
    #   #define SPACEZ_STR(x)  SPACEZ_STR_(x)
    #   const char* name = SPACEZ_STR(SPACEZ_SIMD_TOKEN);   // "AVX2"
    target_compile_definitions(SpaceZ_Simd INTERFACE
        SPACEZ_SIMD_LEVEL=${_level}
        SPACEZ_SIMD_TOKEN=${_SIMD_CHOSEN})

    foreach(_isa SSE2 AVX AVX2 AVX512)
        if(_level GREATER_EQUAL ${_LEVEL_${_isa}})
            target_compile_definitions(SpaceZ_Simd INTERFACE SPACEZ_HAS_${_isa}=1)
        endif()
    endforeach()
endif()

# ------------------------------------------------------------------------------
# 补齐 cl.exe 缺的 __SSE__（Core/Framework/SIMD/SIMD.h 的分支判据）
# ------------------------------------------------------------------------------
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC"
   AND CMAKE_CXX_COMPILER_ARCHITECTURE_ID MATCHES "^[Xx]64$")
    target_compile_definitions(SpaceZ_Simd INTERFACE __SSE__)
endif()

set(_flags_text "${_SIMD_FLAG_LIST}")
if("${_flags_text}" STREQUAL "")
    set(_flags_text "<none, compiler default>")
endif()
message(STATUS "SIMD baseline: ${_SIMD_CHOSEN}   flags: ${_flags_text}")
