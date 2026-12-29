@echo off
rem Asks for a port, then builds and flashes the gearbox controller and opens the serial monitor.
call "%~dp0tools\flash.cmd" "GEARBOX CONTROLLER" .
pause
