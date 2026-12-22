@echo off
setlocal
cd /d "%~dp0"
if not exist assets\Tide.mp4 (
  echo Place the release sample Tide.mp4 in assets first.
  exit /b 1
)
call build.bat || exit /b 1
candle.exe -nologo -arch x64 LiteWall.wxs || exit /b 1
light.exe -nologo -ext WixUIExtension -cultures:en-us -out LiteWall-Setup.msi LiteWall.wixobj
exit /b %errorlevel%
