@echo off
setlocal
cd /d "%~dp0"
if defined VSCMD_VER goto compile
set "finder=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%finder%" goto missing
for /f "usebackq delims=" %%i in (`"%finder%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vs=%%i"
if not defined vs goto missing
call "%vs%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 || exit /b 1
:compile
if /I not "%VSCMD_ARG_TGT_ARCH%"=="x64" goto missing
rc /nologo litewall.rc || exit /b 1
cl /nologo /std:c++17 /utf-8 /O2 /MT /EHsc /W3 litewall.cpp litewall.res /Fe:LiteWall.exe /link /SUBSYSTEM:WINDOWS
exit /b %errorlevel%
:missing
echo Install MSVC with Desktop development with C++ and the Windows SDK, then run from an x64 Native Tools prompt.
exit /b 1
