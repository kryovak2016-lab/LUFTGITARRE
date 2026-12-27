import numpy as np,subprocess,cma,sys,shutil,os
from concurrent.futures import ThreadPoolExecutor
import ab
from ab import load,ph,vel,align
import ftab
table=lambda x,w,h:ftab.table(x,ph,w,h,align)
K0=np.array([700,6,3700,9,1.1,.155,.55,.6,4700,.9,800,0,160,0, 85,118,80,58,30,24, 1,1,1,1.2,.9,1.1,1.55,.115,.016,1500,0,.55])
lo=np.array([250,-3,2200,0,.5,.12,.05,.1,2800,.5,350,-9,90,-9, 120,30,20,12,10,7, .5,.5,.5,.4,.3,.3,.8,.01,.003,1100,-9,.0])
hi=np.array([2200,16,5200,18,2.5,.25,.95,2.2,7000,1.6,1100,9,260,8, 700,150,120,90,80,60, 1.8,1.8,1.8,2.4,3,3,2.2,.3,.06,3000,10,1.2])
W=lambda p:p==52
H=lambda p:p>52
ref=load('muted.wav');RT=[table(ref,W,20),table(ref,H,16)]
with open('eng/ab.txt','w') as f:
    f.write('124 5.0\nn 0.05 1 25 1\nn 0.1 0 25 0\n')
    for t,p in ph: f.write(f'n {t-.02} 1 {p} {vel(p)}\nn {t+.2} 0 {p} 0\n')
import soundfile as sf
U=sf.read('ref/Unbenannt 1.wav')[0]
UN=[(7.736,40),(9.0,45),(10.027,48),(11.088,52),(12.075,57),(13.053,60),(14.021,64),(15.003,69),(.509,57),(1.008,64),(1.525,60),(2.053,62),(2.557,59)]
UM=[(5.3+i*.4,p) for i,(t,p) in enumerate(UN)]
with open('eng/ab.txt','r+') as f:
    L=f.read().replace('124 5.0','124 10.7');f.seek(0);f.write(L)
    for t,p in UM: f.write(f'n {t-.02} 1 {p} .85\nn {t+.33} 0 {p} 0\n')
grp=[(40,48),(49,58),(59,70)]
RU=[ftab.table(U,UN,lambda p,g=g:g[0]<=p<=g[1],12,align) for g in grp]
class Srv:
    def __init__(s,i): s.o=f'fit{i}.raw';s.p=subprocess.Popen(['./ren','serve','ab.txt',s.o],cwd='eng',stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
    def run(s,k): s.p.stdin.write(' '.join('%g'%v for v in k)+'\n');s.p.stdin.flush();s.p.stdout.readline();return np.fromfile('eng/'+s.o,'f4').reshape(-1,2)
def cost(x):
    c=0
    for r,(w,h) in zip(RT,((W,20),(H,16))):
        m=table(x,w,h);wt=np.clip((r+58)/40,.08,1)*np.array([1.6,1.6,1.3,1.1,1,.9,.8,.6,.45])[:,None]
        d=np.clip(m,-62,9)-np.clip(r,-62,9);c+=(wt*np.minimum(abs(d),14)**1.5).sum()/wt.sum()
    for r,g in zip(RU,grp):
        m=ftab.table(x,UM,lambda p:g[0]<=p<=g[1],12,align);wt=np.clip((r+58)/40,.08,1)*np.array([1.4,1.4,1.3,1.2,1.1,1,.9,.8,.6])[:,None]*np.array([2.2,1.6,1.2]+[1]*9)
        d=np.clip(m,-60,9)-np.clip(r,-60,9);c+=.7*(wt*np.minimum(abs(d),14)**1.5).sum()/wt.sum()
    return c
un=lambda z:lo+(hi-lo)*(1/(1+np.exp(-z)))
inv=lambda k:np.log((k-lo)/(hi-k))
if __name__=='__main__':
    n=int(sys.argv[1]);S=[Srv(0),Srv(1)];k0=np.loadtxt('eng/tone.txt') if os.path.exists('eng/tone.txt') else K0
    k0=np.clip(k0,lo+.02*(hi-lo),hi-.02*(hi-lo));print('start',cost(S[0].run(k0)))
    es=cma.CMAEvolutionStrategy(inv(k0),.45,{'popsize':18,'verbose':-9,'seed':5})
    bf=1e9
    for g in range(n):
        Z=es.ask();
        with ThreadPoolExecutor(2) as ex: r=list(ex.map(lambda i:[cost(S[i].run(un(z))) for z in Z[i::2]],(0,1)))
        c=np.empty(len(Z));c[0::2]=r[0];c[1::2]=r[1];es.tell(Z,c)
        if g%15==0: print(g,round(es.best.f,2),flush=True)
        if es.best.f<bf: bf=es.best.f;np.savetxt('eng/tone_new.txt',un(es.best.x)[None],fmt='%g')
    k=un(es.best.x);print('best',es.best.f);print(dict(enumerate(k.round(3))))
