@echo off
REM One-shot setup for the Visual Studio-free (MinGW/MSYS2 UCRT64) build path.
REM 1) Installs MSYS2 to C:\msys64 if it is missing.
REM 2) Installs GCC, Ninja, CMake, SDL3, GLM, nlohmann-json, GoogleTest and
REM    clones bgfx.cmake (bgfx is not an MSYS2 package; CMake builds it).
REM 3) Configures, builds and tests the project with the windows-mingw preset.
setlocal EnableExtensions
set "ROOT=%~dp0.."
set "MSYS=C:\msys64"

if not exist "%MSYS%\usr\bin\bash.exe" (
    echo [1/4] Downloading MSYS2 installer...
    if not exist C:\temp mkdir C:\temp
    powershell -NoProfile -ExecutionPolicy Bypass -Command "Invoke-WebRequest -Uri 'https://github.com/msys2/msys2-installer/releases/download/nightly-x86_64/msys2-base-x86_64-latest.sfx.exe' -OutFile 'C:\temp\msys2-base.sfx.exe' -UseBasicParsing"
    if errorlevel 1 (
        echo FAILED to download MSYS2. Check the internet connection and retry.
        exit /b 1
    )
    echo [1/4] Extracting MSYS2 to C:\msys64 ...
    C:\temp\msys2-base.sfx.exe -y -oC:\
    if not exist "%MSYS%\usr\bin\bash.exe" (
        echo FAILED to extract MSYS2.
        exit /b 1
    )
) else (
    echo [1/4] MSYS2 already present at %MSYS%.
)

echo [2/4] Installing UCRT64 packages (this can take several minutes)...
"%MSYS%\usr\bin\bash.exe" -lc "pacman -Syu --noconfirm; for p in mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-sdl3 mingw-w64-ucrt-x86_64-glm mingw-w64-ucrt-x86_64-nlohmann-json mingw-w64-ucrt-x86_64-gtest mingw-w64-ucrt-x86_64-freetype mingw-w64-ucrt-x86_64-harfbuzz mingw-w64-ucrt-x86_64-fribidi git; do pacman -S --noconfirm --needed $p || echo WARNING: could not install $p; done"
if errorlevel 1 (
    echo NOTE: package install returned an error; build will continue so the next failure is visible.
)

echo [2b/4] Fetching bgfx.cmake source (not available as an MSYS2 package)...
if not exist "C:\temp\bgfx.cmake\CMakeLists.txt" (
    if not exist C:\temp mkdir C:\temp
    if exist "C:\temp\bgfx.cmake" rmdir /s /q "C:\temp\bgfx.cmake"
    "%MSYS%\usr\bin\bash.exe" -lc "git clone --recursive --depth 1 https://github.com/bkaradzic/bgfx.cmake.git /c/temp/bgfx.cmake"
    if errorlevel 1 (
        echo WARNING: cloning bgfx.cmake failed; check the internet connection.
    )
) else (
    echo bgfx.cmake already present at C:\temp\bgfx.cmake.
)

echo [3/4] Configuring and building...
cd /d "%ROOT%"
cmake --preset windows-mingw
if errorlevel 1 (
    echo Configure FAILED - see the messages above.
    exit /b 1
)
cmake --build --preset windows-mingw
if errorlevel 1 (
    echo Build FAILED - see the messages above.
    exit /b 1
)

echo [4/4] Running tests...
ctest --preset windows-mingw
echo.
echo Done. To run the game:
echo   set PATH=C:\msys64\ucrt64\bin;%%PATH%%
echo   build-mingw\cosmic_wings.exe
endlocal
