"""Everything that is painted by numbers: the cloth of the cabinet, flamed maple, ebony, pearl, tortoiseshell, the room that the lacquer mirrors. Linear colours, places in panel units / 100"""
import numpy as np, cv2, math
from scipy import ndimage as nd
pi=math.pi
st=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((np.asarray(x,'f4')-a)/(b-a),0,1))
def field(shape,cx,cy,seed,oct=4,ro=.5):      # smooth noise around 0, spread about 1; cx, cy = size of its biggest lumps in pixels
    r=np.random.default_rng(seed); h,w=shape; z=np.zeros(shape,'f4'); a=1.; n=0.
    for _ in range(oct):
        gx,gy=max(3,int(w/cx)+4),max(3,int(h/cy)+4); g=r.normal(size=(gy,gx)).astype('f4'); mx,my=np.meshgrid((np.arange(w)/cx+1).astype('f4'),(np.arange(h)/cy+1).astype('f4')); z+=a*cv2.remap(g,mx,my,cv2.INTER_CUBIC,borderMode=cv2.BORDER_REFLECT); n+=a*a; a*=ro; cx=max(cx/2,1.); cy=max(cy/2,1.)
    return z/math.sqrt(n)*1.35
def lines(shape,n,L,seed,ang=.03,w=1,lo=.2,shift=4):
    r=np.random.default_rng(seed); z=np.zeros(shape,'f4'); h,wd=shape
    for _ in range(n): x,y=r.uniform(0,wd),r.uniform(0,h); l=L*r.uniform(.25,1.6); a=r.normal(0,ang); cv2.line(z,(int(x*16),int(y*16)),(int((x+l*math.cos(a))*16),int((y+l*math.sin(a))*16)),float(r.uniform(lo,1)),w,cv2.LINE_AA,shift)
    return z
lerp=lambda a,b,t:np.asarray(a,'f4')*(1-t[...,None])+np.asarray(b,'f4')*t[...,None]
def ramp(t,stops): x=[s[0] for s in stops]; return np.stack([np.interp(t,x,[s[1][i] for s in stops]) for i in range(3)],-1).astype('f4')

CORD=dict(K=(.0100,.0088,.0078),B=(.0240,.0170,.0110),A=(.250,.145,.044),S=(.150,.138,.115))
def grill(X,Y,ppu,t=.047,seed=5):
    """the cloth in front of the speakers: thick cords, plain weave, now and then one of brass or silver. -> colour, height, how much metal"""
    W='KBKAKBKKBKKBKKBK'; V='KKBKKBKKBKSKKBKK'; r=np.random.default_rng(seed); sh=X.shape; X=X+.10*t*field(sh,.8*ppu,.8*ppu,seed,2); Y=Y+.10*t*field(sh,.8*ppu,.8*ppu,seed+1,2)
    x,y=X/t+4000,Y/t+4000; i,j=np.floor(x).astype('i4'),np.floor(y).astype('i4'); fx,fy=x-i-.5,y-j-.5; up=((i+j)%2)==0; cw,cv=np.array([CORD[c] for c in W],'f4'),np.array([CORD[c] for c in V],'f4'); mw,mv=np.array([c in'AS' for c in W],'f4'),np.array([c in'AS' for c in V],'f4'); own=r.uniform(.72,1.28,9000).astype('f4'); th=r.uniform(.86,1.10,9000).astype('f4')
    c=np.where(up[...,None],cw[i%16]*own[i%9000][...,None],cv[j%16]*own[(j+4321)%9000][...,None]); me=np.where(up,mw[i%16],mv[j%16]); ac=np.where(up,fx/th[i%9000],fy/th[(j+99)%9000]); al=np.where(up,fy,fx); h=np.sqrt(np.clip(1-(ac/.56)**2,0,1))*(.50+.50*np.cos(al*pi*1.15)); tw=np.sin((al*2.1+ac*2.6)*2*pi)
    fib=field(sh,.012*ppu,.012*ppu,seed+5,2,.6); c=c*(.30+.80*h)[...,None]*(1+.16*tw+.10*fib)[...,None]; return c,h*(1+.05*tw)+.03*fib,me
def flame(X,Y,ppu,seed=3):
    """maple with a tiger's stripes, stained dark green, black towards the edge. X along the grain. -> colour, height, figure 0..1"""
    sh=X.shape; f=lambda a,b,s,o=4,r=.5:field(sh,a*ppu,b*ppu,seed*100+s,o,r); w=X*1.0+.085*f(1.5,1.3,1,3)+.026*f(.42,.38,2,3)+.13*Y*np.sin(X*.33+.6); p=w/.200+.75*f(2.6,2.4,3,2); a=.5+.5*np.sin(2*pi*p); a=a**1.35; two=.5+.5*np.sin(2*pi*(p*2.13+.3*f(.6,.3,4,2))); am=np.clip(.62+.30*f(2.6,1.3,5,3),.12,1.); fig=np.clip(a*am*.86+.20*two*am+.10*f(.10,.45,6,3),0,1)
    fib=f(1.1,.010,7,3,.7); por=lines(sh,int(sh[0]*sh[1]/ppu**2*120),.10*ppu,seed+1,.02)*.5; gr=f(3.6,.12,8,4,.6); v=np.clip(.10+.84*fig+.022*fib+.07*gr-.05*por,0,1); c=ramp(v,[(0,(.0016,.0040,.0034)),(.30,(.0085,.0290,.0235)),(.62,(.0270,.1050,.0800)),(.85,(.0640,.2050,.1500)),(1,(.1300,.3200,.2250))]); return c,.5+.05*fib-.12*por+.04*gr,fig
def ebony(X,Y,ppu,seed=2):
    """a fingerboard, played for years: X along the strings"""
    sh=X.shape; f=lambda a,b,s,o=4,r=.5:field(sh,a*ppu,b*ppu,seed*100+s,o,r); st1=f(3.2,.055,1,5,.65); st2=f(1.3,.016,2,3,.7); po=lines(sh,int(sh[0]*sh[1]/ppu**2*330),.075*ppu,seed+1,.012); po=np.maximum(po,lines(sh,int(sh[0]*sh[1]/ppu**2*260),.035*ppu,seed+2,.012)*.7); pa=f(1.4,.7,3,3); v=np.clip(.42+.17*st1+.10*st2+.07*pa,0,1); c=ramp(v,[(0,(.0042,.0043,.0052)),(.40,(.0115,.0118,.0138)),(.70,(.0270,.0270,.0295)),(1,(.0680,.0640,.0620))]); c=lerp(c,(.0022,.0021,.0022),np.clip(po*.75,0,1)); return c,.55+.06*st2-.30*po+.04*st1,np.clip(.5+.16*pa+.2*po,0,1)
def pearl(X,Y,ppu,seed=1,k=1.):
    """mother of pearl: broad folds that shimmer, clouds, a fine grain. -> colour, folds"""
    sh=X.shape; f=lambda a,b,s,o=4,r=.5:field(sh,a*k*ppu,b*k*ppu,seed*100+s,o,r); p=X/k*.55+Y/k*1.05+.62*f(1.05,.62,1,2)+.045*f(.16,.12,2,2); a=.5+.5*np.sin(2*pi*p); a=a**1.5; b=.5+.5*np.sin(2*pi*(p*.63+.45*f(1.1,.8,3,2)+.3)); cl=np.clip(.5+.33*f(.9,.6,5,3),0,1); fi=lines(sh,int(sh[0]*sh[1]/ppu**2*160),.12*ppu,seed+7,.35)*.5; base=np.array([.64,.625,.575],'f4'); c=base*(.66+.30*a+.22*cl-.05*fi)[...,None]; tint=np.stack([.070*np.cos(2*pi*b),.052*np.cos(2*pi*(b+.36)),.090*np.cos(2*pi*(b+.68))],-1); return np.clip(c*(1+tint*1.6),0,1),np.clip(.35+.45*a+.25*cl,0,1)
def tortoise(X,Y,ppu,seed=1):
    sh=X.shape; f=lambda a,s,o=4,r=.55:field(sh,a*ppu,a*ppu,seed*100+s,o,r); a=.42+.24*f(.34,1,3,.5)+.07*f(.09,2,3); v=st(.18,1.05,a); return ramp(v,[(0,(.0042,.0016,.0009)),(.35,(.0300,.0082,.0022)),(.65,(.150,.043,.0070)),(1,(.420,.165,.028))]),v
def room(n=1100,h=800):
    """what lacquer and gold see: a dark room, a window with bars, a row of small lamps far away, a warm lampshade. n x h over X -15..15, Y -8..14 (first row = Y 14)"""
    y,x=np.mgrid[0:h,0:n].astype('f4'); X=x/n*30-15; Y=14-y/h*22; z=np.zeros((h,n,3),'f4'); base=.010+.022*np.exp(-((X+7)/7)**2-((Y-9)/6)**2); z+=base[...,None]*np.array([.80,.92,1.1],'f4')
    def soft(a,s): return cv2.GaussianBlur(a.astype('f4'),(0,0),s)
    u=X+.42*Y; wi=((u>-6.4)&(u<-1.7)&(Y>3.2)&(Y<12.6)).astype('f4'); wi[(np.abs(u+4.05)<.16)|(np.abs(Y-6.3)<.13)|(np.abs(Y-9.4)<.13)]=.04; gra=np.clip((Y-1.)/11,0,1)*np.clip(1.15-(u+6.4)/9,0,1); z+=(soft(wi,5)*gra*.85)[...,None]*np.array([1.,.965,.92],'f4')
    bx=np.exp(-(((X+11.6)/1.55)**2+((Y-12.2)/1.35)**2)**3); z+=(soft(bx,7)*9.)[...,None]*np.array([1.,.96,.90],'f4')
    la=np.exp(-(((X-9.2)/2.0)**2+((Y-8.5)/1.2)**2)**2); z+=(soft(la,8)*.55)[...,None]*np.array([1.,.66,.34],'f4'); r=np.random.default_rng(4); bo=np.zeros((h,n,3),'f4')
    for _ in range(46): cx,cy=r.uniform(-14,14),r.uniform(-6,3.2); c=np.array([[1,.60,.28],[1,.80,.55],[.45,.75,1.],[.40,1.,.75]][r.integers(0,4)])*r.uniform(.05,.32); cv2.circle(bo,(int((cx+15)/30*n),int((14-cy)/22*h)),int(r.uniform(3,10)),tuple(float(v) for v in c),-1,cv2.LINE_AA)
    return np.clip(z+cv2.GaussianBlur(bo,(0,0),2.2),0,4)
