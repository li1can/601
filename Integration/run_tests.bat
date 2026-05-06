@echo off
call "E:\Business\VisualStudio\VisualStudio2022\VC\Auxiliary\Build\vcvarsall.bat" x64
set "PATH=E:\Business\VisualStudio\VisualStudio2022\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;E:\Business\VisualStudio\VisualStudio2022\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"

cd /d e:\Business\ProjectsCpp\601\Integration
echo Building WarSimulationExe...
cmake --build out/build/x64-DLL --target WarSimulationExe --config Release -j 8
if %ERRORLEVEL% NEQ 0 exit /b 1

copy /Y scenario.json out\build\x64-DLL\

cd out\build\x64-DLL
echo Running Simulation with New Data...
WarSimulationExe.exe
echo Done.
