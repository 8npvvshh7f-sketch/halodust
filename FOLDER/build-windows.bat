@echo off
REM Needs: Visual Studio 2022 (Desktop C++ workload), CMake, Git. Run from "x64 Native Tools Command Prompt".
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build build --config Release --target Halodust_VST3 Halodust_Standalone --parallel || exit /b 1
echo.
echo Done. Copy build\Halodust_artefacts\Release\VST3\Halodust.vst3 to C:\Program Files\Common Files\VST3\
