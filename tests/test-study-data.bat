@echo off
setlocal
cd /d "%~dp0.."
if not exist build mkdir build
for /f "usebackq delims=" %%I in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%I"
if not defined VSROOT exit /b 1
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
for %%T in (verse-notes-tests verse-lists-tests edition-compare-tests bulk-references-tests cross-refs-tests pericope-headings-tests verse-card-model-tests) do (
 cl /nologo /std:c++17 /permissive- /utf-8 /W4 /WX /EHsc /I"src" /Fo"build\%%T.obj" /Fe"build\%%T.exe" "tests\%%T.cpp" ole32.lib
 if errorlevel 1 exit /b 1
 if "%%T"=="edition-compare-tests" ( "build\%%T.exe" --with-corpus ) else if "%%T"=="cross-refs-tests" ( if exist "data\crossrefs.tsv" ( "build\%%T.exe" "data\crossrefs.tsv" ) else ( "build\%%T.exe" ) ) else if "%%T"=="pericope-headings-tests" ( if exist "data\ayt-headings.tsv" ( "build\%%T.exe" "data\ayt-headings.tsv" ) else ( "build\%%T.exe" ) ) else ( "build\%%T.exe" )
 if errorlevel 1 exit /b 1
)
exit /b 0
