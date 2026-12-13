@echo off
setlocal
cd /d "%~dp0"
set "PATH=C:\msys64\usr\bin;C:\msys64\ucrt64\bin;%PATH%"
where bash >nul 2>nul
if errorlevel 1 (
  echo [!] Bash not found. Install MSYS2: https://www.msys2.org/
  exit /b 1
)
bash build-installer.sh
endlocal
