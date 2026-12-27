import numpy as np
sr=48000;w=int(.024*sr);T=[0,.01,.02,.035,.05,.075,.1,.14,.18];_c={}
def M(p,H):
    if (p,H) not in _c:
        f=440*2**((p-69)/12);t=np.arange(w)/sr;q=np.concatenate([[h*f*a for a in(.992,1,1.007,1.015)] for h in range(1,H+1)]);_c[p,H]=(np.exp(-2j*np.pi*np.outer(q,t))*np.hanning(w)).astype('c8')
    return _c[p,H]
def table(x,ph,which,H,al):
    R=[]
    for ch in(0,1):
        for t,p in ph:
            if not which(p): continue
            m=x[:,ch];o=al(m,t);B=np.stack([m[o+int(q*sr)-96:][:w] for q in T],1).astype('f4');S=abs(M(p,H)@B).reshape(H,4,len(T)).max(1).T
            r=20*np.log10(S+1e-6);R.append(r-r[1:3].max())
    return np.median(R,0)
