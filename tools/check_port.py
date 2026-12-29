"""Checks that a port can be opened before flashing. Usage: check_port.py COM5. Used by flash.cmd."""
import sys

import serial

name = sys.argv[1]
port = serial.Serial()
port.port = name
port.dtr = port.rts = False
try:
    port.open()
except (serial.SerialException, ValueError) as error:
    if "PermissionError" in str(error):
        print(f"{name} is already open in another window. Close that monitor and try again.")
    elif "FileNotFoundError" in str(error):
        print(f"{name} doesn't exist. Check the port name and the cable.")
    else:
        print(f"Couldn't open {name}: {error}")
    sys.exit(1)
port.close()
