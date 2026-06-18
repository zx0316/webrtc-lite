@echo off
REM Windows 构建脚本
REM 使用 MSVC 和 CMake 构建 webrtc-lite

setlocal enabledelayedexpansion

set SCRIPT_DIR=%~dp0
set PROJECT_ROOT=%SCRIPT_DIR%..

REM 配置参数
set BUILD_TYPE=%~1
if "%BUILD_TYPE%"=="" set BUILD_TYPE=Release
set GENERATOR=%~2
if "%GENERATOR%"=="" set GENERATOR="Visual Studio 17 2022"

echo ==========================================
echo   Building webrtc-lite for Windows
echo ==========================================
echo Build Type:   %BUILD_TYPE%
echo Generator:    %GENERATOR%
echo.

REM 创建构建目录
set BUILD_DIR=%PROJECT_ROOT%\build\windows
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
cd /d "%BUILD_DIR%"

REM CMake 配置
cmake "%PROJECT_ROOT%" ^
    -G %GENERATOR% ^
    -A x64 ^
    -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
    -DBUILD_TESTS=OFF

if errorlevel 1 (
    echo Error: CMake configuration failed
    exit /b 1
)

REM 构建
cmake --build . --config %BUILD_TYPE% -- /m

if errorlevel 1 (
    echo Error: Build failed
    exit /b 1
)

echo.
echo ==========================================
echo   Build completed successfully!
echo   Output: %BUILD_DIR%\lib\
echo ==========================================

REM 复制输出到统一目录
set OUTPUT_DIR=%PROJECT_ROOT%\output\windows\x64
if not exist "%OUTPUT_DIR%\lib" mkdir "%OUTPUT_DIR%\lib"
copy /Y "%BUILD_DIR%\lib\Release\*.lib" "%OUTPUT_DIR%\" >nul 2>&1
xcopy /E /I /Q "%PROJECT_ROOT%\include" "%OUTPUT_DIR%\include" >nul 2>&1

echo Output copied to: %OUTPUT_DIR%

endlocal
