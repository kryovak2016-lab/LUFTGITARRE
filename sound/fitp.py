sr0=48000
import numpy as np,subprocess,cma,sys,shutil,os
from concurrent.futures import ThreadPoolExecutor
import ab
from ab import load,ph,vel,align
import ftab
table=lambda x,w,h:None
# palm: aL aH corner settle start thud skin exc mix disp level pitch | comp thr amount att rel | drive
K0=np.array([22,420,2.3,28,.45,.03,.006,1.,.3,.1,1.2,.12, .05,.7,6,90, 1000,-5,2,0, .12])
lo=np.array([4,150,1.5,6,.1,0.,.0005,.6,.05,0,.4,0, .012,.2,.6,25, 500,-14,-6,-6, .06])
hi=np.array([90,900,3.4,80,1.0,.08,.02,1.9,.5,.3,4,.2, .25,.95,25,300, 1700,4,12,8, .5])
W=lambda p:p==52
H=lambda p:p>52
import soundfile as sf
D0='ref/';U=sf.read(D0+'Unbenannt 1.wav')[0];U6=sf.read(D0+'6.wav')[0]
UN=[(U,t,p) for t,p in [(7.736,40),(9.0,45),(10.027,48),(11.088,52),(12.075,57),(13.053,60),(14.021,64),(15.003,69),(.509,57),(1.008,64),(1.525,60),(2.053,62),(2.557,59)]]+[(U6,t,p) for t,p in [(7.149,48),(7.741,45),(8.331,52),(8.893,57),(9.429,60),(9.984,64),(10.539,69),(.717,57),(.981,60),(1.232,64),(1.507,59),(1.771,62)]]
UM=[(.2+i*.42,p) for i,(_,t,p) in enumerate(UN)]
with open('eng/ab.txt','w') as f:
    f.write(f'124 {UM[-1][0]+.6}\nn 0.05 1 25 1\nn 0.1 0 25 0\n')
    for t,p in UM: f.write(f'n {t-.02} 1 {p} .85\nn {t+.35} 0 {p} 0\n')
class Srv:
    def __init__(s,i): s.o=f'fit{i}.raw';s.p=subprocess.Popen(['./ren','serve','ab.txt',s.o],cwd='eng',stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
    def run(s,k): s.p.stdin.write(' '.join('%g'%v for v in k)+'\n');s.p.stdin.flush();s.p.stdout.readline();return np.fromfile('eng/'+s.o,'f4').reshape(-1,2)
import librosa
MB=librosa.filters.mel(sr=sr0,n_fft=1024,n_mels=44,fmin=70,fmax=9000).astype('f4');HW=np.hanning(720).astype('f4')
def pic(m,t):
    o=align(m,t)-480;s=m[o:o+480+int(.215*sr0)+720].astype('f4');F=np.lib.stride_tricks.sliding_window_view(s,720)[::192]*HW
    return 10*np.log10((abs(np.fft.rfft(F,1024))**2)@MB.T+1e-9)
def nrm(p): return np.clip(p-np.sort(p.ravel())[-12:].mean(),-55,6)
RP=[np.mean([nrm(pic(m[:,c],t)) for c in(0,1)],0) for m,t,p in UN];TT=[t for t,p in UM]
def cost(x):
    c=0
    for r,t in zip(RP,TT):
        q=np.mean([nrm(pic(x[:,k],t)) for k in(0,1)],0);n=min(len(q),len(r));w=np.clip((r[:n]+58)/45,.12,1);c+=(w*np.minimum(abs(q[:n]-r[:n]),22)).sum()/w.sum()
    return c/len(RP)
un=lambda z:lo+(hi-lo)*(1/(1+np.exp(-z)))
inv=lambda k:np.log((k-lo)/(hi-k))
if __name__=='__main__':
    n=int(sys.argv[1]);S=[Srv(0),Srv(1)];k0=np.loadtxt('eng/palm13.txt') if os.path.exists('eng/palm13.txt') else K0
    k0=np.clip(k0,lo+.02*(hi-lo),hi-.02*(hi-lo));print('start',cost(S[0].run(k0)))
    es=cma.CMAEvolutionStrategy(inv(k0),.45,{'popsize':14,'verbose':-9,'seed':int(sys.argv[2]) if len(sys.argv)>2 else 1})
    bf=1e9
    for g in range(n):
        Z=es.ask();
        with ThreadPoolExecutor(2) as ex: r=list(ex.map(lambda i:[cost(S[i].run(un(z))) for z in Z[i::2]],(0,1)))
        c=np.empty(len(Z));c[0::2]=r[0];c[1::2]=r[1];es.tell(Z,c)
        if g%15==0: print(g,round(es.best.f,3),flush=True)
        if es.best.f<bf: bf=es.best.f;np.savetxt('eng/palm_new.txt',un(es.best.x)[None],fmt='%g')
    k=un(es.best.x);print('best',es.best.f);print(dict(enumerate(k.round(3))))
