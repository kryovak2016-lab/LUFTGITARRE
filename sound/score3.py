from ab import ph
import numpy as np
rng=np.random.default_rng(3);ev=[]
def n(t,d,p,v): ev.append((t,1,p,v));ev.append((t+d,0,p,0))
n(.01,.03,25,1)
for t,p in ph: n(t+.1,.2,p,(.86 if p!=52 else .76)+rng.uniform(-.06,.06))
t0=5.4
for i,p in enumerate((40,45,48,52,57,60,64,69)): n(t0+i*.62,.5,p,.85)
t1=t0+8*.62+.5; n(t1-.1,.03,24,1)
s=.262
A=[46,53,58,61,60,58,53,58, 44,51,56,60,58,56,51,56, 42,49,54,58,56,54,49,54, 44,51,56,60,63,60,56,51]
for b in range(4):
    n(t1+b*8*s-.05,8*s-.06,30,1)
    for i in range(8): n(t1+(b*8+i)*s,s*.9,A[b*8+i],[.85,.6,.68,.8,.66,.62,.58,.55][i]+rng.uniform(-.05,.05))
t2=t1+32*s+.2
for p in (46,53,58,61,65): n(t2,2.6,p,.8)
t3=t2+3.0
for i,(p,d) in enumerate(((58,.7),(60,.7),(61,.7),(65,1.6))): n(t3+[0,.85,1.7,2.55][i],d,p,.82)
end=t3+2.55+2.4;D=f'd {t1-.3} .06\n'
open('eng/ex3.txt','w').write(f'124 {end}\n'+''.join('n %f %d %d %f\n'%e for e in ev)+f'v {t3+3.0} .22\nv {t3+4.1} 0\n'+D)
print('Abschnitte',[round(v,1) for v in (0,t0,t1,t2,t3,end)])
