@echo off
setlocal
cd /d "%~dp0"
set PATH=C:\msys64\mingw64\bin;C:\msys64\usr\bin;%PATH%
where qmake6 >nul 2>nul
if errorlevel 1 (
  echo [!] qmake6 not found. Install MSYS2 Qt6: pacman -S mingw-w64-x86_64-qt6-base mingw-w64-x86_64-make
  exit /b 1
)
call bash build.sh
endlocal
