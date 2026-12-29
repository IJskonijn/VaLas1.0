@echo off
rem Opens the serial monitor on the most likely ESP32 port that is free. Ctrl+C stops it.
rem Run it again in a second window to monitor a second ESP32.
rem Usage: monitor.cmd [--no-reset]
rem --no-reset keeps the DTR and RTS lines inactive, so opening the port shouldn't restart the ESP32.
"%USERPROFILE%\.platformio\penv\Scripts\python.exe" "%~dp0tools\monitor.py" %*
pause
