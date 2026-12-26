"""Run after check.py on the same board. This checks LCD content in RAM, not the physical pixels."""
from pathlib import Path
import re
import sys
import time
import serial

def check(data):
    result=re.search(rb'LCD 160x160 \| (\d+) frames \| 5 lines\r\n((?:[^\r\n]+\r\n){5})> ',data)
    if not result or int(result[1])<35:
        raise ValueError('LCD report missing, too few frames or incorrect dimensions')
    expected=[b'sunshine. One',b'day, she went',b'to the park',b'with her',b'mommy.']
    if result[2].splitlines()!=expected:
        raise ValueError('LCD line mismatch')

if __name__=='__main__':
    if len(sys.argv) != 2:
        sys.exit(f"Usage: python {sys.argv[0]} PORT")
    Path("evidence").mkdir(exist_ok=True)
    with serial.Serial(sys.argv[1],115200,timeout=.25,write_timeout=2) as usb:
        time.sleep(.5)
        usb.reset_input_buffer()
        usb.write(b':screen\r')
        data=usb.read_until(b'\r\n> ',512)
    print(data.decode(errors='replace'))
    Path('evidence/screen.txt').write_bytes(data)
    check(data)
    try:
        check(data.replace(b'mommy.',b'broken.'))
    except ValueError as exc:
        print('Rejected known bad output:',exc)
    else:
        raise RuntimeError('failed to detect wrong screen text')
