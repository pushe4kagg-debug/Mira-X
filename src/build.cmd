@echo off
setlocal
cd /d "%~dp0"
rem Zig 0.14.1 (Windows x64) must be on PATH.
zig cc -target x86_64-windows-gnu -Oz -s -municode -Wl,--subsystem,windows -Wall -Wno-unused-parameter -fno-sanitize=all mira.c mira.rc -luser32 -lgdi32 -lcomdlg32 -lshell32 -ladvapi32 -ldwmapi -lversion -lbcrypt -o MiraX.exe
if errorlevel 1 exit /b 1
echo MiraX.exe built successfully.
