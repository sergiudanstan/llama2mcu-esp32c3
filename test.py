from pathlib import Path
import subprocess
def evaluate(path,raw):
    data=[s.split('\t') for s in Path(path).read_text().splitlines()]
    result=subprocess.run(['build/tutor']+(['--raw'] if raw else []),input=''.join(q+'\n' for q,_,_ in data),text=True,capture_output=True,check=True)
    outputs=result.stdout.splitlines()
    if len(outputs)!=len(data):raise RuntimeError('missing rows')
    errors=[]
    for (q,a,_),o in zip(data,outputs):
        if a!=o:errors.append(q+'\t'+a+'\t'+o)
    print(path,'raw' if raw else 'guarded',len(data)-len(errors),'/',len(data),'exact',flush=True)
    Path('evidence/'+Path(path).stem+('-raw' if raw else '-app')+'.errors').write_text('\n'.join(errors))
    if errors:print('First failures:',[s.split('\t')[0] for s in errors[:5]])
    if errors or not data: raise SystemExit(1)
if __name__=='__main__':
    evaluate('model/test.tsv',True)
    evaluate('model/test.tsv',False)
