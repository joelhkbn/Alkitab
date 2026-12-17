@echo off
setlocal
cd /d "%~dp0.."
if not exist build mkdir build
for /f "usebackq delims=" %%I in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%I"
if not defined VSROOT exit /b 1
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /permissive- /utf-8 /W4 /WX /EHsc /I"src" /Fo"build\reader_tests.obj" /Fe"build\reader_tests.exe" "tests\reader_tests.cpp"
if errorlevel 1 exit /b 1
build\reader_tests.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /permissive- /utf-8 /W4 /WX /EHsc /I"src" /Fo"build\clipboard_format_tests.obj" /Fe"build\clipboard_format_tests.exe" "tests\clipboard_format_tests.cpp"
if errorlevel 1 exit /b 1
build\clipboard_format_tests.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /permissive- /utf-8 /W4 /WX /EHsc /I"src" /Fo"build\reader_shortcuts_tests.obj" /Fe"build\reader_shortcuts_tests.exe" "tests\reader_shortcuts_tests.cpp"
if errorlevel 1 exit /b 1
build\reader_shortcuts_tests.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /permissive- /utf-8 /W4 /WX /EHsc /I"src" /Fo"build\compact-results-tests.obj" /Fe"build\compact-results-tests.exe" "tests\compact-results-tests.cpp"
if errorlevel 1 exit /b 1
build\compact-results-tests.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /permissive- /utf-8 /W4 /WX /EHsc /I"src" /Fo"build\atlas-model-tests.obj" /Fe"build\atlas-model-tests.exe" "tests\atlas-model-tests.cpp"
if errorlevel 1 exit /b 1
build\atlas-model-tests.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /permissive- /utf-8 /W4 /WX /EHsc /I"src" /Fo"build\atlas-raster-tests.obj" /Fe"build\atlas-raster-tests.exe" "tests\atlas-raster-tests.cpp" /link gdiplus.lib ole32.lib advapi32.lib
if errorlevel 1 exit /b 1
build\atlas-raster-tests.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /permissive- /utf-8 /W4 /WX /EHsc /I"src" /Fo"build\parables-model-tests.obj" /Fe"build\parables-model-tests.exe" "tests\parables-model-tests.cpp"
if errorlevel 1 exit /b 1
build\parables-model-tests.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /permissive- /utf-8 /W4 /WX /EHsc /I"src" /Fo"build\bible-study-tests.obj" /Fe"build\bible-study-tests.exe" "tests\bible-study-tests.cpp"
if errorlevel 1 exit /b 1
build\bible-study-tests.exe
exit /b %ERRORLEVEL%
