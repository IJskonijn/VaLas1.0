@echo off
rem Asks for a port, then builds and flashes the gear lever simulator and opens the serial monitor.
call "%~dp0tools\flash.cmd" "GEAR LEVER SIMULATOR" CanBus_GearLeverSimulatorTest
pause
