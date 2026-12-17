cmake_minimum_required(VERSION 3.22)
project(michigan C)
enable_language(CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(KF4_ASAN "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(KF4_TSAN "Build with ThreadSanitizer" OFF)
option(KF4_FRAME_POINTERS "Keep frame pointers" ON)
option(KF4_LTO "Build with link-time optimization" OFF)
option(KF4_PARALLEL_GS "Build with paraLLEl-GS reference renderer" ON)
option(KF4_VULKAN_PRESENTER "Build with Vulkan swapchain presenter" ON)
option(KF4_TESTS "Build unit tests" ON)
option(MICH_DECOMP_CHECK "Unused for out-of-tree Michigan build" OFF)
set(KF4_PGO "off" CACHE STRING "Profile-guided optimization: off, generate, use")

if(KF4_TESTS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    enable_testing()
endif()

# ---- Compiler flags -----------------------------------------------------------------------------
set(ER_SAN_FLAGS "")
if(KF4_ASAN)
    list(APPEND ER_SAN_FLAGS -fsanitize=address,undefined -fno-omit-frame-pointer)
elseif(KF4_TSAN)
    list(APPEND ER_SAN_FLAGS -fsanitize=thread -fno-omit-frame-pointer)
endif()

set(ER_OPT_FLAGS "")
if(KF4_FRAME_POINTERS)
    list(APPEND ER_OPT_FLAGS -fno-omit-frame-pointer)
endif()
if(KF4_LTO)
    list(APPEND ER_OPT_FLAGS -flto)
endif()

set(ER_EE_FLOAT_FLAGS)
if(CMAKE_C_COMPILER_ID STREQUAL "Clang")
    set(ER_EE_FLOAT_FLAGS -fdenormal-fp-math=preserve-sign,preserve-sign)
endif()

set(ER_GAME_FLAGS
    -fno-strict-aliasing
    -fwrapv
    -ffp-contract=off
    -fno-fast-math
    -fno-math-errno
    -fsigned-char
    -fno-common
    -fgnu89-inline
    -fno-delete-null-pointer-checks
    -fno-stack-protector
    -Wno-unused-parameter
    -Wno-sign-compare
    -Wno-missing-field-initializers
    -Wno-unused-function
    -Wno-deprecated-non-prototype
    ${ER_EE_FLOAT_FLAGS}
    ${ER_SAN_FLAGS}
    ${ER_OPT_FLAGS}
)
if(WIN32)
    list(APPEND ER_GAME_FLAGS -mno-ms-bitfields)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-femulated-tls>)
endif()

set(ER_PORT_FLAGS
    -Wall
    -Wextra
    -Wno-unused-parameter
    ${ER_SAN_FLAGS}
    ${ER_OPT_FLAGS}
)

# ---- Dependencies -------------------------------------------------------------------------------
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
if(WIN32 AND NOT SDL2_DIR)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../toolchain/shared/sdl2/x86_64-w64-mingw32")
        list(APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../toolchain/shared/sdl2/x86_64-w64-mingw32")
    endif()
endif()
find_package(SDL2 REQUIRED)
if(WIN32)
    add_link_options(-pthread)
endif()

# cJSON
add_library(cjson STATIC third_party/cjson/cJSON.c)
target_include_directories(cjson PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cjson)

# libchdr (.chd disc streaming)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(WITH_SYSTEM_ZLIB OFF CACHE BOOL "" FORCE)
set(WITH_SYSTEM_ZSTD OFF CACHE BOOL "" FORCE)
set(CHDR_WANT_TESTS OFF CACHE BOOL "" FORCE)
set(CHDR_WANT_RAW_DATA_SECTOR ON CACHE BOOL "" FORCE)
set(CHDR_WANT_SUBCODE ON CACHE BOOL "" FORCE)
add_subdirectory(
    "${CMAKE_CURRENT_SOURCE_DIR}/../../toolchain/bundled/ps2-chd/libchdr"
    "${CMAKE_CURRENT_BINARY_DIR}/libchdr"
    EXCLUDE_FROM_ALL
)

# ico-audio (SPU2 / ADPCM)
add_subdirectory(third_party/ico-audio)

# Granite checkout patches & parallel-gs
if(KF4_PARALLEL_GS OR KF4_VULKAN_PRESENTER)
    set(GRANITE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/parallel-gs/Granite")
    include(cmake/granite_depth_bounds.cmake)
    include(cmake/granite_dynamic_state.cmake)
    include(cmake/granite_pipeline_warm.cmake)
    include(cmake/granite_descriptor_reuse.cmake)
    include(cmake/granite_msaa.cmake)
    include(cmake/granite_try_frame_context.cmake)
    include(cmake/granite_layout_sync.cmake)

    kf4_granite_depth_bounds("${GRANITE_DIR}")
    kf4_granite_dynamic_state("${GRANITE_DIR}")
    kf4_granite_pipeline_warm("${GRANITE_DIR}")
    kf4_granite_pipeline_cache_locks("${GRANITE_DIR}")
    kf4_granite_descriptor_reuse("${GRANITE_DIR}")
    kf4_granite_msaa("${GRANITE_DIR}")
    kf4_granite_try_frame_context("${GRANITE_DIR}")
    kf4_granite_layout_sync("${GRANITE_DIR}")

    set(PARALLEL_GS_STANDALONE ON CACHE BOOL "" FORCE)
    add_subdirectory(third_party/parallel-gs EXCLUDE_FROM_ALL)
endif()

# Dear ImGui
add_library(imgui STATIC
    third_party/imgui/imgui.cpp
    third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_tables.cpp
    third_party/imgui/imgui_widgets.cpp
    third_party/imgui/backends/imgui_impl_sdl2.cpp
    third_party/imgui/backends/imgui_impl_sdlrenderer2.cpp
    third_party/imgui/backends/imgui_impl_vulkan.cpp
)
target_include_directories(imgui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui)
target_compile_definitions(imgui PUBLIC IMGUI_IMPL_VULKAN_NO_PROTOTYPES VK_NO_PROTOTYPES)
target_link_libraries(imgui PUBLIC SDL2::SDL2 granite-vulkan)

set(GOLEM_OVERLAY_BUILD_IMGUI OFF CACHE BOOL "" FORCE)
set(GOLEM_OVERLAY_BUILD_PREVIEW OFF CACHE BOOL "" FORCE)
set(GOLEM_IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui" CACHE PATH "" FORCE)
set(GOLEM_SDL2_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../toolchain/shared/sdl2/x86_64-w64-mingw32" CACHE PATH "" FORCE)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../toolchain/bundled/golem-overlay" "${CMAKE_CURRENT_BINARY_DIR}/golem_overlay")

# ---- Renderer & GS Stack ------------------------------------------------------------------------
add_library(er_part_moves STATIC port/render/part_moves.cpp)
target_include_directories(er_part_moves PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/port/include
    ${CMAKE_CURRENT_SOURCE_DIR}/port/render
)
target_compile_options(er_part_moves PRIVATE ${ER_PORT_FLAGS})

add_library(er_render STATIC
    port/render/pass_draw.cpp
    port/render/render.cpp
    port/render/ripple.cpp
    port/render/vu1_record.cpp
)
target_include_directories(er_render PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/port/include
    ${CMAKE_CURRENT_SOURCE_DIR}/port/gs/shared
    ${CMAKE_CURRENT_SOURCE_DIR}/port/render
)
target_link_libraries(er_render PUBLIC er_part_moves)
target_compile_options(er_render PRIVATE ${ER_PORT_FLAGS})

add_library(er_gsn_vram STATIC port/gs/shared/gsn_vram.c)
target_include_directories(er_gsn_vram PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/port/include
    ${CMAKE_CURRENT_SOURCE_DIR}/port/gs/shared
)
target_compile_options(er_gsn_vram PRIVATE ${ER_PORT_FLAGS})

set(PCR_SEED_CPP "${CMAKE_CURRENT_BINARY_DIR}/pcr_pipeline_seed.cpp")
add_custom_command(
    OUTPUT "${PCR_SEED_CPP}"
    COMMAND ${CMAKE_COMMAND}
        "-DSEED=${CMAKE_CURRENT_SOURCE_DIR}/port/gs/pc/pipeline_seed.bin"
        "-DOUT=${PCR_SEED_CPP}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/pipeline_seed.cmake"
    DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/port/gs/pc/pipeline_seed.bin"
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/pipeline_seed.cmake"
)

add_library(er_pc STATIC
    port/gs/pc/pcr.cpp
    port/gs/pc/pcr_between.cpp
    port/gs/pc/pcr_canvas.cpp
    port/gs/pc/pcr_census.cpp
    port/gs/pc/pcr_gif.cpp
    port/gs/pc/pcr_gpu_time.cpp
    port/gs/pc/pcr_hang_watch.cpp
    port/gs/pc/pcr_native.cpp
    port/gs/pc/pcr_pipelines.cpp
    port/gs/pc/pcr_plane_pass.cpp
    port/gs/pc/pcr_rt.cpp
    port/gs/pc/pcr_textures.cpp
    "${PCR_SEED_CPP}"
)
target_include_directories(er_pc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/port/include
    ${CMAKE_CURRENT_SOURCE_DIR}/port/gs/shared
    ${CMAKE_CURRENT_SOURCE_DIR}/port/gs/pc
    ${CMAKE_CURRENT_SOURCE_DIR}/port/render
)
target_link_libraries(er_pc PUBLIC granite-vulkan er_render er_gsn_vram Threads::Threads)
target_compile_options(er_pc PRIVATE ${ER_PORT_FLAGS})

add_library(er_gs STATIC port/gs/gs_parallel.cpp)
target_include_directories(er_gs PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/port/include
    ${CMAKE_CURRENT_SOURCE_DIR}/port/platform
    ${CMAKE_CURRENT_SOURCE_DIR}/port/gs/pc
)
target_link_libraries(er_gs PUBLIC er_pc)
if(KF4_PARALLEL_GS)
    target_link_libraries(er_gs PUBLIC parallel-gs)
    target_compile_definitions(er_gs PUBLIC KF4_HAVE_PARALLEL_GS=1)
endif()
target_compile_options(er_gs PRIVATE ${ER_PORT_FLAGS})

# ---- PS2 Newlib libm ----------------------------------------------------------------------------
file(GLOB PS2_LIBM_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/port/sdk/newlib_libm/common/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/port/sdk/newlib_libm/math/*.c"
)
list(REMOVE_ITEM PS2_LIBM_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/port/sdk/newlib_libm/math/ef_sqrt.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/port/sdk/newlib_libm/math/wf_sqrt.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/port/sdk/newlib_libm/math/w_sqrt.c"
)
set_source_files_properties(
    "${CMAKE_CURRENT_SOURCE_DIR}/port/sdk/newlib_libm/math/sf_atan.c"
    PROPERTIES COMPILE_DEFINITIONS "atanf=ps2_atanf_newlib"
)
add_library(ps2_libm STATIC ${PS2_LIBM_SOURCES})
target_include_directories(ps2_libm PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/port/sdk/newlib_libm
    ${CMAKE_CURRENT_SOURCE_DIR}/port/sdk/newlib_libm/libc
)
target_compile_options(ps2_libm PRIVATE
    -include "${CMAKE_CURRENT_SOURCE_DIR}/port/sdk/libm_ps2_names.h"
    -fno-math-errno
    -ffp-contract=off
    -ffloat-store
    ${ER_EE_FLOAT_FLAGS}
    -w
)

# ---- Build revision header ----------------------------------------------------------------------
execute_process(
    COMMAND ${CMAKE_COMMAND}
        "-DSRC=${CMAKE_CURRENT_SOURCE_DIR}"
        "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/build_rev.h"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/build_rev.cmake"
)
add_custom_target(er_build_rev
    COMMAND ${CMAKE_COMMAND}
        "-DSRC=${CMAKE_CURRENT_SOURCE_DIR}"
        "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/build_rev.h"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/build_rev.cmake"
    COMMENT "Checking build_rev.h"
)

# ---- Port runtime library (er_port) -------------------------------------------------------------
file(GLOB PORT_PLATFORM_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/port/platform/*.c")
list(REMOVE_ITEM PORT_PLATFORM_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/port/platform/state_begin.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/port/platform/state_end.c"
)
file(GLOB PORT_AUDIO_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/port/audio/*.c")
file(GLOB PORT_DEBUG_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/port/debug/*.c")
file(GLOB PORT_MATH_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/port/math/*.c")
file(GLOB PORT_OVERLAY_C_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/port/overlay/*.c")
file(GLOB PORT_SDK_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/port/sdk/*.c")

add_library(er_port STATIC
    ${PORT_PLATFORM_SOURCES}
    port/platform/present_vk.cpp
    ${PORT_AUDIO_SOURCES}
    ${PORT_DEBUG_SOURCES}
    ${PORT_MATH_SOURCES}
    ${PORT_OVERLAY_C_SOURCES}
    port/overlay/overlay.cpp
    port/overlay/profiler.cpp
    port/overlay/profile_run_view.cpp
    ${PORT_SDK_SOURCES}
)
add_dependencies(er_port er_build_rev)
target_include_directories(er_port PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/port/include
    ${CMAKE_CURRENT_SOURCE_DIR}/port/platform
    ${CMAKE_CURRENT_SOURCE_DIR}/port/audio
    ${CMAKE_CURRENT_SOURCE_DIR}/port/overlay
    ${CMAKE_CURRENT_SOURCE_DIR}/port/gs/shared
    ${CMAKE_CURRENT_SOURCE_DIR}/port/gs/pc
    ${CMAKE_CURRENT_SOURCE_DIR}/../../toolchain/bundled/ps2-chd/libchdr/include
    ${CMAKE_CURRENT_BINARY_DIR}
)
target_compile_definitions(er_port PUBLIC KF4_HAVE_SDL=1 MICH_HAVE_LIBCHDR=1)
if(KF4_VULKAN_PRESENTER)
    target_compile_definitions(er_port PUBLIC KF4_HAVE_VULKAN_PRESENTER=1)
endif()
if(KF4_PARALLEL_GS)
    target_compile_definitions(er_port PUBLIC KF4_HAVE_PARALLEL_GS=1)
endif()
target_compile_options(er_port PRIVATE ${ER_PORT_FLAGS})
set_source_files_properties(
    port/platform/vu1.c
    PROPERTIES COMPILE_OPTIONS "-frounding-math;-ffp-contract=off"
)
set_source_files_properties(
    port/math/libvu0.c
    port/sdk/libm_ps2.c
    PROPERTIES COMPILE_OPTIONS "${ER_EE_FLOAT_FLAGS};-ffp-contract=off;-fno-math-errno"
)
target_link_libraries(er_port PUBLIC
    er_gs
    er_pc
    er_render
    er_gsn_vram
    ico_audio
    chdr-static
    imgui
    golem_overlay
    cjson
    ps2_libm
    SDL2::SDL2
    Threads::Threads
)
if(WIN32)
    target_link_libraries(er_port PUBLIC winmm ws2_32 dwmapi ole32 shell32 uuid)
elseif(UNIX AND NOT APPLE)
    target_link_libraries(er_port PUBLIC m dl)
endif()

# ---- Michigan PC executable ---------------------------------------------------------------------
option(MICH_USE_RECOMP "Build michigan.exe with the out-of-tree static recompilation bridge" ON)
set(_mich_default_recomp_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../semantic/Michigan - Report from Hell (Europe) (En,Fr,Es,It)/recomp/src")
set(MICH_RECOMP_SRC_DIR "${_mich_default_recomp_dir}"
    CACHE PATH "Path to PS2Recomp C++ sources for Michigan")

if(MICH_USE_RECOMP AND EXISTS "${MICH_RECOMP_SRC_DIR}/register_functions.cpp")
    set(MICH_RECOMP_UNITY_DIR "${CMAKE_CURRENT_BINARY_DIR}/recomp_unity")
    set(MICH_RECOMP_SHARDS "")
    foreach(_shard_idx RANGE 0 31)
        if(_shard_idx LESS 10)
            set(_shard_num "0${_shard_idx}")
        else()
            set(_shard_num "${_shard_idx}")
        endif()
        list(APPEND MICH_RECOMP_SHARDS "${MICH_RECOMP_UNITY_DIR}/recomp_unity_${_shard_num}.cpp")
    endforeach()

    find_package(Python3 COMPONENTS Interpreter QUIET)
    set(_mich_python_exe "")
    if(Python3_Interpreter_FOUND)
        set(_mich_python_exe "${Python3_EXECUTABLE}")
    else()
        find_package(Python3 COMPONENTS Interpreter REQUIRED)
        set(_mich_python_exe "${Python3_EXECUTABLE}")
    endif()

    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_recomp_unity.py")
    execute_process(
        COMMAND "${_mich_python_exe}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_recomp_unity.py"
            --src "${MICH_RECOMP_SRC_DIR}" --out "${MICH_RECOMP_UNITY_DIR}" --shards 32
        RESULT_VARIABLE _mich_unity_result
    )
    if(NOT _mich_unity_result EQUAL 0)
        message(FATAL_ERROR "gen_recomp_unity.py failed with exit code ${_mich_unity_result}")
    endif()

    add_library(mich_recomp STATIC ${MICH_RECOMP_SHARDS})
    target_compile_features(mich_recomp PRIVATE cxx_std_20)
    target_include_directories(mich_recomp PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/recomp_bridge
        ${CMAKE_CURRENT_SOURCE_DIR}/port/include
        ${MICH_RECOMP_SRC_DIR}
    )
    target_compile_options(mich_recomp PRIVATE
        -O2 -msse4.1 -mssse3 -fno-strict-aliasing -fwrapv
        -ffp-contract=off -fno-fast-math -Wno-everything ${ER_EE_FLOAT_FLAGS}
    )

    add_library(mich_recomp_bridge STATIC
        game/recomp_bridge/bridge_runtime.cpp
        game/recomp_bridge/bridge_syscalls.cpp
        game/recomp_bridge/bridge_stubs.cpp
        game/recomp_bridge/mich_port_hooks.cpp
        game/recomp_bridge/mich_menu_mouse.cpp
    )
    target_compile_features(mich_recomp_bridge PRIVATE cxx_std_20)
    target_include_directories(mich_recomp_bridge PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game
        ${CMAKE_CURRENT_SOURCE_DIR}/game/recomp_bridge
        ${CMAKE_CURRENT_SOURCE_DIR}/port/include
        ${MICH_RECOMP_SRC_DIR}
    )
    target_compile_options(mich_recomp_bridge PRIVATE
        -O2 -msse4.1 -mssse3 -Wall -Wextra -Wno-unused-parameter
    )
    target_link_libraries(mich_recomp_bridge PRIVATE SDL2::SDL2)

    add_executable(michigan
        port/platform/state_begin.c
        game/recomp_bridge/mich_recomp_main.cpp
        game/state_log.c
        game/quicksave.c
        ${MICH_RECOMP_SRC_DIR}/register_functions.cpp
        port/platform/state_end.c
    )
    target_compile_features(michigan PRIVATE cxx_std_20)
    target_include_directories(michigan PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game
        ${CMAKE_CURRENT_SOURCE_DIR}/game/recomp_bridge
        ${CMAKE_CURRENT_SOURCE_DIR}/port/include
        ${MICH_RECOMP_SRC_DIR}
    )
    target_compile_options(michigan PRIVATE
        $<$<COMPILE_LANGUAGE:C>:${ER_GAME_FLAGS}>
        $<$<COMPILE_LANGUAGE:CXX>:-O2;-msse4.1;-mssse3;-Wno-unused-parameter>
    )
    target_link_libraries(michigan PRIVATE mich_recomp mich_recomp_bridge er_port ps2_libm ico_audio SDL2::SDL2)
else()
    message(FATAL_ERROR "Michigan requires PS2Recomp sources at MICH_RECOMP_SRC_DIR=${MICH_RECOMP_SRC_DIR}")
endif()
if(WIN32)
    target_link_options(michigan PRIVATE -Wl,--disable-dynamicbase)
else()
    target_link_options(michigan PRIVATE -no-pie)
endif()
if(ER_SAN_FLAGS)
    target_link_options(michigan PRIVATE ${ER_SAN_FLAGS})
endif()
if(KF4_LTO)
    target_link_options(michigan PRIVATE -flto)
endif()

if(WIN32)
    get_filename_component(ER_COMPILER_BIN ${CMAKE_C_COMPILER} DIRECTORY)
    set(ER_RUNTIME_DLLS)
    foreach(dll libc++.dll libunwind.dll libwinpthread-1.dll libstdc++-6.dll libgcc_s_seh-1.dll)
        find_file(ER_DLL_${dll} ${dll} PATHS ${ER_COMPILER_BIN} ${ER_COMPILER_BIN}/../x86_64-w64-mingw32/bin
            NO_DEFAULT_PATH)
        if(ER_DLL_${dll})
            list(APPEND ER_RUNTIME_DLLS ${ER_DLL_${dll}})
        endif()
    endforeach()
    add_custom_command(TARGET michigan POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL2::SDL2>
            ${ER_RUNTIME_DLLS}
            $<TARGET_FILE_DIR:michigan>
        COMMAND_EXPAND_LISTS
    )
endif()

# ---- Unit Tests ---------------------------------------------------------------------------------
if(KF4_TESTS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests")
endif()
