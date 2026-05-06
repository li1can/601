@echo off
REM ============================================================
REM  WarSimulation DLL 构建脚本
REM  使用 MSVC x64 + vcpkg 静态链接构建单一 DLL
REM ============================================================

echo ========================================
echo  WarSimulation DLL Build Script
echo ========================================

REM 初始化 MSVC 编译环境
call "E:\Business\VisualStudio\VisualStudio2022\VC\Auxiliary\Build\vcvarsall.bat" x64

REM 添加 CMake 和 Ninja 到 PATH
set PATH=E:\Business\VisualStudio\VisualStudio2022\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;E:\Business\VisualStudio\VisualStudio2022\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%

REM 清理旧构建
if exist "out\build\x64-DLL" rmdir /s /q "out\build\x64-DLL"

echo.
echo [1/3] CMake Configure...
cmake -S . -B out/build/x64-DLL ^
    -G Ninja ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_TOOLCHAIN_FILE="E:/Business/cppEnv/vcpkg/scripts/buildsystems/vcpkg.cmake" ^
    -DVCPKG_TARGET_TRIPLET=x64-windows-static ^
    -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configuration failed!
    pause
    exit /b 1
)

echo.
echo [2/3] Building DLL...
cmake --build out/build/x64-DLL --target WarSimulation --config Release

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    pause
    exit /b 1
)

echo.
echo [3/3] Verifying exports...
dumpbin /exports out\build\x64-DLL\WarSimulation.dll

echo.
echo ========================================
echo  Build Complete!
echo  Output: out\build\x64-DLL\WarSimulation.dll
echo  Also copied to: ..\output\WarSimulation.dll
echo ========================================
pause
