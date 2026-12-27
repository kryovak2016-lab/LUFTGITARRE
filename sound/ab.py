import numpy as np,soundfile as sf,librosa,glob,subprocess,sys
from tr import load,sr
ph=[(0.227,57),(.487,52),(.742,59),(.978,52),(1.211,57),(1.470,52),(1.702,59),(1.949,52),(2.193,57),(2.446,52),(2.678,62),(2.944,52),(3.175,61),(3.430,52),(3.667,59),(3.910,52),(4.152,57),(4.406,52)]
vel=lambda n:.85 if n!=52 else .78
def render(dry=False):
    with open('eng/ab.txt','w') as f:
        f.write('124 5.0\n');f.write('n 0.05 1 25 1\nn 0.1 0 25 0\n')
        for t,p in ph: f.write(f'n {t-.02} 1 {p} {vel(p)}\nn {t+.2} 0 {p} 0\n')
    subprocess.run(['./ren','ab.txt','ab.raw']+(['dry'] if dry else []),cwd='eng',check=True)
    return np.fromfile('eng/ab.raw','f4').reshape(-1,2)
def align(m,t):
    a=int((t-.03)*sr);s=abs(m[max(a,0):a+int(.07*sr)]);k=np.argmax(s>.3*s.max());return max(a,0)+k
T=[0,.01,.02,.035,.05,.075,.1,.14,.18]
def table(x,which,H=16):
    R=[]
    for ch in (0,1):
        for t,p in ph:
            if not which(p): continue
            m=x[:,ch];o=align(m,t);f=440*2**((p-69)/12);row=[]
            w=int(.024*sr);tt=np.arange(w)/sr
            for q in T:
                s=m[o+int(q*sr)-int(.002*sr):][:w]
                if len(s)<w: s=np.pad(s,(0,w-len(s)))
                S=abs(np.fft.rfft(s*np.hanning(w),1<<15));F=np.fft.rfftfreq(1<<15,1/sr);row.append([S[(F>h*f*.985)&(F<h*f*1.025)].max() for h in range(1,H+1)])
            row=20*np.log10(np.array(row)+1e-6);R.append(row-row[1:3].max())
    return np.median(R,0)
if __name__=='__main__':
    ref=load('muted.wav');me=render()
    np.set_printoptions(linewidth=200)
    for nm,w in (('E3',lambda p:p==52),('A3..D4',lambda p:p>52)):
        for lab,x in (('VORLAGE',ref),('MEINS',me)):
            print(nm,lab,'Oberton 1..16, Zeilen = ms');t=table(x,w)
            for q,r in zip(T,t): print('%4d'%(q*1000),r.round(0).astype(int))
