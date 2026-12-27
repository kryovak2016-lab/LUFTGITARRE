# The recorded strokes for the plugin: res/tones/strokes.ogg and bank.bin
# Source: a guitar with three single coils, recorded for this plugin (not in the repository): DIR/Open (middle pickup), DIR/NECK, DIR/PALM MUTES, one file a string,
#         frets 0 3 7 12, each softly and hard; DIR/NOISE.wav = only its hiss and hum;
#         DIR/scratch.wav = the pick over strings that are held but not pressed down, down and up, and the pick's edge along a wound string
# python3 tools/sound/bank.py DIR
import soundfile as sf,numpy as np,os,struct,subprocess,sys
from scipy.signal import butter,sosfiltfilt,stft,istft
from scipy.ndimage import gaussian_filter1d
SR=48000; R=sys.argv[1]; ST={'tiefes E':(0,40),'A':(1,45),'D':(2,50),'G':(3,55),'B':(4,59),'hohes E':(5,64)}; KIND={'Open':0,'NECK':1,'PALM MUTES':2}
def load(f): x,s=sf.read(R+'/'+f); assert s==SR; return x.mean(1) if x.ndim>1 else x
db=lambda v:20*np.log10(v+1e-12); rms=lambda y:np.sqrt((y**2).mean()+1e-20)
def pitch(y,lo,hi):
    y=y-y.mean(); n=len(y); N=1<<int(np.ceil(np.log2(2*n))); w=np.hanning(n); A=np.fft.irfft(abs(np.fft.rfft(y*w,N))**2)[:n//2]; W=np.fft.irfft(abs(np.fft.rfft(w,N))**2)[:n//2]; A=A/np.maximum(W,1e-9); A/=A[0]+1e-20; a,b=int(SR/hi),min(int(SR/lo),len(A)-2); k=a+int(np.argmax(A[a:b])); d=.5*(A[k-1]-A[k+1])/(A[k-1]-2*A[k]+A[k+1]+1e-12); return 69+12*np.log2(SR/(k+d)/440),A[k]
hz=lambda n:440*2**((n-69)/12)
# ---- the strokes in a file
def strokes(d,name):
    m=load(f'{d}/{name}.wav'); s,o=ST[name]; h=sosfiltfilt(butter(2,300,'hp',fs=SR,output='sos'),m); b=192; e=db(np.sqrt((h[:len(h)//b*b].reshape(-1,b)**2).mean(1)+1e-12)); on=[]
    for i in range(6,len(e)-8):
        if e[i]>-62 and e[i:i+3].max()-np.median(e[max(0,i-8):i-1])>8 and (not on or i-on[-1]>45): on.append(i)
    q=[]
    for j,i in enumerate(on):
        a=i*b; z=(on[j+1]*b if j+1<len(on) else len(m)); y=m[a+int(.05*SR):a+int(.05*SR)+(14000 if d!='PALM MUTES' else 8000)]
        t=[(f,)+pitch(y,hz(o+f)*.95,hz(o+f)*1.05) for f in (0,3,7,12)]; t=[v for v in t if v[2]>.88 and abs(v[1]-o-v[0])<.6]
        if t: g=max(t,key=lambda v:v[2]); g=next((v for v in t if v[0]==12 and v[2]>.955*g[2]),g) if g[0]==0 else g; q.append([a,z,o+g[0],rms(m[a:a+int(.15*SR)]),g[2]])      # (an octave up fits an octave down as well)
    # what was struck twice by the detector: a finger first, then the pick
    k=[]
    for i,v in enumerate(q):
        if i+1<len(q) and q[i+1][2]==v[2] and q[i+1][0]-v[0]<.32*SR: q[i+1][0]=v[0] if q[i+1][3]<v[3]*1.25 else q[i+1][0]; continue
        k.append(v)
    need=1.4 if d!='PALM MUTES' else .9; k=[v for v in k if v[1]-v[0]>need*SR]; out=[]
    for f in (0,3,7,12):
        t=sorted([v for v in k if v[2]==o+f],key=lambda v:-v[3])
        if not t: print('   nothing:',d,name,f); continue
        cut=t[0][3]*10**(-4.0/20); hard=[v for v in t if v[3]>=cut]; soft=[v for v in t if v[3]<cut and v[3]>t[0][3]*10**(-19/20)]; per=2 if d=='PALM MUTES' or not soft else 1
        out+=[(v,0,r) for r,v in enumerate(hard[:per])]+[(v,1,r) for r,v in enumerate(sorted(soft,key=lambda v:-(v[1]-v[0]))[:per])]
        if not soft: print('   no soft one:',d,name,f)
    return m,s,out
# ---- its own hiss taken out
NF,HOP=4096,512; _,_,NZ=stft(load('NOISE.wav'),SR,nperseg=NF,noverlap=NF-HOP); NP=gaussian_filter1d((abs(NZ)**2).mean(1),2)
def clean(y,note,on,short):
    f,t,Y=stft(y,SR,nperseg=NF,noverlap=NF-HOP); P=abs(Y)**2; fr=f/hz(note); away=(abs(fr-np.round(fr))>.28)&(f>2200)&(f<6000); late=(t*SR>on+SR*(.25 if short else .6)); lev=np.ones(P.shape[1])
    if hz(note)*.25>14: q=np.median(P[away]/NP[away][:,None],0)/.69; q=gaussian_filter1d(q,3); lo=np.median(q[late]) if late.sum()>5 else 1.; lev=np.where(late,np.clip(q,0,3),min(lo,3)); lev=gaussian_filter1d(lev,2)
    post=P/np.maximum(NP[:,None]*lev[None],1e-22); G=np.zeros_like(P); fl=10**(-38/20)
    for rev in (0,1):
        prev=np.ones(len(f)); idx=range(P.shape[1]-1,-1,-1) if rev else range(P.shape[1])
        for i in idx: pri=.965*prev+.035*np.maximum(post[:,i]-1,0); g=np.maximum(pri/(2.2+pri),fl); G[:,i]=np.maximum(G[:,i],g); prev=np.minimum(g**2*post[:,i],1e6)
    # late in a note only its partials sound: what lies between them goes
    tooth=np.exp(-(np.maximum(abs(fr-np.round(fr))*hz(note)-(9+.0022*f),0)/9)**2); w=np.clip((t*SR-on-SR*(.12 if short else .30))/(SR*.35),0,1)[None]; G*=1-(1-np.maximum(tooth,.03)[:,None])*w*(hz(note)>70)
    _,o=istft(Y*G,SR,nperseg=NF,noverlap=NF-HOP); o=np.pad(o,(0,max(0,len(y)-len(o))))[:len(y)]; k=np.zeros(len(y)); a,b=max(0,on-120),on+int(.014*SR); k[a:b]=1; k[b:b+600]=np.linspace(1,0,len(k[b:b+600])); k[max(0,a-60):a]=np.linspace(0,1,a-max(0,a-60)); return o*(1-k)+y*k
# ---- the way back through the plugin's own clean amp (dsp/board.h, Amp): what comes out at INIT is the guitar as it was recorded
def bq(t,f,q,g=0):
    A=10**(g/40); w=2*np.pi*f/SR; c,s=np.cos(w),np.sin(w); al=s/(2*q)
    if t=='l': b,a=[(1-c)/2,1-c,(1-c)/2],[1+al,-2*c,1-al]
    elif t=='h': b,a=[(1+c)/2,-(1+c),(1+c)/2],[1+al,-2*c,1-al]
    elif t=='b': b,a=[1+al*A,-2*c,1-al*A],[1+al/A,-2*c,1-al/A]
    else: r=2*np.sqrt(A)*al; b,a=[A*((A+1)+(A-1)*c+r),-2*A*((A-1)+(A+1)*c),A*((A+1)+(A-1)*c-r)],[(A+1)-(A-1)*c+r,2*((A-1)-(A+1)*c),(A+1)-(A-1)*c-r]
    return b,a
AMP=[('h',75,.7),('h',72,.8),('b',117.2,.8,-7.57),('b',448.2,.7,-7.38),('b',1307,.8,-8.6),('l',5000,.61),('l',6250,.6),('hs',7500,.7,-5)]
def undo(x):
    n=1<<int(np.ceil(np.log2(len(x)+16384))); z=np.exp(-2j*np.pi*np.fft.rfftfreq(n)); f=np.fft.rfftfreq(n,1/SR); H=np.ones(len(z),complex)
    for q in AMP: b,a=bq(*q); H*=(b[0]+b[1]*z+b[2]*z*z)/(a[0]+a[1]*z+a[2]*z*z)
    m=np.abs(H); want=np.clip(1/np.maximum(m,1e-6),10**(-14/20),10**(17/20)); want=np.where(f<72,want[np.searchsorted(f,72)]*(f/72)**1.5,want); want*=1/np.sqrt(1+(f/9000)**10)      # and as a filter that rings nothing forward: minimum phase
    full=np.concatenate([want,want[-2:0:-1]]); c=np.fft.ifft(np.log(np.maximum(full,1e-7))).real; w=np.zeros(n); w[0]=1; w[1:n//2]=2; w[n//2]=1; M=np.exp(np.fft.fft(c*w))[:len(z)]; return np.fft.irfft(np.fft.rfft(x,n)*M,n)[:len(x)]
rows=[]
for d,kind in KIND.items():
    for name in ST:
        m,s,o=strokes(d,name)
        for (a,z,note,lv,_),soft,rr in o:
            short=kind==2; L=int((1.7 if short else 3.02)*SR); pre=int(.12*SR); y=m[max(0,a-pre):min(z-int(.012*SR),a+L+2400)]; p=min(a,pre); h=np.abs(sosfiltfilt(butter(2,200,'hp',fs=SR,output='sos'),y)); en=np.array([h[i:i+240].max() for i in range(0,p+int(.55*SR),240)]); i0=max(0,(p-1200)//240); j=i0+int(np.argmax(en[i0:]>.42*en[i0:].max())); q=max(0,j*240-int(.012*SR)); on=q+int(np.argmax(h[q:]>.14*en[i0:].max())); y=clean(y,note,on,short); y=sosfiltfilt(butter(2,48,'hp',fs=SR,output='sos'),y); y=undo(y); y=y[max(0,on-int(.0035*SR)):][:L]
            if short:      # to where the gate shut, or the hand
                e=np.array([rms(y[i:i+480]) for i in range(0,len(y)-480,480)]); top=e[:12].max(); q=np.where(e<top*10**(-58/20))[0]; q=q[q>12]; L2=(q[0]*480 if len(q) else len(y)); y=y[:L2]; k=int(min(.09*SR,len(y)//3))
            else: k=int(.05*SR)
            n,c=pitch(y[int((.06 if short else .3)*SR):int((.30 if short else 1.4)*SR)],hz(note)*.94,hz(note)*1.06); y[:96]*=np.linspace(0,1,96)**2; y[-k:]*=np.linspace(1,0,k)**2; rows.append(dict(kind=kind,str=s,note=note,soft=soft,rr=rr,y=y,cent=(n-note)*100 if c>.9 else 0.,lv=rms(y[:int(.15*SR)])))
# ---- dead strings: whole strokes over all six, down (kind 3) and up (4), and the pick along a string (5); where they lie in the file, in seconds
SCR={3:(.311,1.524,9.706,10.080,11.570,11.923,12.300,13.632,15.506,39.145,39.670,46.659),4:(1.132,9.886,10.987,11.362,12.110,12.840,34.647,36.872,39.341,47.200),5:((24.19,.50),(25.17,.52),(26.07,.54),(27.40,.88),(33.02,.36),(39.88,.55),(30.38,.80))}
def scrape(y):      # its hiss out, nothing else
    f,t,Y=stft(y,SR,nperseg=1024,noverlap=768); n=np.interp(f,np.arange(len(NP))*SR/NF,NP)*NF/1024; P=abs(Y)**2; G=np.maximum(1-1.6*n[:,None]/np.maximum(gaussian_filter1d(gaussian_filter1d(P,1.2,axis=0),1.2,axis=1),1e-22),.02); _,o=istft(Y*G,SR,nperseg=1024,noverlap=768); return np.pad(o,(0,max(0,len(y)-len(o))))[:len(y)]
scr=load('scratch.wav'); shots=[]
for kind,q in SCR.items():
    for rr,v in enumerate(q):
        if kind<5:
            a=int((v-.02)*SR); e=np.abs(scr[a:a+int(.12*SR)]); on=a+int(np.argmax(e>.05*e.max())); L=int(.34*SR); h=np.array([rms(scr[i:i+480]) for i in range(on+int(.12*SR),on+L,480)]); up=[i for i in range(1,len(h)) if h[i]>2.5*h[:i].min() and h[i]>.012]; L=min(L,int(.12*SR)+(up[0]-1)*480) if up else L; pre=int(.004*SR); y=scr[on-pre:on+L]; k=int(min(.11*SR,L*.5)); y=y.copy(); y[-k:]*=np.linspace(1,0,k)**1.5
        else: a=int(v[0]*SR); y=scrape(scr[a:a+int(v[1]*SR)]); k=int(.05*SR); y[:k//2]*=np.linspace(0,1,k//2)**2
        y=np.pad(y,(2000,0)); y=sosfiltfilt(butter(2,55,'hp',fs=SR,output='sos'),y); y=undo(y)[2000:]; y[:96]*=np.linspace(0,1,96)**2; y[-k:]*=np.linspace(1,0,k) if kind==5 else 1.; y[-48:]*=np.linspace(1,0,48); shots.append(dict(kind=kind,str=0,note=0,soft=0,rr=rr,y=y,cent=0.,lv=rms(y[:int(.09*SR)]) if kind<5 else rms(y)))
# loudness: as it was played, single strokes pulled together; soft ones brought up to the hard ones (how hard is the key's business)
ref=np.exp(np.mean([np.log(r['lv']) for r in rows if r['kind']<2 and not r['soft']])); sf_=np.exp(np.mean([np.log(r['lv']) for r in rows if r['kind']<2 and r['soft']]))
for r in rows: c=(sf_ if r['soft'] else ref); mean=np.exp(np.mean([np.log(q['lv']) for q in rows if q['kind']==r['kind'] and q['soft']==r['soft']])); r['g']=.25/c*(mean/r['lv'])**.92
for r in shots: r['g']=(.36 if r['kind']<5 else .10)/r['lv']      # one hand, one force: how hard is the key's business
rows+=shots
pcm=[np.zeros(64,'f4')]; at=64; out=[]
for r in rows: y=r['y']*r['g']; p=abs(y).max(); out.append((r['note'],r['str'],r['soft']|r['kind']<<1,r['rr'],at,len(y),r['cent'],p/.92)); pcm+=[(y/p*.92).astype('f4'),np.zeros(128,'f4')]; at+=len(y)+128
os.makedirs('res/tones',exist_ok=True); a=np.concatenate(pcm+[np.zeros(4096,'f4')]); a.tofile('/tmp/s.f32')
subprocess.run(['ffmpeg','-v','error','-y','-f','f32le','-ar','48000','-ac','1','-i','/tmp/s.f32','-c:a','libvorbis','-q:a','7','-map_metadata','-1','-fflags','+bitexact','-flags:a','+bitexact','res/tones/strokes.ogg'],check=True)
with open('res/tones/bank.bin','wb') as h:
    h.write(struct.pack('<4sii',b'LUF2',len(out),len(a))); [h.write(struct.pack('<iiiiiiff',*o)) for o in out]
print('   dead strings, ms:',[round(len(r['y'])/48) for r in shots])
[print('   loud:',r['kind'],r['str'],r['note'],r['soft'],round(o[7],2)) for r,o in zip(rows,out) if o[7]>1.6]
print(len(out),'strokes',{k:sum(r['kind']==k for r in rows) for k in range(6)},round(len(a)/SR),'s',os.path.getsize('res/tones/strokes.ogg')//1000,'kB; cents',np.percentile([o[6] for o in out],[0,50,100]).round(1),'peaks',np.percentile([o[7] for o in out],[0,50,100]).round(2),'mutes ms',np.percentile([len(r['y'])/48 for r in rows if r['kind']==2],[0,50,100]).round())
