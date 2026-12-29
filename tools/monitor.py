"""Opens the serial monitor on the first free, most likely ESP32 port. Used by monitor.cmd.

Ports aren't probed first, because opening a port can restart the ESP32. The monitor simply tries
each candidate: a port that another monitor holds is refused by Windows without touching the board.
"""
import os
import subprocess
import sys
from pathlib import Path

from serial.tools.list_ports import comports

PROJECT = Path(__file__).resolve().parent.parent / "VaLas1.0"

# USB vendor IDs of Espressif and of the serial adapters used on ESP32 boards, most likely first.
KNOWN_VENDORS = [
    0x10C4,  # Silicon Labs CP210x
    0x1A86,  # WCH CH340 / CH9102
    0x303A,  # Espressif built-in USB
    0x0403,  # FTDI
]


def candidates():
    """USB serial ports, likely ESP32 adapters first. Bluetooth and built-in ports have no USB ID."""

    def rank(port):
        known = port.vid in KNOWN_VENDORS
        number = "".join(c for c in port.device if c.isdigit())
        return (KNOWN_VENDORS.index(port.vid) if known else len(KNOWN_VENDORS), int(number or 0))

    return sorted((p for p in comports() if p.vid is not None), key=rank)


def run_monitor(command):
    """Runs the monitor. Returns its exit code and, if the port didn't open, PlatformIO's error text."""
    error = b""
    with subprocess.Popen(command, cwd=PROJECT, stderr=subprocess.PIPE) as process:
        while chunk := os.read(process.stderr.fileno(), 4096):
            if b"could not open port" in chunk:
                error += chunk
            else:
                sys.stderr.buffer.write(chunk)
                sys.stderr.buffer.flush()
    return process.returncode, error.decode(errors="replace").strip()


def main():
    args = sys.argv[1:]
    if args not in ([], ["--no-reset"]):
        print("Usage: monitor.cmd [--no-reset]")
        return 2
    lines_off = ["--dtr", "0", "--rts", "0"] if args else []

    ports = candidates()
    if not ports:
        print("No ESP32 found: there is no USB serial port. Check the cable and the driver.")
        return 1
    if args:
        print("Auto reset is off. To see the boot messages, press the reset button on the board.")

    for port in ports:
        print(f"\nOpening {port.device} ({port.description})", flush=True)
        command = [sys.executable, "-m", "platformio", "device", "monitor", "-p", port.device]
        code, error = run_monitor(command + lines_off)
        # PlatformIO returns 1 only if the port never opened. Once connected, it reconnects by itself.
        if code != 1:
            return code
        if "PermissionError" in error:
            print(f"{port.device} is already open in another window.")
        else:
            print(f"Couldn't open {port.device}. {error}")

    print("\nNo free ESP32 port left. Tried: " + ", ".join(p.device for p in ports))
    return 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        sys.exit(0)
