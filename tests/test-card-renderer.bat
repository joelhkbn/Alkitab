@echo off
setlocal
cd /d "%~dp0.."
if not exist build mkdir build
for /f "usebackq delims=" %%I in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%I"
if not defined VSROOT exit /b 1
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /permissive- /utf-8 /W4 /WX /EHsc /I"src" /c /Fo"build\verse-card-render-tests.obj" "tests\verse-card-render-tests.cpp"
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /permissive- /utf-8 /W4 /WX /EHsc /I"src" /c /Fo"build\verse-card-render-qa.obj" "src\verse_card_render.cpp"
if errorlevel 1 exit /b 1
link /nologo /OUT:"build\verse-card-render-tests.exe" "build\verse-card-render-tests.obj" "build\verse-card-render-qa.obj" gdiplus.lib user32.lib gdi32.lib ole32.lib
if errorlevel 1 exit /b 1
"build\verse-card-render-tests.exe"
exit /b %ERRORLEVEL%
