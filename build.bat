@echo off
title LingYiLO Build
setlocal

echo.
echo ============================================
echo   LingYiLO Win7 Package Build
echo ============================================
echo.

set "QT_DIR=C:\Qt\5.15.2\mingw81_32"
set "MINGW_DIR=C:\Qt\Tools\mingw810_32"

pushd %~dp0
set "SCRIPT_DIR=%CD%"
popd

set "BUILD_TEMP=%TEMP%\ly-lo-build"
set "OUTPUT_DIR=%SCRIPT_DIR%\LingYiLO-Win7"
set "PATH=%QT_DIR%\bin;%MINGW_DIR%\bin;%PATH%"

echo [1/5] Check Qt toolchain...
if not exist "%QT_DIR%\bin\qmake.exe" (
    echo [ERROR] qmake not found: %QT_DIR%\bin\qmake.exe
    pause
    exit /b 1
)
if not exist "%QT_DIR%\bin\windeployqt.exe" (
    echo [ERROR] windeployqt not found: %QT_DIR%\bin\windeployqt.exe
    pause
    exit /b 1
)
if not exist "%MINGW_DIR%\bin\mingw32-make.exe" (
    echo [ERROR] mingw32-make not found: %MINGW_DIR%\bin\mingw32-make.exe
    pause
    exit /b 1
)
echo [OK] Qt toolchain ready
echo.

echo [2/5] Prepare temp workspace...
if exist "%BUILD_TEMP%" rmdir /s /q "%BUILD_TEMP%" >nul 2>&1
mkdir "%BUILD_TEMP%" 2>nul
xcopy /E /I /Y /Q "%SCRIPT_DIR%\src"       "%BUILD_TEMP%\src"       >nul
xcopy /E /I /Y /Q "%SCRIPT_DIR%\resources" "%BUILD_TEMP%\resources" >nul
copy  /Y     "%SCRIPT_DIR%\LingYiLO.pro"   "%BUILD_TEMP%"           >nul
echo [OK] Temp workspace ready
echo.

cd /d "%BUILD_TEMP%"

echo [3/5] Run qmake...
call "%QT_DIR%\bin\qmake.exe" LingYiLO.pro -spec win32-g++ CONFIG+=release CONFIG-=debug
if errorlevel 1 (
    echo [ERROR] qmake failed
    pause
    exit /b 1
)
echo [OK] qmake finished
echo.

echo [4/5] Build release...
call "%MINGW_DIR%\bin\mingw32-make.exe" -j4
if errorlevel 1 (
    echo [ERROR] build failed
    pause
    exit /b 1
)
echo [OK] build finished
echo.

echo [5/5] Deploy runtime...
if exist "%OUTPUT_DIR%" rmdir /s /q "%OUTPUT_DIR%" >nul 2>&1
mkdir "%OUTPUT_DIR%" 2>nul

if exist "release\LingYiLO.exe" (
    copy /Y "release\LingYiLO.exe" "%OUTPUT_DIR%\LingYiLO.exe" >nul
) else if exist "LingYiLO.exe" (
    copy /Y "LingYiLO.exe" "%OUTPUT_DIR%\LingYiLO.exe" >nul
) else if exist "debug\LingYiLO.exe" (
    copy /Y "debug\LingYiLO.exe" "%OUTPUT_DIR%\LingYiLO.exe" >nul
) else (
    echo [ERROR] LingYiLO.exe not found
    pause
    exit /b 1
)

call "%QT_DIR%\bin\windeployqt.exe" --dir "%OUTPUT_DIR%" --no-translations --compiler-runtime "%OUTPUT_DIR%\LingYiLO.exe"
if errorlevel 1 (
    echo [ERROR] windeployqt failed
    pause
    exit /b 1
)

if exist "%SCRIPT_DIR%\templates" (
    xcopy /E /I /Y /Q "%SCRIPT_DIR%\templates" "%OUTPUT_DIR%\templates" >nul
)

cd /d "%SCRIPT_DIR%"
rmdir /s /q "%BUILD_TEMP%" >nul 2>&1

echo.
echo ============================================
echo   Package ready
echo   %OUTPUT_DIR%\LingYiLO.exe
echo ============================================
echo.
pause
