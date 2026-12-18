cmake_minimum_required(VERSION 3.25)

project(ProjectCosmicWings
    VERSION 0.1.0
    DESCRIPTION "A cross-platform 2.5D cooperative arcade space shooter"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(COSMIC_WINGS_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(COSMIC_WINGS_BUILD_TESTS "Build automated tests when dependencies are available" ON)

find_package(SDL3 CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(Threads REQUIRED)

# --- bgfx discovery ---------------------------------------------------------
# Accept either a CMake package (vcpkg), pkg-config (MSYS2), or a plain
# library found on CMAKE_PREFIX_PATH. The rest of the build links the
# resolved target through ${COSMIC_WINGS_BGFX_TARGET}.
set(COSMIC_WINGS_BGFX_TARGET "")

find_package(bgfx CONFIG QUIET)
if(TARGET bgfx::bgfx)
    set(COSMIC_WINGS_BGFX_TARGET bgfx::bgfx)
elseif(TARGET bgfx)
    add_library(bgfx::bgfx ALIAS bgfx)
    set(COSMIC_WINGS_BGFX_TARGET bgfx::bgfx)
endif()

if(NOT COSMIC_WINGS_BGFX_TARGET)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(BGFX QUIET IMPORTED_TARGET bgfx)
        if(TARGET PkgConfig::BGFX)
            set(COSMIC_WINGS_BGFX_TARGET PkgConfig::BGFX)
        endif()
    endif()
endif()

if(NOT COSMIC_WINGS_BGFX_TARGET)
    find_path(BGFX_INCLUDE_DIR NAMES bgfx/bgfx.h)
    find_library(BGFX_LIBRARY NAMES bgfx bgfxRelease bgfxDebug)
    if(BGFX_INCLUDE_DIR AND BGFX_LIBRARY)
        add_library(bgfx::bgfx UNKNOWN IMPORTED)
        set_target_properties(bgfx::bgfx PROPERTIES
            IMPORTED_LOCATION "${BGFX_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${BGFX_INCLUDE_DIR}"
        )
        # bgfx depends on bx; link it when it is installed alongside bgfx.
        find_library(BX_LIBRARY NAMES bx bxRelease bxDebug)
        if(BX_LIBRARY)
            target_link_libraries(bgfx::bgfx INTERFACE "${BX_LIBRARY}")
        endif()
        if(WIN32)
            target_link_libraries(bgfx::bgfx INTERFACE
                gdi32 user32 ole32 psapi dxguid dxgi d3d11 d3dcompiler dbghelp
            )
        endif()
        set(COSMIC_WINGS_BGFX_TARGET bgfx::bgfx)
    endif()
endif()

# bgfx is not packaged in MSYS2. When no installed copy is found, build it
# from a bgfx.cmake checkout (submodules included). tools/setup_mingw.cmd
# clones it to C:/temp/bgfx.cmake, or point COSMIC_WINGS_BGFX_SOURCE_DIR at one.
if(NOT COSMIC_WINGS_BGFX_TARGET)
    set(COSMIC_WINGS_BGFX_SOURCE_DIR "" CACHE PATH
        "Path to a bgfx.cmake source checkout (with submodules)")
    set(_cw_bgfx_source "${COSMIC_WINGS_BGFX_SOURCE_DIR}")
    if(NOT _cw_bgfx_source AND DEFINED ENV{COSMIC_WINGS_BGFX_SOURCE_DIR})
        set(_cw_bgfx_source "$ENV{COSMIC_WINGS_BGFX_SOURCE_DIR}")
    endif()
    if(NOT _cw_bgfx_source AND EXISTS "C:/temp/bgfx.cmake/CMakeLists.txt")
        set(_cw_bgfx_source "C:/temp/bgfx.cmake")
    endif()
    if(_cw_bgfx_source AND EXISTS "${_cw_bgfx_source}/CMakeLists.txt")
        message(STATUS "bgfx package not found; building from ${_cw_bgfx_source}")
        set(BGFX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        set(BGFX_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
        set(BGFX_INSTALL OFF CACHE BOOL "" FORCE)
        add_subdirectory("${_cw_bgfx_source}" "${CMAKE_BINARY_DIR}/_bgfx"
            EXCLUDE_FROM_ALL)
        if(TARGET bgfx)
            add_library(bgfx::bgfx ALIAS bgfx)
            set(COSMIC_WINGS_BGFX_TARGET bgfx::bgfx)
        endif()
    endif()
endif()

if(NOT COSMIC_WINGS_BGFX_TARGET)
    message(FATAL_ERROR
        "bgfx not found. Install a bgfx package (vcpkg manifest), or run "
        "tools/setup_mingw.cmd (clones bgfx.cmake to C:/temp/bgfx.cmake), or "
        "set COSMIC_WINGS_BGFX_SOURCE_DIR to a bgfx.cmake checkout. "
        "See README.md.")
endif()

# Core + platform + renderer + app as one static library, linked by the game
# executable and by tests. Gameplay modules will be added as separate targets.
add_library(cosmic_core STATIC
    src/core/Config.cpp
    src/core/Log.cpp
    src/platform/Window.cpp
    src/renderer/Renderer.cpp
    src/app/Application.cpp
)

target_include_directories(cosmic_core PUBLIC src)
target_compile_features(cosmic_core PUBLIC cxx_std_20)

target_link_libraries(cosmic_core
    PUBLIC
        nlohmann_json::nlohmann_json
    PRIVATE
        SDL3::SDL3
        Threads::Threads
        ${COSMIC_WINGS_BGFX_TARGET}
)

add_executable(cosmic_wings
    src/main.cpp
)

target_link_libraries(cosmic_wings
    PRIVATE
        cosmic_core
)

target_compile_features(cosmic_wings PRIVATE cxx_std_20)

function(cosmic_wings_apply_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive-)
        if(COSMIC_WINGS_WARNINGS_AS_ERRORS)
            target_compile_options(${target_name} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
        if(COSMIC_WINGS_WARNINGS_AS_ERRORS)
            target_compile_options(${target_name} PRIVATE -Werror)
        endif()
    endif()
endfunction()

cosmic_wings_apply_warnings(cosmic_core)
cosmic_wings_apply_warnings(cosmic_wings)

if(COSMIC_WINGS_BUILD_TESTS)
    find_package(GTest CONFIG QUIET)
    if(GTest_FOUND)
        enable_testing()
        add_executable(cosmic_core_tests
            tests/core_tests.cpp
        )
        target_link_libraries(cosmic_core_tests
            PRIVATE
                cosmic_core
                GTest::gtest_main
        )
        cosmic_wings_apply_warnings(cosmic_core_tests)
        if(TARGET GTest::gtest_main)
            include(GoogleTest)
            gtest_discover_tests(cosmic_core_tests)
        endif()
    else()
        message(STATUS "GoogleTest not found: automated tests are skipped.")
    endif()
endif()

if(MSVC)
    add_custom_command(TARGET cosmic_wings POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:cosmic_wings>
            $<TARGET_FILE_DIR:cosmic_wings>
        COMMAND_EXPAND_LISTS
    )
endif()
