@echo off
rem Usage: flash.cmd "program name" project-dir. Used by flash-controller.cmd and flash-simulator.cmd.
setlocal
echo This writes the %~1 to an ESP32, replacing what is on it.
echo.
echo Connected serial ports:
call "%~dp0pio.cmd" device list
set "PORT="
set /p "PORT=Port of the board to flash, such as COM5 (Enter cancels): "
if not defined PORT echo Cancelled, nothing was flashed.& exit /b 1
"%USERPROFILE%\.platformio\penv\Scripts\python.exe" "%~dp0check_port.py" "%PORT%" || exit /b 1
call "%~dp0pio.cmd" run -d "%~2" -t upload -t monitor --upload-port "%PORT%" --monitor-port "%PORT%"
