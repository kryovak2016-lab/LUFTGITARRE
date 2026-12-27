# trims, aligns, levels and tunes the CC0 recordings -> pack.bin
import soundfile as sf,numpy as np,glob,re,os,librosa,struct
from scipy.signal import butter,sosfiltfilt
out=[];sr=48000
for f in sorted(glob.glob('../dl/fsbs/samples/bridge/*.wav')):
    m=re.match(r'([A-G]#?\d)_s(\d)(_soft)?_(\d+)',os.path.basename(f))
    if not m: continue
    x,s=sf.read(f); assert s==sr; x=x if x.ndim==1 else x.mean(1)
    x=sosfiltfilt(butter(2,45,'hp',fs=sr,output='sos'),x)
    n=librosa.note_to_midi(m[1]); pk=abs(x).max()
    on=int(np.argmax(abs(x)>.18*pk)); a=max(0,on-int(.004*sr))
    x=x[a:a+int(7*sr)]
    seg=x[int(.25*sr):int(1.6*sr)]
    f0=np.median(librosa.yin(seg,fmin=librosa.midi_to_hz(n-1.5),fmax=librosa.midi_to_hz(n+1.5),sr=sr,frame_length=8192))
    ct=1200*np.log2(f0/librosa.midi_to_hz(n))
    ref=np.sqrt((x[int(.03*sr):int(.35*sr)]**2).mean()); x=x*(.1/ref)
    k=int(.002*sr); x[:k]*=np.linspace(0,1,k); k=int(.3*sr); x[-k:]*=np.linspace(1,0,k)
    out.append((n,int(m[2]),1 if m[3] else 0,int(m[4]),ct,x.astype('f4')))
with open('pack.bin','wb') as h:
    h.write(struct.pack('<i',len(out)))
    for n,s,so,rr,ct,x in out: h.write(struct.pack('<iiiifi',n,s,so,rr,ct,len(x))); h.write(x.tobytes())
print(len(out),os.path.getsize('pack.bin')/1e6,'MB', 'cents',np.percentile([o[4] for o in out],[0,25,50,75,100]).round(1))
