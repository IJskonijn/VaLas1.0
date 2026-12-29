@echo off
rem Builds the gear lever simulator. Doesn't touch any ESP32.
call "%~dp0tools\pio.cmd" run -d CanBus_GearLeverSimulatorTest
pause
