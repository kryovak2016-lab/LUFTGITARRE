import numpy as np,soundfile as sf,librosa,glob
from scipy.signal import find_peaks
sr=48000
def load(k): return sf.read(glob.glob(f'ref/*{k}')[0])[0]
def spec(x,t,d,N=1<<17):
    a=int(t*sr);s=x[a:a+int(d*sr)];s=s*np.hanning(len(s));return abs(np.fft.rfft(s,N))/len(s)
fr=np.fft.rfftfreq(1<<17,1/sr)
def notes(S,Sp,k=4):
    # greedy harmonic sum on spectral gain over what rang before
    D=np.maximum(S-1.15*Sp,0); out=[]
    for _ in range(k):
        best=(0,0)
        for n in np.arange(38,89):
            f=440*2**((n-69)/12);v=0
            for h in range(1,9):
                q=(fr>h*f*2**(-.35/12))&(fr<h*f*2**(.35/12))
                if q.any(): v+=D[q].max()**.6/h**.55
            if v>best[0]: best=(v,n)
        out.append((best[1],round(best[0],3)));f=440*2**((best[1]-69)/12)
        for h in range(1,20): D[(fr>h*f*2**(-.5/12))&(fr<h*f*2**(.5/12))]=0
    return out
if __name__=='__main__':
    for k in('muted.wav','flageolot.wav'):
        x=load(k)
        for ch in(0,1):
            m=x[:,ch];o=librosa.onset.onset_strength(y=m,sr=sr,hop_length=128);on=librosa.onset.onset_detect(onset_envelope=o,sr=sr,hop_length=128,units='time',delta=.12,wait=20)
            print(k,'LR'[ch],len(on))
            for t in on:
                if t+.2>len(m)/sr: continue
                S=spec(m,t+.008,.13);Sp=spec(m,max(0,t-.075),.07) if t>.08 else S*0
                r=notes(S,Sp);print(f' {t:5.3f}',[(librosa.midi_to_note(int(n)).replace('♯','#'),v) for n,v in r if v>.35*r[0][1]])
