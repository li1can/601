@echo off
call "E:\Business\VisualStudio\VisualStudio2022\VC\Auxiliary\Build\vcvarsall.bat" x64
set "PATH=E:\Business\VisualStudio\VisualStudio2022\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;E:\Business\VisualStudio\VisualStudio2022\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"

echo [1/3] Building WarSimulationExe...
cmake --build out/build/x64-DLL --target WarSimulationExe --config Release -j 8
if %ERRORLEVEL% NEQ 0 exit /b 1

echo [2/3] Copying scenario.json...
copy /Y ..\scenario.json out\build\x64-DLL\

echo [3/3] Running Simulation with New Data...
cd out\build\x64-DLL
WarSimulationExe.exe
pause
