"""Compare the USB benchmark with a fresh host run. Save the raw transcript."""
from pathlib import Path
import re, subprocess, sys, time
import serial

def ids(data):
    hits = re.findall(rb'(?m)^IDs((?: [0-9]+)+)\r?$', data)
    if len(hits) != 1 or len(hits[0].split()) != 32:
        raise ValueError('expected one complete line with 32 IDs')
    return list(map(int,hits[0].split()))

def compare(host, board):
    a,b=ids(host),ids(board)
    if a != b:
        raise ValueError(f'host and board differ at token {next(i+1 for i,(x,y) in enumerate(zip(a,b)) if x!=y)}')
    if host.splitlines()[0] not in board:
        raise ValueError('decoded text differs')

def test(port):
    host=subprocess.check_output(['./build/reference'])
    Path('evidence/reference.txt').write_bytes(host)
    with serial.Serial(port, 115200, timeout=.2, write_timeout=2) as usb:
        time.sleep(.5)
        usb.reset_input_buffer()
        usb.write(b':help\r')
        time.sleep(.4)
        header=usb.read(usb.in_waiting)
        print(header.decode(errors='replace'),flush=True)
        if b'llama2mcu | ESP32-C3' not in header:
            raise RuntimeError('No demo banner')
        usb.write(b':test\r')
        buf=b''
        deadline=time.monotonic()+80
        with open('evidence/benchmark.txt','wb') as log:
            log.write(header)
            while time.monotonic()<deadline and not buf.endswith(b'\r\n> '):
                s=usb.read(max(1,usb.in_waiting))
                log.write(s)
                log.flush()
                buf+=s
                sys.stdout.buffer.write(s)
                sys.stdout.flush()
    compare(host,buf)
    if not re.search(rb'\[32 generated tokens in \d+ ms \| [\d.]+ tok/s \| \d+ bytes free\]',buf):
        raise ValueError('missing benchmark')
    print('All 32 generated IDs and decoded output match the host.')

if __name__=='__main__':
    if len(sys.argv) != 2:
        sys.exit(f"Usage: python {sys.argv[0]} PORT")
    Path("evidence").mkdir(exist_ok=True)
    test(sys.argv[1])
