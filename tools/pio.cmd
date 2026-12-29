@echo off
rem Runs PlatformIO on the VaLas1.0 checkout. Used by the build and flash scripts.
setlocal
set "PIO=%USERPROFILE%\.platformio\penv\Scripts\pio.exe"
if not exist "%PIO%" set "PIO=pio"
cd /d "%~dp0..\VaLas1.0" || exit /b 1
"%PIO%" %*
