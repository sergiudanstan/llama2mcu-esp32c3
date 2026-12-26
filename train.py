"""Train a small word-level causal Llama model from scratch on Apple Silicon."""
import struct,time
import numpy as np
import mlx.core as mx
import mlx.nn as nn
import mlx.optimizers as optim
from corpus import pairs,tests,sequence,write_data,vocab

D,H,L,N,K,V,S=96,256,3,4,2,len(vocab),48
B,T=64,32
SEED=414
mx.random.seed(SEED)
rng=np.random.default_rng(SEED)

class Block(nn.Module):
    def __init__(self):
        super().__init__()
        self.att=nn.RMSNorm(D,eps=1e-5)
        self.ff=nn.RMSNorm(D,eps=1e-5)
        self.q=nn.Linear(D,D,bias=False)
        self.k=nn.Linear(D,D*K//N,bias=False)
        self.v=nn.Linear(D,D*K//N,bias=False)
        self.o=nn.Linear(D,D,bias=False)
        self.w1=nn.Linear(D,H,bias=False)
        self.w2=nn.Linear(H,D,bias=False)
        self.w3=nn.Linear(D,H,bias=False)
        self.rot=nn.RoPE(D//N,traditional=True)

    def __call__(self,x):
        b,t,d=x.shape
        z=self.att(x)
        def heads(linear):
            return linear(z).reshape(b,t,-1,D//N).transpose(0,2,1,3)
        q,k,v=self.rot(heads(self.q)),self.rot(heads(self.k)),heads(self.v)
        z=mx.fast.scaled_dot_product_attention(q,k,v,scale=(D//N)**-0.5,mask='causal')
        x=x+self.o(z.transpose(0,2,1,3).reshape(b,t,d))
        z=self.ff(x)
        return x+self.w2(nn.silu(self.w1(z))*self.w3(z))

class Tutor(nn.Module):
    def __init__(self):
        super().__init__()
        self.embedding=nn.Embedding(V,D)
        self.layers=[Block() for _ in range(L)]
        self.last=nn.RMSNorm(D,eps=1e-5)
    def __call__(self,x):
        x=self.embedding(x)
        for layer in self.layers: x=layer(x)
        return self.embedding.as_linear(self.last(x))

def export(model):
    angles=np.arange(S)[:,None]*10000.**(-np.arange(0,D//N,2)/(D//N))
    with open('model/mecatronica.bin','wb') as f:
        f.write(struct.pack('<7i',D,H,L,N,K,V,S))
        def put(x):f.write(np.asarray(x,dtype='<f4').tobytes())
        put(model.embedding.weight)
        for k in ('att','q','k','v','o','ff','w1','w2','w3'):
            for layer in model.layers:put(getattr(layer,k).weight)
        put(model.last.weight)
        put(np.cos(angles))
        put(np.sin(angles))

def batch(data):
    ids=np.zeros((len(data),T+1),dtype=np.int32)
    weights=np.zeros((len(data),T),dtype=np.float32)
    for i,(q,a,_) in enumerate(data):
        seq,p=sequence(q,a)
        ids[i,:len(seq)]=seq
        weights[i,p-1:len(seq)-1]=1
        weights[i,p-1:p+1]=3
    return mx.array(ids),mx.array(weights)

def loss(model,seq,w):
    out=model(seq[:,:-1])
    return (nn.losses.cross_entropy(out,seq[:,1:])*w).sum()/w.sum()

if __name__=='__main__':
    write_data()
    model=Tutor()
    opt=optim.AdamW(learning_rate=0.0025,weight_decay=.01)
    grad=nn.value_and_grad(model,loss)
    state=[model.state,opt.state]
    def step(ids,w):
        value,g=grad(model,ids,w)
        opt.update(model,g)
        return value
    step=mx.compile(step,inputs=state,outputs=state)
    mx.eval(model.parameters())
    ids,w=batch(pairs)
    counts=np.bincount([j for _,_,j in pairs])
    probs=np.array([1/counts[j] for _,_,j in pairs])
    probs/=probs.sum()
    start=time.monotonic()
    for i in range(1,2201):
        if i==1200:opt.learning_rate=.001
        if i==1850:opt.learning_rate=.0004
        ix=mx.array(rng.choice(len(pairs),size=B,p=probs).astype(np.int32))
        val=step(ids[ix],w[ix])
        mx.eval(val,state)
        if i==1 or i%100==0:
            print(i,round(val.item(),6),round(time.monotonic()-start,1),'sec',flush=True)
            if i>=300:export(model)
    from hashlib import sha256
    from pathlib import Path
    checkpoint=Path('model/mecatronica.bin')
    Path('model/SHA256SUMS').write_text(f"{sha256(checkpoint.read_bytes()).hexdigest()}  {checkpoint}\n")
