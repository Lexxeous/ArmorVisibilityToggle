@echo off
setlocal
cd /d "%~dp0"
if defined VSCMD_VER goto build
if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" (
    call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
    if not errorlevel 1 goto build
)
set "AVT_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%AVT_VSWHERE%" (
    echo Visual Studio 2022 or Build Tools with Desktop development with C++ is required.
    echo Direct installer: https://aka.ms/vs/17/release/vs_buildtools.exe
    echo Select Desktop development with C++ including MSVC v143, Windows SDK, and CMake tools.
    pause
    exit /b 1
)
for /f "usebackq tokens=*" %%i in (`"%AVT_VSWHERE%" -latest -version "[17.0,18.0)" -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "AVT_VS_PATH=%%i"
if not defined AVT_VS_PATH (
    echo No Visual Studio 2022 C++ toolchain found. Install the Desktop development with C++ workload.
    echo Direct installer: https://aka.ms/vs/17/release/vs_buildtools.exe
    echo Select Desktop development with C++ including MSVC v143, Windows SDK, and CMake tools.
    pause
    exit /b 1
)
call "%AVT_VS_PATH%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
if errorlevel 1 (
    echo Visual Studio environment setup failed.
    pause
    exit /b 1
)
:build
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0build.ps1"
set "AVT_RESULT=%ERRORLEVEL%"
echo.
if not "%AVT_RESULT%"=="0" echo Build failed. Copy the error text above for diagnosis.
pause
exit /b %AVT_RESULT%
