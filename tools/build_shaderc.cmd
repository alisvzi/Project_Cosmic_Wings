@echo off
REM Builds bgfx shaderc (the shader compiler) from the bgfx.cmake checkout and
REM regenerates the embedded shader headers in src/renderer/shaders_generated/.
REM Only needed when shader sources in shaders/ change; the generated headers
REM are meant to be committed, so normal builds do not run this.
REM
REM Requires the MSYS2 UCRT64 toolchain (GCC + Ninja) and bgfx.cmake cloned to
REM C:\temp\bgfx.cmake (tools\setup_mingw.cmd does both).
setlocal EnableExtensions
set "ROOT=%~dp0.."
set "BGFX_CMAKE=C:\temp\bgfx.cmake"
set "BUILD_SHADERC=%ROOT%\build-shaderc"
set "SHADERC_EXE=%BUILD_SHADERC%\cmake\bgfx\shaderc.exe"
set "BGFX_SHADER_INCLUDE=%ROOT%\build-mingw\_deps\bgfx-src\src"

if not exist "%BGFX_CMAKE%\CMakeLists.txt" (
    echo bgfx.cmake not found at %BGFX_CMAKE%. Run tools\setup_mingw.cmd first.
    exit /b 1
)

set "FETCH_ARGS="
if exist "%ROOT%\build-mingw\_deps\bx-src\include\bx\bx.h" (
    set "FETCH_ARGS=%FETCH_ARGS% -DFETCHCONTENT_SOURCE_DIR_BX=%ROOT%\build-mingw\_deps\bx-src"
)
if exist "%ROOT%\build-mingw\_deps\bimg-src\include\bimg\bimg.h" (
    set "FETCH_ARGS=%FETCH_ARGS% -DFETCHCONTENT_SOURCE_DIR_BIMG=%ROOT%\build-mingw\_deps\bimg-src"
)
if exist "%ROOT%\build-mingw\_deps\bgfx-src\include\bgfx\bgfx.h" (
    set "FETCH_ARGS=%FETCH_ARGS% -DFETCHCONTENT_SOURCE_DIR_BGFX=%ROOT%\build-mingw\_deps\bgfx-src"
)

echo [1/3] Configuring shaderc...
cmake -S "%BGFX_CMAKE%" -B "%BUILD_SHADERC%" -G Ninja ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe ^
    -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe ^
    -DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/ninja.exe ^
    -DBGFX_BUILD_TOOLS=ON ^
    -DBGFX_BUILD_TOOLS_SHADER=ON ^
    -DBGFX_BUILD_TOOLS_BIN2C=OFF ^
    -DBGFX_BUILD_TOOLS_GEOMETRY=OFF ^
    -DBGFX_BUILD_TOOLS_TEXTURE=OFF ^
    -DBGFX_BUILD_EXAMPLES=OFF ^
    -DBGFX_INSTALL=OFF ^
    %FETCH_ARGS%
if errorlevel 1 (
    echo Configure FAILED - see the messages above.
    exit /b 1
)

echo [2/3] Building shaderc (this takes a while)...
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
cmake --build "%BUILD_SHADERC%" --target shaderc
if errorlevel 1 (
    echo Build FAILED - see the messages above.
    exit /b 1
)
if not exist "%SHADERC_EXE%" (
    echo shaderc.exe was not produced at %SHADERC_EXE%.
    exit /b 1
)

echo [3/3] Compiling shaders...
if not exist "%BGFX_SHADER_INCLUDE%\bgfx_shader.sh" (
    set "BGFX_SHADER_INCLUDE="
)
cmake -DSHADERC="%SHADERC_EXE%" -DBGFX_SHADER_INCLUDE="%BGFX_SHADER_INCLUDE%" -P "%ROOT%\tools\compile_shaders.cmake"
if errorlevel 1 (
    echo Shader compilation FAILED - see the messages above.
    exit /b 1
)

echo Done. Re-run cmake --preset windows-mingw so the build picks up the generated headers.
endlocal
