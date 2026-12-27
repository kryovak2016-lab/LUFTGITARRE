import numpy as np
rng=np.random.default_rng(8);ev=[];ctl=[]
def n(t,d,p,v): ev.append((t,1,p,float(np.clip(v,.2,1))));ev.append((t+d,0,p,0))
MUTE,OPEN,RING=25,24,30
OD=.119/.5
n(.01,.03,MUTE,1);t=.2;s=.268
for p,a in zip((57,60,64,59,62,59,60,57, 60,64,59,62,59,60,57,45),(.9,.74,.8,.85,.78,.72,.82,.9,.74,.8,.85,.78,.72,.8,.86,.92)): n(t,s*.95,p,a+rng.uniform(-.05,.05));t+=s
a1=t+.5;t=a1
for p in (40,45,48,52,57,60,64,69): n(t,.55,p,.85);t+=.66
a2=t+.35;t=a2;s=60/118/2
# groove: muted eighths with open accents, then an open bar
def bar(root,ac):
    global t
    for i in range(8):
        if i in ac:
            n(t-.04,.02,OPEN,1);ctl.append(('d',t-.03,OD))
            for p in ac[i]: n(t,s*.95,p,.82)
        else:
            n(t-.04,.02,MUTE,1);ctl.append(('d',t-.03,1));n(t,s*.9,root,[.92,.68,.76,.7,.88,.7,.78,.7][i]+rng.uniform(-.05,.05))
        t+=s
bar(45,{3:(57,60,64),6:(57,60,64)});bar(45,{3:(57,60,64),6:(59,62,64)});bar(41,{3:(57,60,65),6:(57,60,65)});bar(43,{3:(55,59,62),6:(55,59,62)})
a3=t;n(t-.04,.02,OPEN,1);ctl.append(('d',t-.03,OD));n(t-.02,3.4,RING,1)
for i,p in enumerate((45,52,57,60,64,60)): n(t+i*s*(1 if i<5 else 1),s*.9,p,(.86,.66,.7,.74,.84,.62)[i])
end=t+4.4
with open('eng/ex4.txt','w') as f:
    f.write(f'118 {end}\n');[f.write('n %f %d %d %f\n'%e) for e in ev];[f.write('%s %f %f\n'%c) for c in ctl]
print('Abschnitte',[round(v,1) for v in (0,a1,a2,a3,end)])
