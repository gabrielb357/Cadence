@echo off
setlocal
if exist "%~dp0..\..\..\Nexus\AddonConfig.json" (echo Copy source to a scratch folder before building. & exit /b 1)
cd /d "%~dp0"
if not defined VSCMD_VER call "D:\Visual Studio\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
set opts=/nologo /std:c++20 /EHsc /MT /O2 /utf-8 /DNOMINMAX /Ivendor /Ivendor\imgui
if not exist gui.lib (
cl %opts% /MP /c vendor\imgui\imgui*.cpp || exit /b 1
lib /nologo /out:gui.lib imgui*.obj || exit /b 1
)
if "%1"=="ui" exit /b 0
cl %opts% /LD Cadence.cpp gui.lib /Fe:Cadence.dll || exit /b 1
cl %opts% Test.cpp gui.lib /Fe:Test.exe || exit /b 1
Test.exe || exit /b 1
cl %opts% FeatureTest.cpp gui.lib /Fe:FeatureTest.exe || exit /b 1
FeatureTest.exe


