@echo off
chcp 65001 >nul
setlocal EnableDelayedExpansion
title CS 1.6 Nokia E52 Edition v1.4 - Build
cd /d "%~dp0"
set "SDK=C:\S60\devices\S60_3rd_FP2_SDK_v1.1"
set "SDK_FP1=C:\S60\devices\S60_3rd_FP1"
if not exist "%SDK_FP1%\epoc32\tools\makesis.exe" if not exist "%SDK_FP1%\Epoc32\tools\makesis.exe" (
  if exist "C:\Symbian\9.2\S60_3rd_FP1\Epoc32\tools\makesis.exe" set "SDK_FP1=C:\Symbian\9.2\S60_3rd_FP1"
)

:menu
cls
echo.
echo  CS 1.6 Nokia Edition v1.4 (button phones only)
echo  ==========================================
echo  [1] Download and set up SDKs
echo  [2] Build for E52 / S60 3rd FP2
echo  [3] Build native FP1 + FP2 + universal + JAR/JAD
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
echo   CS16_E52.sisx       native C++ FP2 (E52, E55, E72, E73, E5, N86, N85, N79, C5, X5)
echo   CS16_E52_UNIVERSAL  native C++ S60 3rd + FP1 + FP2
echo                       (N73, N93; N95, N95 8GB, N82, N81, 6120c, 5320; E52, E72, C5)
echo   CS16_E52.jar + .jad pure Java fallback (MIDP 2.0 / CLDC 1.1)
echo.
echo Native FP1 / early Symbian 9.1+9.2 requires S60 3rd FP1 SDK at %SDK_FP1%.
echo No Java wrapper is embedded in CS16_E52_UNIVERSAL.sisx.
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
  )
)

echo.
echo S60 3rd Edition FP1 / Symbian 9.1+9.2 native FP1 builds require:
echo   Nokia S60 3rd Edition FP1 SDK (S60_3rd_FP1), ARMv5 / GCCE
echo   installed at %SDK_FP1%
echo   Symbian product IDs: 0x101F7961 + 0x102032BE + 0x102752AE output
echo   FP1 itself: Symbian 9.1 MR + FP1; no FP2-only APIs/DLLs.
if not exist "%SDK_FP1%\epoc32\tools\makesis.exe" if not exist "%SDK_FP1%\Epoc32\tools\makesis.exe" (
  if exist "%~dp0sdk_url_fp1.txt" (
    for /f "usebackq delims=" %%U in ("%~dp0sdk_url_fp1.txt") do set "SDKURL_FP1=%%U"
    echo Downloading FP1 SDK from sdk_url_fp1.txt ...
    powershell -NoProfile -Command "$ProgressPreference='SilentlyContinue'; Invoke-WebRequest -UseBasicParsing -Uri '!SDKURL_FP1!' -OutFile '%~dp0sdk_download_fp1.zip'"
    if exist "%~dp0sdk_download_fp1.zip" (
      echo Extracting FP1 SDK...
      if not exist "C:\S60\devices" mkdir "C:\S60\devices"
      powershell -NoProfile -Command "Expand-Archive -LiteralPath '%~dp0sdk_download_fp1.zip' -DestinationPath 'C:\S60\devices' -Force"
      del "%~dp0sdk_download_fp1.zip" >nul 2>&1
    )
    if exist "%SDK_FP1%\epoc32\tools\makesis.exe" echo FP1 SDK installed automatically.
    if exist "%SDK_FP1%\Epoc32\tools\makesis.exe" echo FP1 SDK installed automatically.
  ) else (
    echo Optional licensed URL: put it in sdk_url_fp1.txt next to start.bat.
    echo Or copy/extract your FP1 SDK so that %SDK_FP1%\epoc32\tools\makesis.exe exists.
  )
) else (
  echo FP1 SDK found.
)

echo.
if not exist "%SDK%\epoc32\tools\makesis.exe" if not exist "%SDK%\Epoc32\tools\makesis.exe" echo FP2 SDK not found; [2] needs S60_3rd_FP2_SDK_v1.1.
echo Proprietary Nokia SDKs are not bundled. Automatic download needs a direct
echo URL from your own licensed copy in sdk_url.txt / sdk_url_fp1.txt.
pause
goto :menu
echo Required SDKs for v1.4 button-phone targets:
echo   S60 3rd FP2 SDK  - E52, E55, E72, E73, E5, N86, N85, N79, C5, X5
echo   S60 3rd FP1 SDK  - N95, N82, N81, E90, 6120, 5320
echo   S60 3rd SDK      - N93, N93i, N73
pause
goto :menu
