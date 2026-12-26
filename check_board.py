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
    parser.add_argument('--english',action='store_true',help='check English firmware')
    args = parser.parse_args()
    base = Path(__file__).resolve().parent
    if args.english:
        base = base/'en'
    corpus = base/('lessons.txt' if args.english else 'lectii.txt')
    records = [row.split('|') for row in corpus.read_text(encoding='utf-8').splitlines()]
    names = [row[0].split(';')[0] for row in records]
    if len(records) != 64:
        raise ValueError('Expected 64 topics')
    if args.english:
        help_cmd, topics_cmd = ':help', ':topics'
        banner, weather, refusal = 'Mechatronics | 64 topics', 'How is the weather?', 'Topic not recognized'
        prompts = ('Define {}', 'Example of {}')
        queries = [('What is an encoder?', records[4][1]),
                   ('Give me an example of PWM.', records[19][2]),
                   ('What is inverse kinematics?', records[52][1]),
                   ('How does a PID controller work?', records[22][1])]
    else:
        help_cmd, topics_cmd = ':ajutor', ':teme'
        banner, weather, refusal = 'Mecatronică | 64 de teme', 'Cum este vremea?', 'Nu am o lecție'
        prompts = ('Ce este {}?', 'Exemplu de {}')
        queries = [('Ce este un encoder?', records[4][1]),
                   ('Dă-mi un exemplu de PWM.', records[19][2]),
                   ('Ce este cinematica inversă?', records[52][1]),
                   ('Cum funcționează un regulator PID?', records[22][1])]
    if args.all:
        queries = [(q.format(name), row[j]) for name, row in zip(names,records)
                   for j,q in enumerate(prompts,1)]
    out = base/'evidence'
    out.mkdir(exist_ok=True)
    file = out/('all-usb.log' if args.all else 'sample-usb.log')
    with serial.Serial(args.port,115200,timeout=.15,write_timeout=2) as usb, file.open('wb') as log:
        time.sleep(.6)
        usb.reset_input_buffer()
        help_text,_ = prompt(usb,help_cmd,log)
        if banner not in help_text:
            raise RuntimeError('Unexpected firmware')
        topics,_ = prompt(usb,topics_cmd,log)
        compare(topics_cmd,topics.splitlines(),[f'{i}. {name}' for i,name in enumerate(names,1)])
        rejected,_ = prompt(usb,weather,log)
        if not rejected.startswith(refusal):
            raise RuntimeError('Out-of-scope question accepted')
        for i,(query,answer) in enumerate(queries,1):
            actual,seconds = prompt(usb,query,log)
            compare(query,actual,answer)
            print(f'{i}/{len(queries)}  {seconds:.2f}s  {query}  {actual}',flush=True)

if __name__=='__main__':
    main()
