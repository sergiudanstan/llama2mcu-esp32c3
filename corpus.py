"""Small controlled vocabulary for the ESP32-C3 mechatronics tutor."""
import json,re,struct,unicodedata
from pathlib import Path

def clean(s):
    s=unicodedata.normalize("NFD",s.lower()).encode('ascii','ignore').decode()
    return ' '.join(re.findall('[a-z0-9]+',s))

# Each project directory contains its own texts, vocabulary, and checkpoint.
english = Path("lessons.txt").is_file()
source = Path("lessons.txt" if english else "lectii.txt")
checkpoint = Path("model/mechatronics.bin" if english else "model/mecatronica.bin")
lessons=[]
for line in source.read_text(encoding="utf-8").splitlines():
    names,definition,example=line.split("|")
    title=names.split(";")[0]
    aliases=list(dict.fromkeys(clean(x) for x in names.split(";")))
    lessons.append((title,aliases,[definition,example]))
assert len({a for _,aliases,_ in lessons for a in aliases})==sum(len(a) for _,a,_ in lessons)
templates=[
    ['{}','ce este {}','ce inseamna {}','explica {}','ce e {}','cum functioneaza {}',
     'ce rol are {}','ce este un {}','ce este o {}','defineste {}','descrie {} pe scurt',
     'ce face {}','explica pe scurt {}','spune mi despre {}','la ce foloseste {}'],
    ['exemplu {}','exemplu de {}','un exemplu de {}','da mi un exemplu de {}',
     'exemplu pentru {}','da un exemplu cu {}','unde se foloseste {}','aplicatie {}',
     'da mi o aplicatie pentru {}','arata un exemplu de {}','exemplu practic {}','cum se aplica {}']
]
holdouts=['ce este {} pe scurt','da un exemplu pentru {}']
if english:
    templates = [
        ['{}', 'what is {}', 'what is a {}', 'what is an {}', 'what are {}',
         'define {}', 'please define {}', 'explain {}', 'explain a {}', 'explain an {}',
         'how does {} work', 'how does a {} work', 'how does an {} work',
         'what does {} mean', 'tell me about {}', 'describe {} briefly', 'what is {} used for'],
        ['example {}', 'example of {}', 'an example of {}', 'example of a {}', 'example of an {}',
         'give me an example of {}', 'give me an example of a {}', 'give me an example of an {}',
         'show me an example for {}', 'give an example for {}', 'example for {}',
         'where is {} used', 'how is {} used', 'practical example of {}', 'application of {}']
    ]
    holdouts=['explain {} briefly','show me an example of {}']
pairs=[]
tests=[]
for j,(title,names,answers) in enumerate(lessons):
    for k,answer in enumerate(answers):
        for name in names:
            pairs.extend((form.format(name),answer,2*j+k) for form in templates[k])
        tests.append((holdouts[k].format(names[0]),answer,2*j+k))
assert not {q for q,_,_ in pairs}.intersection(q for q,_,_ in tests)
vocab=['<unk>','<bos>','<answer>' if english else '<raspuns>']+sorted({w for q,a,_ in pairs for w in (q+' '+a).split()})
idx={s:i for i,s in enumerate(vocab)}

def sequence(q,a):
    prefix=[1]+[idx[w] for w in q.split()]+[2]
    return prefix+[idx[w] for w in a.split()]+[1],len(prefix)

def write_data():
    with open('model/words.bin','wb') as f:
        f.write(struct.pack('<i',max(len(w.encode()) for w in vocab)))
        for w in vocab:
            b=w.encode()
            f.write(struct.pack('<fi',0,len(b))+b)
    with open('model/guide.h','w') as f:
        def literal(s):return json.dumps(s,ensure_ascii=False)
        print('// Generated from the lesson corpus by corpus.py.\nstatic const char *const titles[]={',file=f)
        for t,_,_ in lessons: print(literal(t)+',',file=f)
        print('};\nstatic const struct {const char *name; int lesson;} terms[]={',file=f)
        for j,(_,names,_) in enumerate(lessons):
            for name in names:print('{%s,%d},'%(literal(name),j),file=f)
        print('};\nstatic const uint16_t approved[][40]={',file=f)
        for _,_,answers in lessons:
            for a in answers:
                tokens=[idx[w] for w in a.split()]+[1]
                assert len(tokens)<40
                print('{'+','.join(map(str,tokens))+'},',file=f)
        print('};',file=f)
    for name,data in [('train',pairs),('test',tests)]:
        Path('model/'+name+'.tsv').write_text(''.join(f'{q}\t{a}\t{i}\n' for q,a,i in data))
    print(len(lessons),'lessons',len(vocab),'tokens',len(pairs),'pairs',len(tests),'tests',
          max(len(sequence(q,a)[0]) for q,a,_ in pairs),'max length',flush=True)
if __name__=='__main__':write_data()
