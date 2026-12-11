@echo off
chcp 65001 >nul
setlocal EnableDelayedExpansion
title CS 1.6 Nokia E52 Edition v1.4 - Build
cd /d "%~dp0"
set "SDK=C:\S60\devices\S60_3rd_FP2_SDK_v1.1"

:menu
cls
echo.
echo  CS 1.6 Nokia Edition v1.4 (button phones only)
echo  ==========================================
echo  [1] Download and set up SDKs
echo  [2] Build for E52 / S60 3rd FP2
echo  [3] Build multi-device for button phones (FP1 + FP2 + JAR/JAD)
echo  [0] Exit
echo.
set "CH="
set /p CH="Select: "
if "!CH!"=="1" goto :getsdk
if "!CH!"=="2" goto :builde52
if "!CH!"=="3" goto :buildmulti
if "!CH!"=="0" goto :eof
goto :menu

:checkpy
py -3 --version >nul 2>nul
if %errorlevel%==0 (
  set "PY=py -3"
  goto :eof
)
python --version >nul 2>nul
if %errorlevel%==0 (
  set "PY=python"
  goto :eof
)
echo Python not found. Installing...
winget install -e --id Python.Python.3.12 --accept-package-agreements --accept-source-agreements
set "PY=py -3"
goto :eof

:builde52
call :checkpy
if not exist "%SDK%\epoc32\tools\makesis.exe" (
  echo S60 3rd FP2 SDK not found. Choose [1] first.
  pause
  goto :menu
)
%PY% build.py
pause
goto :menu

:buildmulti
call :checkpy
echo.
echo Multi-device build for button phones:
echo   native SISX  - S60 3rd FP2 (E52, E55, E72, E73, E5, N86, N85, N79, C5, X5)
echo   universal SISX - S60 3rd FP1 + FP2 (N95, N82, N81, E90, 6120, 5320, N73, N93)
echo   JAR + JAD    - any button Nokia with MIDP 2.0 / CLDC 1.1
echo.
%PY% build.py
pause
goto :menu

:getsdk
echo.
echo S60 3rd Edition FP2 SDK is required at:
echo   %SDK%
echo.
if exist "%~dp0sdk_url.txt" (
  for /f "usebackq delims=" %%U in ("%~dp0sdk_url.txt") do set "SDKURL=%%U"
  echo Downloading SDK from sdk_url.txt ...
  powershell -NoProfile -Command "$ProgressPreference='SilentlyContinue'; Invoke-WebRequest -UseBasicParsing -Uri '!SDKURL!' -OutFile '%~dp0sdk_download.zip'"
  if exist "%~dp0sdk_download.zip" (
    echo Extracting...
    powershell -NoProfile -Command "Expand-Archive -LiteralPath '%~dp0sdk_download.zip' -DestinationPath 'C:\S60\devices' -Force"
    del "%~dp0sdk_download.zip" >nul 2>&1
  )
  if exist "%SDK%\epoc32\tools\makesis.exe" (
    echo SDK installed automatically.
    pause
    goto :menu
  )
)
echo The SDK is proprietary and cannot be downloaded automatically
echo without a direct URL from your own licensed copy.
echo Put that URL into sdk_url.txt next to start.bat and run [1] again.
echo.
echo Required SDKs for v1.4 button-phone targets:
echo   S60 3rd FP2 SDK  - E52, E55, E72, E73, E5, N86, N85, N79, C5, X5
echo   S60 3rd FP1 SDK  - N95, N82, N81, E90, 6120, 5320
echo   S60 3rd SDK      - N93, N93i, N73
pause
goto :menu
