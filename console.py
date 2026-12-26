"""Interactive terminal for the board. The firmware echoes input."""
import argparse
import os
import select
import sys
import termios
import tty

import serial

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('port')
parser.add_argument('--english',action='store_true',help='show English controls')
args = parser.parse_args()
port = args.port
try:
    usb = serial.Serial(port, 115200, exclusive=True, write_timeout=2)
except serial.SerialException as exc:
    sys.exit(f"Cannot open {port}. Check the cable and close other serial monitors.\n{exc}")

with usb:
    if args.english:
        print(f"Connected to {port}   •   ESP32-C3   •   Mechatronics")
        print("Type :topics or ask a question such as What is an encoder?")
        print("Use :repeat to show the answer again. Ctrl+C exits.", flush=True)
    else:
        print(f"Connected to {port}   •   ESP32-C3   •   Mecatronică")
        print("Scrie :teme sau pune o întrebare. De exemplu, «Ce este un encoder?»")
        print("Tastează :repeta pentru reafișare. Ctrl+C închide terminalul.", flush=True)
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
