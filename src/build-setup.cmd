@echo off
setlocal
cd /d "%~dp0"
rem Zig 0.14.1 and NSIS 3.13 (makensis.exe) must be on PATH.
call build.cmd
if errorlevel 1 exit /b 1
makensis.exe /INPUTCHARSET UTF8 setup.nsi
if errorlevel 1 exit /b 1
echo MiraX-Setup.exe built successfully.
