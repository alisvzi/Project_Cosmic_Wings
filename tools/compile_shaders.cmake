# Compiles all GLSL shader sources in shaders/glsl/ into embedded C headers
# (src/renderer/shaders_generated/*.h) for bgfx.
#
# Usage:
#   cmake -DSHADERC=<path/to/shaderc[.exe]> \
#         -DBGFX_SHADER_INCLUDE=<path/to/bgfx/src> \
#         -P tools/compile_shaders.cmake
#
# The generated headers are committed to the repository, so a normal build
# does not require shaderc. Re-run this script after editing shader sources.
# Output directory defaults to src/renderer/shaders_generated and can be
# overridden with -DOUTPUT_DIR=<dir>.

cmake_minimum_required(VERSION 3.25)

get_filename_component(CW_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

set(SHADERC "" CACHE FILEPATH "Path to the bgfx shaderc executable")
if(NOT SHADERC AND DEFINED ENV{SHADERC})
    set(SHADERC "$ENV{SHADERC}")
endif()
if(NOT SHADERC)
    foreach(_candidate
            "${CW_ROOT}/build-shaderc/cmake/bgfx/shaderc.exe"
            "${CW_ROOT}/build-shaderc/cmake/bgfx/shaderc"
            "${CW_ROOT}/build-mingw/_bgfx/cmake/bgfx/shaderc.exe"
            "${CW_ROOT}/build/_bgfx/cmake/bgfx/shaderc.exe")
        if(EXISTS "${_candidate}")
            set(SHADERC "${_candidate}")
            break()
        endif()
    endforeach()
endif()
if(NOT SHADERC OR NOT EXISTS "${SHADERC}")
    message(FATAL_ERROR
        "shaderc not found. Pass -DSHADERC=<path> (or set the SHADERC "
        "environment variable). See docs/ASSET_PIPELINE.md for how to build it.")
endif()

set(BGFX_SHADER_INCLUDE "" CACHE PATH "Directory containing bgfx_shader.sh (bgfx/src)")
if(NOT BGFX_SHADER_INCLUDE AND DEFINED ENV{BGFX_SHADER_INCLUDE})
    set(BGFX_SHADER_INCLUDE "$ENV{BGFX_SHADER_INCLUDE}")
endif()
if(NOT BGFX_SHADER_INCLUDE)
    foreach(_candidate
            "${CW_ROOT}/build-mingw/_deps/bgfx-src/src"
            "${CW_ROOT}/build/_deps/bgfx-src/src"
            "${CW_ROOT}/build-shaderc/_deps/bgfx-src/src")
        if(EXISTS "${_candidate}/bgfx_shader.sh")
            set(BGFX_SHADER_INCLUDE "${_candidate}")
            break()
        endif()
    endforeach()
endif()
if(NOT BGFX_SHADER_INCLUDE OR NOT EXISTS "${BGFX_SHADER_INCLUDE}/bgfx_shader.sh")
    message(FATAL_ERROR
        "bgfx_shader.sh not found. Pass -DBGFX_SHADER_INCLUDE=<bgfx/src> "
        "(or set the BGFX_SHADER_INCLUDE environment variable).")
endif()

if(NOT OUTPUT_DIR)
    set(OUTPUT_DIR "${CW_ROOT}/src/renderer/shaders_generated")
endif()
file(MAKE_DIRECTORY "${OUTPUT_DIR}")

# name|shader type (v = vertex, f = fragment)
set(CW_SHADERS
    "vs_sprite|v"
    "fs_sprite|f"
    "vs_fullscreen|v"
    "fs_starfield|f"
    "vs_mesh|v"
    "fs_mesh|f"
    "fs_bloom_prefilter|f"
    "fs_bloom_downsample|f"
    "fs_bloom_upsample|f"
    "fs_post|f"
    "fs_parallax|f"
)

# bgfx embedded shader array suffix|shaderc profile
set(CW_PROFILES
    "dxbc|s_5_0"
    "dxil|s_6_0"
    "glsl|330"
    "essl|300_es"
    "spv|spirv"
    "wgsl|wgsl"
)

set(CW_FAILED 0)
foreach(_entry IN LISTS CW_SHADERS)
    string(REPLACE "|" ";" _parts "${_entry}")
    list(GET _parts 0 _shader)
    list(GET _parts 1 _type)

    foreach(_profile_entry IN LISTS CW_PROFILES)
        string(REPLACE "|" ";" _profile_parts "${_profile_entry}")
        list(GET _profile_parts 0 _suffix)
        list(GET _profile_parts 1 _profile)

        set(_input "${CW_ROOT}/shaders/glsl/${_shader}.sc")
        set(_array "${_shader}_${_suffix}")
        set(_output "${OUTPUT_DIR}/${_array}.h")

        execute_process(
            COMMAND "${SHADERC}"
                -f "${_input}"
                -o "${_output}"
                --type "${_type}"
                --platform windows
                --profile "${_profile}"
                --varyingdef "${CW_ROOT}/shaders/varying.def.sc"
                -i "${BGFX_SHADER_INCLUDE}"
                --bin2c "${_array}"
            RESULT_VARIABLE _result
            OUTPUT_VARIABLE _stdout
            ERROR_VARIABLE _stderr
        )
        if(NOT _result EQUAL 0)
            message(SEND_ERROR "shaderc failed for ${_array} (profile ${_profile}):\n${_stdout}\n${_stderr}")
            set(CW_FAILED 1)
        else()
            message(STATUS "compiled ${_array}")
        endif()
    endforeach()
endforeach()

if(CW_FAILED)
    message(FATAL_ERROR "One or more shaders failed to compile.")
endif()
message(STATUS "All shaders compiled into ${OUTPUT_DIR}")
