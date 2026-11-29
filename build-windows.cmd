@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
pushd src
windres -i snow.rc -o ..\build\snow-icon.o
if errorlevel 1 exit /b 1
popd
gcc -std=c11 -O2 -s -mwindows src\windows.c build\snow-icon.o -ladvapi32 -lshell32 -lgdi32 -luser32 -lm -o build\Snowdesk-Windows-x64.exe
exit /b %errorlevel%
