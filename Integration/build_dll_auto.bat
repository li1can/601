@echo off
echo ========================================
echo  WarSimulation DLL Auto Build Script
echo ========================================

call "E:\Business\VisualStudio\VisualStudio2022\VC\Auxiliary\Build\vcvarsall.bat" x64

set PATH=E:\Business\VisualStudio\VisualStudio2022\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;E:\Business\VisualStudio\VisualStudio2022\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%

if exist "out\build\x64-DLL" rmdir /s /q "out\build\x64-DLL"

echo.
echo [1/3] CMake Configure...
cmake -S . -B out/build/x64-DLL -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="E:/Business/cppEnv/vcpkg/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-static -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configuration failed!
    exit /b 1
)

echo.
echo [2/3] Building DLL...
cmake --build out/build/x64-DLL --target WarSimulation --config Release

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    exit /b 1
)

echo.
echo [3/3] Verifying exports...
dumpbin /exports out\build\x64-DLL\WarSimulation.dll

echo.
echo [4/4] Copying to output folder...
if not exist "..\output" mkdir "..\output"
copy /Y out\build\x64-DLL\WarSimulation.dll "..\output\WarSimulation.dll"

echo ========================================
echo  Build Complete!
echo ========================================
