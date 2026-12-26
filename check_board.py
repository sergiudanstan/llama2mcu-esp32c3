"""Check the real USB response for selected lessons or all 128 answers."""
import argparse
from pathlib import Path
import time

import serial

def prompt(usb, text, log):
    start = time.monotonic()
    usb.write((text + '\r').encode())
    data = b''
    while not data.endswith(b'\r\n> ') and time.monotonic() - start < 15:
        data += usb.read(max(usb.in_waiting, 1))
    log.write(data)
    log.flush()
    echo = (text + '\r\n').encode()
    if not data.startswith(echo) or not data.endswith(b'\r\n> '):
        raise RuntimeError(f'Incomplete reply to {text!r}: {data[:160]!r}')
    return data[len(echo):-4].decode(), time.monotonic() - start


def compare(question, got, expected):
    if got != expected:
        raise ValueError(f'{question} expected {expected!r}, received {got!r}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('port')
    parser.add_argument('--all',action='store_true',help='check both responses for each topic')
    args = parser.parse_args()
    base = Path(__file__).resolve().parent
    records = [row.split('|') for row in (base/'lectii.txt').read_text(encoding='utf-8').splitlines()]
    names = [row[0].split(';')[0] for row in records]
    if len(records) != 64:
        raise ValueError('Expected 64 topics')
    queries = [('Ce este un encoder?', records[4][1]),
               ('Dă-mi un exemplu de PWM.', records[19][2]),
               ('Ce este cinematica inversă?', records[52][1]),
               ('Cum funcționează un regulator PID?', records[22][1])]
    if args.all:
        queries = [(q, row[j]) for name, row in zip(names,records)
                   for j,q in [(1,f'Ce este {name}?'),(2,f'Exemplu de {name}')]]
    out = base/'evidence'
    out.mkdir(exist_ok=True)
    file = out/('all-usb.log' if args.all else 'sample-usb.log')
    with serial.Serial(args.port,115200,timeout=.15,write_timeout=2) as usb, file.open('wb') as log:
        time.sleep(.6)
        usb.reset_input_buffer()
        help_text,_ = prompt(usb,':ajutor',log)
        if 'Mecatronică | 64 de teme' not in help_text:
            raise RuntimeError('Unexpected firmware')
        topics,_ = prompt(usb,':teme',log)
        compare(':teme',topics.splitlines(),[f'{i}. {name}' for i,name in enumerate(names,1)])
        rejected,_ = prompt(usb,'Cum este vremea?',log)
        if not rejected.startswith('Nu am o lecție'):
            raise RuntimeError('Out-of-scope question accepted')
        for i,(query,answer) in enumerate(queries,1):
            actual,seconds = prompt(usb,query,log)
            compare(query,actual,answer)
            print(f'{i}/{len(queries)}  {seconds:.2f}s  {query}  {actual}',flush=True)

if __name__=='__main__':
    main()
