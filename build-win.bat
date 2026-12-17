@echo off
setlocal
cd /d "%~dp0"
for /f "usebackq delims=" %%I in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%I"
if not defined VSROOT (
  echo C++ Build Tools Visual Studio tidak ditemukan.
  exit /b 1
)
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
if not exist build mkdir build
pushd src
rc /nologo /fo "..\build\app.res" app.rc
if errorlevel 1 (
  popd
  exit /b 1
)
popd
cl /nologo /W4 /EHsc /O2 /MT /utf-8 /std:c++17 /DUNICODE /D_UNICODE /Fo"build\main.obj" /Fe"build\Alkitab-Klasik.exe" "src\main.cpp" "build\app.res" /link /MANIFEST:NO /SUBSYSTEM:WINDOWS user32.lib gdi32.lib comctl32.lib shell32.lib comdlg32.lib ole32.lib shlwapi.lib advapi32.lib uxtheme.lib
if errorlevel 1 exit /b 1
if not exist build\data mkdir build\data
copy /y data\*.tsv build\data\ >nul
if errorlevel 1 exit /b 1
for %%F in (data\*.txt data\*.md data\*.html) do if exist "%%F" copy /y "%%F" "build\data\" >nul
copy /y BACA-DULU.txt build\ >nul
echo Build selesai: build\Alkitab-Klasik.exe
