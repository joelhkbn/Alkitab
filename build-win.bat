@echo off
setlocal
cd /d "%~dp0"
set "TARGET=%~1"
if not defined TARGET set "TARGET=x64"
if /i "%TARGET%"=="x86" (
  set "VCARCH=amd64_x86"
  set "OUT=build-x86"
) else if /i "%TARGET%"=="x64" (
  set "VCARCH=amd64"
  set "OUT=build"
) else (
  echo Gunakan build-win.bat x64 atau build-win.bat x86.
  exit /b 2
)
for /f "usebackq delims=" %%I in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%I"
if not defined VSROOT (
  echo C++ Build Tools Visual Studio tidak ditemukan.
  exit /b 1
)
call "%VSROOT%\VC\Auxiliary\Build\vcvarsall.bat" %VCARCH% >nul
if errorlevel 1 exit /b 1
if not exist "%OUT%" mkdir "%OUT%"
pushd src
rc /nologo /fo "..\%OUT%\app.res" app.rc
if errorlevel 1 (
  popd
  exit /b 1
)
popd
cl /nologo /W4 /EHsc /O2 /MT /utf-8 /std:c++17 /DUNICODE /D_UNICODE /c /Fo"%OUT%\verse_card_render.obj" "src\verse_card_render.cpp"
if errorlevel 1 exit /b 1
cl /nologo /W4 /EHsc /O2 /MT /utf-8 /std:c++17 /DUNICODE /D_UNICODE /Fo"%OUT%\main.obj" /Fe"%OUT%\Alkitab-Klasik.exe" "src\main.cpp" "%OUT%\verse_card_render.obj" "%OUT%\app.res" /link /MANIFEST:NO /SUBSYSTEM:WINDOWS user32.lib gdi32.lib comctl32.lib shell32.lib comdlg32.lib ole32.lib shlwapi.lib advapi32.lib uxtheme.lib gdiplus.lib
if errorlevel 1 exit /b 1
if not exist "%OUT%\data" mkdir "%OUT%\data"
if not exist "data\sample.tsv" (
  echo Data demo tidak ditemukan: data\sample.tsv.
  exit /b 1
)
call :checkPair crossrefs.tsv CROSSREFS-NOTICE.txt
if errorlevel 1 exit /b 1
call :checkPair ayt-headings.tsv AYT-HEADINGS-NOTICE.txt
if errorlevel 1 exit /b 1
for %%F in (data\*.tsv data\*.txt data\*.md data\*.html) do if exist "%%F" (
  copy /y "%%F" "%OUT%\data\" >nul
  if errorlevel 1 exit /b 1
)
call :clearStalePair crossrefs.tsv CROSSREFS-NOTICE.txt
if errorlevel 1 exit /b 1
call :clearStalePair ayt-headings.tsv AYT-HEADINGS-NOTICE.txt
if errorlevel 1 exit /b 1
set "atlasArt="
if exist "art\atlas-context\manifest.tsv" set "atlasArt=1"
if exist "art\atlas-context\gallery.tsv" set "atlasArt=1"
if defined atlasArt (
  if not exist "%OUT%\data\atlas-context" mkdir "%OUT%\data\atlas-context"
  if not exist "%OUT%\data\atlas-context" exit /b 1
  copy /y "art\atlas-context\*.jpg" "%OUT%\data\atlas-context\" >nul
  if errorlevel 1 exit /b 1
  for %%M in (manifest.tsv gallery.tsv) do if exist "art\atlas-context\%%M" (
    copy /y "art\atlas-context\%%M" "%OUT%\data\atlas-context\%%M" >nul
    if errorlevel 1 exit /b 1
  )
)
if exist "art\parables\manifest.tsv" (
  if not exist "%OUT%\data\parables" mkdir "%OUT%\data\parables"
  if not exist "%OUT%\data\parables" exit /b 1
  copy /y "art\parables\*.jpg" "%OUT%\data\parables\" >nul
  if errorlevel 1 exit /b 1
  copy /y "art\parables\manifest.tsv" "%OUT%\data\parables\manifest.tsv" >nul
  if errorlevel 1 exit /b 1
)
copy /y BACA-DULU.txt %OUT%\ >nul
echo Build selesai [%TARGET%]: %OUT%\Alkitab-Klasik.exe
exit /b 0

:checkPair
if exist "data\%~1" if not exist "data\%~2" (
  echo Data dan catatan sumber harus lengkap: %~1, %~2.
  exit /b 1
)
if exist "data\%~2" if not exist "data\%~1" (
  echo Data dan catatan sumber harus lengkap: %~1, %~2.
  exit /b 1
)
exit /b 0

:clearStalePair
if exist "data\%~1" exit /b 0
rem Keep an earlier staged pair out of a fresh build with no optional data.
if exist "%OUT%\data\%~1" del /q "%OUT%\data\%~1"
if exist "%OUT%\data\%~2" del /q "%OUT%\data\%~2"
if exist "%OUT%\data\%~1" exit /b 1
if exist "%OUT%\data\%~2" exit /b 1
exit /b 0
