@echo off
rem Lyserginum build (Release): VST3 plugin, standalone app and the test program.
rem   build.cmd              builds everything
rem   build.cmd LyserginumTest   builds one target only (quick, while looking for a fault)
rem JUCE tools crash on non-ASCII paths: the project is mapped to the letter W:, Code\Libraries (JUCE) to V:,
rem shared by all the plugins and left mapped.
rem Code\Libraries is found two folders up; run from another drive letter, set OVK_LIBS to it first (build.ps1 does).
setlocal
set "VSDIR=C:\Program Files\Microsoft Visual Studio\18\Insiders"
set "CMAKE=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
set "DRIVE=W:"
set "LIBDRIVE=V:"
set "TARGET="
if not "%~1"=="" set "TARGET=--target %~1"

if exist "%LIBDRIVE%\JUCE\CMakeLists.txt" goto libs_ready
if not defined OVK_LIBS set "OVK_LIBS=%~dp0..\..\Libraries"
for %%i in ("%OVK_LIBS%") do set "OVK_LIBS=%%~fi"
if not exist "%OVK_LIBS%\JUCE\CMakeLists.txt" (
    echo Code\Libraries\JUCE not found: run build.ps1, or set OVK_LIBS to Code\Libraries
    exit /b 1
)
subst %LIBDRIVE% "%OVK_LIBS%"
if exist "%LIBDRIVE%\JUCE\CMakeLists.txt" goto libs_ready
echo Cannot map drive %LIBDRIVE%
exit /b 1
:libs_ready

if exist "%DRIVE%\" (
    echo Drive %DRIVE% is taken: another build of Lyserginum is running. Wait for it and start again.
    exit /b 1
)
subst %DRIVE% "%~dp0."
if errorlevel 1 (
    echo Cannot map drive %DRIVE%
    exit /b 1
)

pushd %DRIVE%\
"%CMAKE%" -S . -B build -G "Visual Studio 18 2026" -A x64 -DOVK_LIBRARIES=%LIBDRIVE%/
if errorlevel 1 goto fail
"%CMAKE%" --build build --config Release --parallel 2 %TARGET% -- /nologo /v:minimal
if errorlevel 1 goto fail

popd
subst %DRIVE% /d
echo Done: build\Lyserginum_artefacts\Release\VST3, Standalone and build\LyserginumTest_artefacts\Release
exit /b 0

:fail
popd
subst %DRIVE% /d
echo BUILD FAILED
exit /b 1
