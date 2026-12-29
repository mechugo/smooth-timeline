@echo off
rem Builds the DLL and the program into the "dist" folder.
rem Needs Visual Studio 2022 or its Build Tools with "Desktop development with C++".
setlocal
set VCV=
for %%r in ("%ProgramFiles%" "%ProgramFiles(x86)%") do for %%e in (Community Professional Enterprise BuildTools) do if exist "%%~r\Microsoft Visual Studio\2022\%%e\VC\Auxiliary\Build\vcvars64.bat" set "VCV=%%~r\Microsoft Visual Studio\2022\%%e\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCV echo Visual Studio 2022 C++ tools not found. & exit /b 2
call "%VCV%" >nul 2>nul
cd /d "%~dp0src"
if not exist ..\dist mkdir ..\dist
if not exist ..\obj mkdir ..\obj
set OPT=/nologo /utf-8 /W3 /O2 /MT /D_CRT_SECURE_NO_WARNINGS /Fo..\obj\
cl %OPT% /EHa- /LD main.cpp smooth.cpp user32.lib /link /OUT:..\dist\timeline_tweaks.dll /IMPLIB:..\obj\engine.lib || exit /b 1
cd ..\app
rc /nologo /fo ..\obj\app.res app.rc || exit /b 1
cl %OPT% /EHsc %EXTRA% window.cpp ..\obj\app.res /link /SUBSYSTEM:WINDOWS /MANIFEST:NO /DEPENDENTLOADFLAG:0x800 "/OUT:..\dist\Timeline Tweaks.exe" || exit /b 1
copy /y webview2\WebView2Loader.dll ..\dist\ >nul
if not exist ..\dist\settings.ini copy /y ..\settings.ini ..\dist\ >nul
echo Built into dist
