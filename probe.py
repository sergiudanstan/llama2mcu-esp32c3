"""One definition and one example per concept using new prompt templates."""
from corpus import lessons,clean,pairs,tests,english
from pathlib import Path
from test import evaluate
fresh=[]
for i,(title,aliases,answers) in enumerate(lessons):
    if english:
        fresh.extend([(f'Please explain {title}.',answers[0],i*2),
                      (f'Give an example of {title}.',answers[1],i*2+1)])
        continue
    key=title
    fresh.extend([(f'Ce înseamnă {key}, pe scurt?',answers[0],i*2),(f'Un exemplu pentru {key}?',answers[1],i*2+1)])
assert not {clean(q) for q,_,_ in fresh}&{q for q,_,_ in pairs+tests}
Path('model/fresh.tsv').write_text(''.join(f'{q}\t{a}\t{i}\n' for q,a,i in fresh))
evaluate('model/fresh.tsv',True)
evaluate('model/fresh.tsv',False)
