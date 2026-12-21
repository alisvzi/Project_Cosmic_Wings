@echo off
rem Project Cosmic Wings - one-click launcher (single player).
rem Sets the MSYS2 UCRT64 runtime DLL path and starts the game from the
rem repository root so assets/ is found.
cd /d "%~dp0"
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
start "" "build-mingw\cosmic_wings.exe" --players 1
