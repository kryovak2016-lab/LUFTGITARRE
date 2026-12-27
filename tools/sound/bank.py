# The recorded strokes for the plugin: res/tones/strokes.ogg and bank.bin
# Source: FreePats "FSBS Electric Guitar (direct)", CC0: git clone https://github.com/freepats/electric-guitar-FSBS-direct
# python3 tools/sound/bank.py PATH/TO/electric-guitar-FSBS-direct
import soundfile as sf,numpy as np,glob,re,os,struct,subprocess,sys
from scipy.signal import butter,sosfiltfilt
SR=48000;SEC=3.0;NAMES={'C':0,'C#':1,'D':2,'D#':3,'E':4,'F':5,'F#':6,'G':7,'G#':8,'A':9,'A#':10,'B':11}
def cents(x,n):
    f=440*2**((n-69)/12);s=x[int(.25*SR):int(1.5*SR)];N=1<<19;S=abs(np.fft.rfft(s*np.hanning(len(s)),N));F=np.fft.rfftfreq(N,1/SR);b=[]
    for h in(1,2,3): q=np.where((F>h*f*2**(-.6/12))&(F<h*f*2**(.6/12)))[0];i=q[S[q].argmax()];b.append((S[i],1200*np.log2(F[i]/h/f)))
    return max(b)[1]
out=[];pcm=[np.zeros(64,'f4')];at=64
for f in sorted(glob.glob(sys.argv[1]+'/samples/bridge/*.wav')):
    m=re.match(r'([A-G]#?)(\d)_s(\d)(_soft)?_(\d+)',os.path.basename(f));x,s=sf.read(f);assert s==SR;x=x if x.ndim==1 else x.mean(1);x=sosfiltfilt(butter(2,45,'hp',fs=SR,output='sos'),x)
    n=NAMES[m[1]]+12*(int(m[2])+1);on=int(np.argmax(abs(x)>.18*abs(x).max()));x=x[max(0,on-int(.004*SR)):];c=cents(x,n);x=x[:int(SEC*SR)]
    x=x*(.1/np.sqrt((x[int(.03*SR):int(.35*SR)]**2).mean()));k=96;x[:k]*=np.linspace(0,1,k);k=int(.05*SR);x[-k:]*=np.linspace(1,0,k)
    p=abs(x).max();out.append((n,int(m[3])-1,1 if m[4] else 0,int(m[5]),at,len(x),c,p));pcm+=[(x/p*.92).astype('f4'),np.zeros(128,'f4')];at+=len(x)+128
os.makedirs('res/tones',exist_ok=True);a=np.concatenate(pcm+[np.zeros(4096,'f4')]);a.tofile('/tmp/s.f32')
subprocess.run(['ffmpeg','-v','error','-y','-f','f32le','-ar','48000','-ac','1','-i','/tmp/s.f32','-c:a','libvorbis','-q:a','7','-map_metadata','-1','-fflags','+bitexact','-flags:a','+bitexact','res/tones/strokes.ogg'],check=True)
with open('res/tones/bank.bin','wb') as h:
    h.write(struct.pack('<4sii',b'LUFT',len(out),len(a)))
    for n,s,so,rr,p,l,c,pk in out: h.write(struct.pack('<iiiiiiff',n,s,so,rr,p,l,c,pk/.92))
print(len(out),'strokes',round(len(a)/SR),'s',os.path.getsize('res/tones/strokes.ogg')//1000,'kB; cents',np.percentile([o[6] for o in out],[0,50,100]).round(1))
