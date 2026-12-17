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
if not exist "data\sample.tsv" (
  echo Data demo tidak ditemukan: data\sample.tsv.
  exit /b 1
)
if exist "data\crossrefs.tsv" if not exist "data\CROSSREFS-NOTICE.txt" (
  echo Data rujukan silang tanpa catatan sumber. Siapkan kedua file sebelum build.
  exit /b 1
)
if exist "data\CROSSREFS-NOTICE.txt" if not exist "data\crossrefs.tsv" (
  echo Catatan rujukan silang tanpa data. Siapkan kedua file sebelum build.
  exit /b 1
)
for %%F in (data\*.tsv data\*.txt data\*.md data\*.html) do if exist "%%F" if /I not "%%~nxF"=="crossrefs.tsv" if /I not "%%~nxF"=="CROSSREFS-NOTICE.txt" (
  copy /y "%%F" "build\data\" >nul
  if errorlevel 1 exit /b 1
)
if exist "data\crossrefs.tsv" (
  copy /y "data\crossrefs.tsv" "build\data\" >nul
  if errorlevel 1 exit /b 1
  copy /y "data\CROSSREFS-NOTICE.txt" "build\data\" >nul
  if errorlevel 1 exit /b 1
) else (
  rem Keep an earlier staged pair out of a fresh build with no optional data.
  if exist "build\data\crossrefs.tsv" del /q "build\data\crossrefs.tsv"
  if exist "build\data\CROSSREFS-NOTICE.txt" del /q "build\data\CROSSREFS-NOTICE.txt"
  if exist "build\data\crossrefs.tsv" exit /b 1
  if exist "build\data\CROSSREFS-NOTICE.txt" exit /b 1
)
copy /y BACA-DULU.txt build\ >nul
echo Build selesai: build\Alkitab-Klasik.exe
