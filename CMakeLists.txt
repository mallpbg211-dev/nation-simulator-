cmake_minimum_required(VERSION 3.22.1)

project(nation_simulator VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(ANDROID)
    option(NS_BUILD_APP "Build the NATION SIMULATOR application binary" ON)
    option(NS_BUILD_HOST_TESTS "Build raylib-free host unit tests" OFF)
else()
    option(NS_BUILD_APP "Build the NATION SIMULATOR application binary" OFF)
    option(NS_BUILD_HOST_TESTS "Build raylib-free host unit tests" ON)
endif()

# Strict compiler warnings and flags for project C++ targets (per CODING_STANDARDS.md).
# Third-party dependencies such as raylib are intentionally excluded from these flags.
add_library(ns_compile_options INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(ns_compile_options INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wconversion
        -fno-exceptions
        -fno-rtti
    )
endif()

# ---------------------------------------------------------------------------
# core (raylib-free, host-testable)
# ---------------------------------------------------------------------------
add_library(ns_core STATIC
    src/core/src/app_state.cpp
    src/core/src/log.cpp
    src/core/src/model_bench_state.cpp
)
target_include_directories(ns_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/include
)
target_link_libraries(ns_core PRIVATE ns_compile_options)
if(ANDROID)
    target_link_libraries(ns_core PRIVATE log)
endif()

# ---------------------------------------------------------------------------
# input logic (raylib-free, host-testable)
# ---------------------------------------------------------------------------
add_library(ns_input_logic STATIC
    src/input/src/input_processor.cpp
)
target_include_directories(ns_input_logic PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/input/include
)
target_link_libraries(ns_input_logic
    PUBLIC ns_core
    PRIVATE ns_compile_options
)

# ---------------------------------------------------------------------------
# camera (raylib-free, host-testable)
# ---------------------------------------------------------------------------
add_library(ns_camera STATIC
    src/camera/src/orbit_camera.cpp
)
target_include_directories(ns_camera PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/camera/include
)
target_link_libraries(ns_camera
    PUBLIC ns_core
    PRIVATE ns_compile_options
)

# ---------------------------------------------------------------------------
# character (raylib-free, host-testable)
# ---------------------------------------------------------------------------
add_library(ns_character STATIC
    src/character/src/player_controller.cpp
)
target_include_directories(ns_character PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/character/include
)
target_link_libraries(ns_character
    PUBLIC ns_core
    PRIVATE ns_compile_options
)

# ---------------------------------------------------------------------------
# third-party JSON parser: cJSON v1.7.18 (MIT License, pure C89, no exceptions)
# ---------------------------------------------------------------------------
add_library(cjson STATIC
    third_party/cjson/cJSON.c
)
target_include_directories(cjson PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cjson
)

# ---------------------------------------------------------------------------
# country data & selection logic (raylib-free, host-testable)
# ---------------------------------------------------------------------------
add_library(ns_country STATIC
    src/country/src/country_loader.cpp
    src/country/src/country_select_state.cpp
)
target_include_directories(ns_country PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/country/include
)
target_link_libraries(ns_country
    PUBLIC ns_core
    PRIVATE cjson ns_compile_options
)

# ---------------------------------------------------------------------------
# city world & landmark layout (raylib-free, host-testable)
# ---------------------------------------------------------------------------
add_library(ns_world STATIC
    src/world/src/city_loader.cpp
    src/world/src/city_world.cpp
)
target_include_directories(ns_world PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/world/include
)
target_link_libraries(ns_world
    PUBLIC ns_country ns_core
    PRIVATE cjson ns_compile_options
)

# ---------------------------------------------------------------------------
# deterministic simulation & government decisions (raylib-free, host-testable)
# ---------------------------------------------------------------------------
add_library(ns_sim STATIC
    src/sim/src/sim_config_loader.cpp
    src/sim/src/game_simulation.cpp
)
target_include_directories(ns_sim PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/sim/include
)
target_link_libraries(ns_sim
    PUBLIC ns_country ns_core
    PRIVATE cjson ns_compile_options
)

# ---------------------------------------------------------------------------
# crash-safe versioned save & CRC backup fallback (raylib-free, host-testable)
# ---------------------------------------------------------------------------
add_library(ns_save STATIC
    src/save/src/save_serializer.cpp
    src/save/src/save_file_io.cpp
)
target_include_directories(ns_save PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/save/include
)
target_link_libraries(ns_save
    PUBLIC ns_sim ns_core
    PRIVATE ns_compile_options
)

# ---------------------------------------------------------------------------
# Native application (raylib + platform + input + graphics + composition root)
# ---------------------------------------------------------------------------
if(NS_BUILD_APP)
    include(FetchContent)

    if(ANDROID)
        set(PLATFORM "Android" CACHE STRING "" FORCE)
        set(OPENGL_VERSION "ES 2.0" CACHE STRING "" FORCE)
    endif()
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(WITH_PIC ON CACHE BOOL "" FORCE)

    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(raylib)

    add_library(ns_platform STATIC
        src/platform/src/save_storage.cpp
        src/platform/src/storage_test.cpp
    )
    target_include_directories(ns_platform PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/include
    )
    if(ANDROID)
        # NDK android.toolchain.cmake defines ANDROID_NDK (default legacy toolchain);
        # raylib adds native_app_glue only in its own directory scope, not via PUBLIC target includes.
        if(DEFINED ANDROID_NDK AND EXISTS "${ANDROID_NDK}/sources/android/native_app_glue")
            target_include_directories(ns_platform PRIVATE
                "${ANDROID_NDK}/sources/android/native_app_glue"
            )
        elseif(DEFINED CMAKE_ANDROID_NDK AND EXISTS "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue")
            target_include_directories(ns_platform PRIVATE
                "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue"
            )
        else()
            message(FATAL_ERROR "Unable to locate Android NDK native_app_glue directory (ANDROID_NDK='${ANDROID_NDK}')")
        endif()
    endif()
    target_link_libraries(ns_platform
        PUBLIC ns_core ns_save
        PRIVATE raylib ns_compile_options
    )

    add_library(ns_input STATIC
        src/input/src/raylib_input_adapter.cpp
    )
    target_include_directories(ns_input PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/input/include
    )
    target_link_libraries(ns_input
        PUBLIC ns_input_logic ns_core
        PRIVATE raylib ns_compile_options
    )

    add_library(ns_graphics STATIC
        src/graphics/src/city_mesh_builder.cpp
        src/graphics/src/game_modals.cpp
        src/graphics/src/minimal_scene.cpp
    )
    target_include_directories(ns_graphics PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/graphics/include
    )
    target_link_libraries(ns_graphics
        PUBLIC ns_core ns_platform ns_input ns_camera ns_character ns_country ns_world ns_sim ns_save
        PRIVATE raylib ns_compile_options
    )

    if(ANDROID)
        # NativeActivity expects libmain.so with ANativeActivity_onCreate exported.
        # raylib 5.5 embeds android_native_app_glue.c and invokes main(argc, argv).
        add_library(main SHARED src/main.cpp)
        target_link_libraries(main PRIVATE
            ns_graphics
            ns_platform
            ns_input
            ns_input_logic
            ns_camera
            ns_character
            ns_country
            ns_world
            ns_sim
            ns_save
            ns_core
            cjson
            raylib
            android
            log
            EGL
            GLESv2
            OpenSLES
            m
            atomic
            ns_compile_options
        )
        target_link_options(main PRIVATE "-Wl,-u,ANativeActivity_onCreate")
    else()
        add_executable(nation_simulator src/main.cpp)
        target_link_libraries(nation_simulator PRIVATE
            ns_graphics
            ns_platform
            ns_input
            ns_input_logic
            ns_camera
            ns_character
            ns_country
            ns_world
            ns_sim
            ns_save
            ns_core
            cjson
            raylib
            ns_compile_options
        )
    endif()
endif()

# ---------------------------------------------------------------------------
# Host unit tests (no raylib dependency)
# ---------------------------------------------------------------------------
if(NS_BUILD_HOST_TESTS)
    enable_testing()

    add_executable(test_app_state tests/test_app_state.cpp)
    target_link_libraries(test_app_state PRIVATE ns_core ns_compile_options)
    add_test(NAME core_app_state COMMAND test_app_state)

    add_executable(test_input_processor tests/test_input_processor.cpp)
    target_link_libraries(test_input_processor PRIVATE ns_input_logic ns_core ns_compile_options)
    add_test(NAME input_processor COMMAND test_input_processor)

    add_executable(test_orbit_camera tests/test_orbit_camera.cpp)
    target_link_libraries(test_orbit_camera PRIVATE ns_camera ns_core ns_compile_options)
    add_test(NAME orbit_camera COMMAND test_orbit_camera)

    add_executable(test_player_controller tests/test_player_controller.cpp)
    target_link_libraries(test_player_controller PRIVATE ns_character ns_core ns_compile_options)
    add_test(NAME player_controller COMMAND test_player_controller)

    add_executable(test_model_bench_state tests/test_model_bench_state.cpp)
    target_link_libraries(test_model_bench_state PRIVATE ns_core ns_compile_options)
    add_test(NAME model_bench_state COMMAND test_model_bench_state)

    add_executable(test_country_loader tests/test_country_loader.cpp)
    target_compile_definitions(test_country_loader PRIVATE
        NS_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/data"
    )
    target_link_libraries(test_country_loader PRIVATE ns_country ns_core ns_compile_options)
    add_test(NAME country_loader COMMAND test_country_loader)

    add_executable(test_city_and_sim tests/test_city_and_sim.cpp)
    target_compile_definitions(test_city_and_sim PRIVATE
        NS_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/data"
    )
    target_link_libraries(test_city_and_sim PRIVATE ns_world ns_sim ns_country ns_core ns_compile_options)
    add_test(NAME city_and_sim COMMAND test_city_and_sim)

    add_executable(test_save_system tests/test_save_system.cpp)
    target_compile_definitions(test_save_system PRIVATE
        NS_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/data"
    )
    target_link_libraries(test_save_system PRIVATE ns_save ns_sim ns_country ns_core ns_compile_options)
    add_test(NAME save_system COMMAND test_save_system)
endif()
