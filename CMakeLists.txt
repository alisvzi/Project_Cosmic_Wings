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

# --- GLM (header-only math) -------------------------------------------------
find_package(glm CONFIG QUIET)
if(TARGET glm::glm)
    set(COSMIC_WINGS_GLM_TARGET glm::glm)
elseif(TARGET glm::glm-header-only)
    set(COSMIC_WINGS_GLM_TARGET glm::glm-header-only)
else()
    find_path(GLM_INCLUDE_DIR NAMES glm/glm.hpp)
    if(NOT GLM_INCLUDE_DIR)
        message(FATAL_ERROR "GLM not found. Install glm (MSYS2: pacman -S mingw-w64-ucrt-x86_64-glm).")
    endif()
    add_library(cw_glm INTERFACE)
    target_include_directories(cw_glm INTERFACE "${GLM_INCLUDE_DIR}")
    set(COSMIC_WINGS_GLM_TARGET cw_glm)
endif()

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

# bimg (bgfx's image decoder) is only available when bgfx is built from
# source through bgfx.cmake. Current bgfx.cmake splits it into `bimg`
# (core: image alloc/free) and `bimg_decode` (imageParse and the decoders);
# both are needed. Texture decoding from files degrades gracefully when they
# are absent (procedural textures still work).
set(COSMIC_WINGS_BIMG_TARGETS "")
if(TARGET bimg_decode)
    list(APPEND COSMIC_WINGS_BIMG_TARGETS bimg_decode)
elseif(TARGET bimg::bimg_decode)
    list(APPEND COSMIC_WINGS_BIMG_TARGETS bimg::bimg_decode)
endif()
if(TARGET bimg)
    list(APPEND COSMIC_WINGS_BIMG_TARGETS bimg)
elseif(TARGET bimg::bimg)
    list(APPEND COSMIC_WINGS_BIMG_TARGETS bimg::bimg)
endif()

# --- Text shaping stack (Phase 4): FreeType + HarfBuzz + FriBidi -----------
# Optional. When all three are found, localization::TextShaper shapes text with
# HarfBuzz + FriBidi and renderer::TextRenderer rasterizes glyphs with
# FreeType. Without them the project still builds and runs, with text
# rendering disabled (COSMIC_WINGS_HAS_TEXT_SHAPING is not defined).
find_path(HARFBUZZ_INCLUDE_DIR NAMES harfbuzz/hb.h)
find_library(HARFBUZZ_LIBRARY NAMES harfbuzz)
find_path(FRIBIDI_INCLUDE_DIR NAMES fribidi/fribidi.h)
find_library(FRIBIDI_LIBRARY NAMES fribidi)
find_path(FREETYPE_INCLUDE_DIR NAMES ft2build.h PATH_SUFFIXES freetype2)
find_library(FREETYPE_LIBRARY NAMES freetype)

set(COSMIC_WINGS_HAS_TEXT_SHAPING OFF)
if(HARFBUZZ_INCLUDE_DIR AND HARFBUZZ_LIBRARY AND
   FRIBIDI_INCLUDE_DIR AND FRIBIDI_LIBRARY AND
   FREETYPE_INCLUDE_DIR AND FREETYPE_LIBRARY)
    set(COSMIC_WINGS_HAS_TEXT_SHAPING ON)
    message(STATUS "Text shaping enabled: HarfBuzz + FriBidi + FreeType")
else()
    message(STATUS "Text shaping disabled: install FreeType, HarfBuzz and FriBidi "
        "(MSYS2: pacman -S mingw-w64-ucrt-x86_64-freetype mingw-w64-ucrt-x86_64-harfbuzz mingw-w64-ucrt-x86_64-fribidi)")
endif()

# Core + platform + renderer + assets + localization + app as one static
# library, linked by the game executable and by tests.
add_library(cosmic_core STATIC
    src/core/Config.cpp
    src/core/Log.cpp
    src/platform/Window.cpp
    src/platform/InputTranslation.cpp
    src/platform/SdlAudio.cpp
    src/audio/Audio.cpp
    src/input/InputTypes.cpp
    src/input/ActionMap.cpp
    src/input/InputRouter.cpp
    src/gameplay/GameplayConfig.cpp
    src/gameplay/Weapon.cpp
    src/gameplay/Pickup.cpp
    src/gameplay/Enemy.cpp
    src/gameplay/Hazard.cpp
    src/gameplay/Courier.cpp
    src/gameplay/Sentinel.cpp
    src/gameplay/Wave.cpp
    src/gameplay/Player.cpp
    src/gameplay/ProjectilePool.cpp
    src/gameplay/GameSession.cpp
    src/localization/Locale.cpp
    src/localization/Catalog.cpp
    src/localization/Localization.cpp
    src/localization/TextShaper.cpp
    src/assets/GltfAsset.cpp
    src/assets/cgltf_impl.cpp
    src/renderer/Camera2D.cpp
    src/renderer/MipChain.cpp
    src/renderer/Texture.cpp
    src/renderer/ShaderLibrary.cpp
    src/renderer/SpriteBatch.cpp
    src/renderer/ParticleSystem.cpp
    src/renderer/Background.cpp
    src/renderer/MeshRenderer.cpp
    src/renderer/TextRenderer.cpp
    src/renderer/Renderer.cpp
    src/app/AssetPaths.cpp
    src/app/ProceduralTextures.cpp
    src/app/Application.cpp
    src/app/DemoScene.cpp
    src/app/GameScene.cpp
)

target_include_directories(cosmic_core PUBLIC src)
target_include_directories(cosmic_core PRIVATE third_party/cgltf)
target_compile_features(cosmic_core PUBLIC cxx_std_20)

target_link_libraries(cosmic_core
    PUBLIC
        nlohmann_json::nlohmann_json
        ${COSMIC_WINGS_GLM_TARGET}
    PRIVATE
        SDL3::SDL3
        Threads::Threads
        ${COSMIC_WINGS_BGFX_TARGET}
)

if(COSMIC_WINGS_BIMG_TARGETS)
    target_link_libraries(cosmic_core PRIVATE ${COSMIC_WINGS_BIMG_TARGETS})
    target_compile_definitions(cosmic_core PRIVATE COSMIC_WINGS_HAVE_BIMG=1)
endif()

if(COSMIC_WINGS_HAS_TEXT_SHAPING)
    target_include_directories(cosmic_core PRIVATE
        "${HARFBUZZ_INCLUDE_DIR}"
        "${FRIBIDI_INCLUDE_DIR}"
        "${FREETYPE_INCLUDE_DIR}"
    )
    target_link_libraries(cosmic_core PRIVATE
        "${HARFBUZZ_LIBRARY}"
        "${FRIBIDI_LIBRARY}"
        "${FREETYPE_LIBRARY}"
    )
    # Public so the test suite can gate shaping assertions on the same flag;
    # the localization headers themselves expose no third-party types.
    target_compile_definitions(cosmic_core PUBLIC COSMIC_WINGS_HAS_TEXT_SHAPING=1)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/shaders_generated/vs_sprite_dxbc.h")
    target_compile_definitions(cosmic_core PRIVATE COSMIC_WINGS_HAS_GENERATED_SHADERS=1)
endif()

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
            tests/assets_tests.cpp
            tests/renderer_tests.cpp
            tests/input_tests.cpp
            tests/gameplay_tests.cpp
            tests/enemy_tests.cpp
            tests/weapon_tests.cpp
            tests/audio_tests.cpp
            tests/localization_tests.cpp
            tests/hazard_tests.cpp
            tests/courier_tests.cpp
            tests/sentinel_tests.cpp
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
