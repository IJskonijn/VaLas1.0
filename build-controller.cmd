@echo off
rem Builds the gearbox controller. Doesn't touch any ESP32.
call "%~dp0tools\pio.cmd" run
pause
