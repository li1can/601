@echo off
call "E:\Business\VisualStudio\VisualStudio2022\VC\Auxiliary\Build\vcvars64.bat"
cd /d "e:\Business\ProjectsCpp\601\Integration\out\build\x64-Test"
"E:\Business\VisualStudio\VisualStudio2022\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" --build . --config Release 2>&1
echo EXIT_CODE=%ERRORLEVEL%
