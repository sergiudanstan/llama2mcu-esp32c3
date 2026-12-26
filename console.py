"""Interactive terminal for the board. The firmware echoes input."""
import os
import select
import sys
import termios
import tty

import serial

if len(sys.argv) != 2:
    sys.exit(f"Usage: python {sys.argv[0]} PORT")
port = sys.argv[1]
try:
    usb = serial.Serial(port, 115200, exclusive=True, write_timeout=2)
except serial.SerialException as exc:
    sys.exit(f"Cannot open {port}. Check the cable and close other serial monitors.\n{exc}")

with usb:
    print(f"Connected to {port}   •   ESP32-C3   •   TinyStories 2.8M")
    print("Press Enter for a story or type a short English opening and press Enter.")
    print("Esc stops a story. :test benchmarks the board. Ctrl+C exits.", flush=True)
    old = termios.tcgetattr(0)
    try:
        tty.setraw(0)
        while True:
            ready, _, _ = select.select([0, usb], [], [])
            if usb in ready:
                os.write(1, usb.read(max(usb.in_waiting, 1)))
            if 0 in ready:
                data = os.read(0, 256)
                if not data or b'\x03' in data:
                    break
                usb.write(data)
    except serial.SerialException:
        print("\r\nUSB disconnected.")
    finally:
        termios.tcsetattr(0, termios.TCSADRAIN, old)
        print()
