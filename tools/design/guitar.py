# 3D model of the guitar, top view. Coordinates: picture points, x right, y down; 100 points = 1 unit.
# python3 guitar.py WIDTH SAMPLES OUT.png 100,110,1975,860 neon=0|1 sel=0..4   (3000 40 for the plugin; the switch alone: 208 wide, 470,690,600,790)
import bpy,math,sys,random
import numpy as np
from scipy.interpolate import splprep,splev
from scipy.ndimage import distance_transform_edt,gaussian_filter
from PIL import Image,ImageDraw
random.seed(4);np.random.seed(4)
W=int(sys.argv[1]) if len(sys.argv)>1 else 1000; SPP=int(sys.argv[2]) if len(sys.argv)>2 else 48; OUT=sys.argv[3] if len(sys.argv)>3 else 'guitar.png'
X0,Y0,X1,Y1=[float(v) for v in (sys.argv[4].split(',') if len(sys.argv)>4 else (100,110,1975,860))]
OPT=dict(a.split('=') for a in sys.argv[5:]);NEON=float(OPT.get('neon',0));SEL=int(OPT.get('sel',1))      # neon: how bright the sign is; sel: the pickup switch, 0 neck .. 4 bridge
bpy.ops.wm.read_factory_settings(use_empty=True); S=bpy.context.scene; C=bpy.data.collections.new('g');S.collection.children.link(C)
P=lambda x,y,z=0:(x/100,-y/100,z)
def link(o): C.objects.link(o); return o
# ---------- materials
def mat(name,col,rough=.4,metal=0,coat=0,coatr=.03,spec=.5,sss=0):
    m=bpy.data.materials.new(name);m.use_nodes=True;b=m.node_tree.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=(*col,1);b.inputs['Roughness'].default_value=rough;b.inputs['Metallic'].default_value=metal
    b.inputs['Coat Weight'].default_value=coat;b.inputs['Coat Roughness'].default_value=coatr;b.inputs['Specular IOR Level'].default_value=spec
    if sss: b.inputs['Subsurface Weight'].default_value=sss;b.inputs['Subsurface Radius'].default_value=(.03,.025,.015);b.inputs['Subsurface Scale'].default_value=.6
    return m
def lin(h): return tuple(((int(h[i:i+2],16)/255+.055)/1.055)**2.4 if int(h[i:i+2],16)>10 else int(h[i:i+2],16)/255/12.92 for i in(0,2,4))
def nodes(m): return m.node_tree.nodes,m.node_tree.links,m.node_tree.nodes['Principled BSDF']
def wear(m,scale,lo,hi,bump=0,bscale=60,stretch=(1,1,1)):  # uneven gloss: wiped lacquer, touched metal
    N,L,b=nodes(m);t=N.new('ShaderNodeTexCoord');mp=N.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=stretch;L.new(t.outputs['Object'],mp.inputs[0]);n=N.new('ShaderNodeTexNoise');n.inputs['Scale'].default_value=scale;n.inputs['Detail'].default_value=8;n.inputs['Roughness'].default_value=.62;L.new(mp.outputs[0],n.inputs['Vector'])
    r=N.new('ShaderNodeMapRange');r.inputs['From Min'].default_value=.35;r.inputs['From Max'].default_value=.7;r.inputs['To Min'].default_value=lo;r.inputs['To Max'].default_value=hi;L.new(n.outputs[0],r.inputs[0]);L.new(r.outputs[0],b.inputs['Roughness'])
    if bump:
        n2=N.new('ShaderNodeTexNoise');n2.inputs['Scale'].default_value=bscale;n2.inputs['Detail'].default_value=4;L.new(mp.outputs[0],n2.inputs['Vector']);bp=N.new('ShaderNodeBump');bp.inputs['Strength'].default_value=bump;bp.inputs['Distance'].default_value=.004;L.new(n2.outputs[0],bp.inputs['Height']);L.new(bp.outputs[0],b.inputs['Normal'])
black=mat('lack',(.0035,.0034,.004),.07,0,1,.015);wear(black,2.2,.05,.13)
mint=mat('mint',lin('bfdcc6'),.30,0,.25,.12);wear(mint,3,.24,.40,.05,220)
ply=mat('ply',(.012,.012,.012),.4)
cream=mat('creme',lin('dcd6ae'),.34,0,.15,.15,sss=.12);wear(cream,6,.28,.46,.06,150)
gold=mat('gold',(.86,.56,.17),.17,1);wear(gold,20,.10,.22,.02,140)
goldw=mat('goldw',(.80,.52,.17),.30,1);wear(goldw,26,.20,.32,.02,160)
steel=mat('stahl',(.55,.56,.58),.24,1);wear(steel,12,.16,.38)
pole=mat('pol',(.24,.25,.27),.30,1);wear(pole,18,.22,.5,.10,120)
nick=mat('nickel',(.62,.60,.55),.22,1)
hole=mat('loch',(.004,.004,.004),.7)
ink=mat('druck',lin('9c5c34'),.5)
felt=mat('tuch',(.004,.0045,.007),.95)
wood=mat('ahorn',(1,1,1),.30,0,.8,.10)
N,L,b=nodes(wood);tc=N.new('ShaderNodeTexCoord')
def ntex(scale,st,det=6,dist=0):
    mp=N.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=st;L.new(tc.outputs['Object'],mp.inputs[0]);n=N.new('ShaderNodeTexNoise');n.inputs['Scale'].default_value=scale;n.inputs['Detail'].default_value=det;n.inputs['Distortion'].default_value=dist;L.new(mp.outputs[0],n.inputs['Vector']);return n.outputs[0]
def ramp(src,a,ca,z,cz):
    r=N.new('ShaderNodeValToRGB');r.color_ramp.elements[0].position=a;r.color_ramp.elements[0].color=(*ca,1);r.color_ramp.elements[1].position=z;r.color_ramp.elements[1].color=(*cz,1);L.new(src,r.inputs[0]);return r.outputs[0]
def mul(a,b_,f):
    x=N.new('ShaderNodeMix');x.data_type='RGBA';x.blend_type='MULTIPLY';x.inputs[0].default_value=f;L.new(a,x.inputs[6]);L.new(b_,x.inputs[7]);return x.outputs[2]
c1=ramp(ntex(1.6,(.35,5,1),7,.6),.32,lin('dcbb85'),.68,lin('f2dfb8'))
c2=ramp(ntex(5,(.5,26,1),8,.3),.35,(.74,.64,.50),.60,(1,1,1)); c3=ramp(ntex(7,(7,1.2,1),4,1.5),.3,(.80,.74,.64),.7,(1.06,1.04,1.0)); c4=ramp(ntex(30,(1,30,1),3),.52,(1,1,1),.75,(.55,.42,.28))
L.new(mul(mul(mul(c1,c2,.42),c3,.45),c4,.30),b.inputs['Base Color'])
# ---------- shapes
def spline(pts,n=700,closed=True,s=0):
    p=np.array(pts,float); 
    if closed:p=np.vstack([p,p[:1]])
    t,_=splprep(p.T,s=s,per=closed);u=np.linspace(0,1,n,endpoint=not closed);return np.array(splev(u,t)).T
def mixed(segs,n=80): # list of point lists, each smooth, joined with corners
    o=[]
    for q in segs: o.append(spline(q,n,False) if len(q)>3 else np.array(q,float))
    return np.vstack(o)
def height(poly,fn,m,step=2.,ss=4,pad=6,name='h'):  # height field over a smooth outline
    x0,y0=poly.min(0)-pad;x1,y1=poly.max(0)+pad;k=ss/step if ss else 1;k=2.0
    w,h=int((x1-x0)*k),int((y1-y0)*k);im=Image.new('L',(w*3,h*3));ImageDraw.Draw(im).polygon([((a-x0)*k*3,(b_-y0)*k*3) for a,b_ in poly],fill=255);a=np.asarray(im)>127
    d=(distance_transform_edt(a)-distance_transform_edt(~a))/(3*k);d=gaussian_filter(d.astype('f4'),1.6)
    xs=np.arange(x0,x1,step);ys=np.arange(y0,y1,step);XX,YY=np.meshgrid(xs,ys);iy=np.clip(((YY-y0)*k*3).astype(int),0,h*3-1);ix=np.clip(((XX-x0)*k*3).astype(int),0,w*3-1);D=d[iy,ix]
    Z=fn(D,XX,YY);keep=D>-1.2;idx=-np.ones(D.shape,int);idx[keep]=np.arange(keep.sum());
    # pull the outer row onto the outline for a clean edge
    V=np.stack([XX/100,-YY/100,Z],-1)[keep]
    q=np.stack([idx[:-1,:-1],idx[1:,:-1],idx[1:,1:],idx[:-1,1:]],-1).reshape(-1,4);q=q[(q>=0).all(1)]
    me=bpy.data.meshes.new(name);me.from_pydata(V.tolist(),[],q.tolist());me.polygons.foreach_set('use_smooth',[True]*len(q));me.materials.append(m);return link(bpy.data.objects.new(name,me))
def slab(poly,z0,z1,m,bev=.02,off=0,name='s',res=4):
    cu=bpy.data.curves.new(name,'CURVE');cu.dimensions='2D';cu.fill_mode='BOTH';cu.extrude=max(1e-4,(z1-z0)/2-bev);cu.bevel_depth=bev;cu.bevel_resolution=res;cu.offset=off/100-bev
    sp=cu.splines.new('POLY');a=np.array(poly);area=np.sum(a[:,0]*np.roll(a[:,1],-1)-np.roll(a[:,0],-1)*a[:,1]);a=a if area<0 else a[::-1]
    sp.points.add(len(a)-1);[setattr(sp.points[i],'co',(q[0]/100,-q[1]/100,0,1)) for i,q in enumerate(a)];sp.use_cyclic_u=True;cu.materials.append(m);o=link(bpy.data.objects.new(name,cu));o.location.z=(z0+z1)/2;return o
def lathe(x,y,prof,m,seg=96,rot=0,name='l',ridges=None):
    V=[];F=[];n=len(prof)
    for r,z in prof:
        for k in range(seg):
            a=2*math.pi*k/seg;rr=r
            if ridges and ridges[0]<=z<=ridges[1]: rr=r-(ridges[2] if k%2 else 0)
            V.append((rr/100*math.cos(a),rr/100*math.sin(a),z))
    for i in range(n-1):
        for k in range(seg): F.append((i*seg+k,i*seg+(k+1)%seg,(i+1)*seg+(k+1)%seg,(i+1)*seg+k))
    F.append(tuple((n-1)*seg+k for k in range(seg)))
    me=bpy.data.meshes.new(name);me.from_pydata(V,[],F);me.polygons.foreach_set('use_smooth',[True]*len(F));me.materials.append(m);o=link(bpy.data.objects.new(name,me));o.location=P(x,y);o.rotation_euler.z=rot
    md=o.modifiers.new('e','EDGE_SPLIT');md.split_angle=math.radians(38);return o
def box(x,y,z,w,h,d,m,bev=.02,rot=0,tilt=0):
    bpy.ops.mesh.primitive_cube_add(size=1);o=bpy.context.object;S.collection.objects.unlink(o);link(o);o.scale=(w/100,h/100,d);o.location=P(x,y,z);bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o;bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);o.rotation_euler=(0,tilt,rot);md=o.modifiers.new('b','BEVEL');md.width=bev;md.segments=4;o.data.materials.append(m);[setattr(p,'use_smooth',True) for p in o.data.polygons];wn=o.modifiers.new('n','WEIGHTED_NORMAL');return o
def tube(pts,r,m,name='t',res=6):
    cu=bpy.data.curves.new(name,'CURVE');cu.dimensions='3D';cu.bevel_depth=r/100;cu.bevel_resolution=res;sp=cu.splines.new('POLY');sp.points.add(len(pts)-1)
    for i,q in enumerate(pts): sp.points[i].co=(*P(*q),1)
    sp.use_smooth=True;cu.use_fill_caps=True;cu.materials.append(m);return link(bpy.data.objects.new(name,cu))
def screw(x,y,z,r=7.6,m=gold,slot=False):
    pr=[(r,z),(r,z+.012)]+[(r*math.cos(a),z+.012+.038*math.sin(a)) for a in np.linspace(.15,1.35,9)];lathe(x,y,pr,m,48)
    a=random.uniform(0,math.pi)
    for k in range(1 if slot else 2): box(x,y,z+.043,r*(1.9 if slot else 1.25),r*(.26 if slot else .24),.028,hole if slot else dgold,.002,a+k*math.pi/2)
dgold=mat('goldtief',(.10,.055,.012),.45,1)
# ---------- body
body=spline([(27,560),(30,430),(50,305),(95,195),(165,105),(238,54),(310,39),(390,56),(470,96),(560,142),(650,182),(740,207),(820,211),(900,196),(980,167),(1060,149),(1130,151),(1192,168),(1240,196),(1256,226),(1236,248),(1170,256),(1105,282),(1050,330),(1016,392),(1002,470),(985,560),(930,622),(912,690),(935,745),(980,781),(1030,804),(1060,836),(1040,868),(980,884),(900,874),(800,852),(700,845),(600,857),(500,880),(400,896),(300,892),(200,864),(110,803),(56,725),(33,645)],1600)
la,lb=np.array((410.,66.)),np.array((46.,500.));dv=(lb-la)/np.linalg.norm(lb-la);nv=np.array((dv[1],-dv[0]));nv=nv if nv@(np.array((0,0))-la)>0 else -nv
AJ=math.atan2(640-778,292-163);CA,SA=math.cos(AJ),math.sin(AJ)
def fbody(D,X,Y):
    R=36.;t=np.clip(D,0,R);z=np.sqrt(np.maximum(0,R*R-(R-t)**2))-R;z=np.where(D<0,-R-30*np.minimum(1,-D),z)
    s=(X-la[0])*nv[0]+(Y-la[1])*nv[1];w=9.;sp=w*np.logaddexp(0,(s-4)/w);u=(X-231.)*CA+(Y-706.)*SA;v=-(X-231.)*SA+(Y-706.)*CA;hole_=((u+4)/80)**2+(v/33)**2<1;return np.where(hole_,-.9,(z-.34*sp)/100)
height(body,fbody,black,2.0,name='body')
# ---------- pickguard, three layers
gp=mixed([[(403,374),(404,335),(430,302),(470,282),(520,277),(570,285),(630,313),(690,346),(750,366),(820,375),(900,373),(962,366)],[(966,366),(985,369),(997,381),(997,397),(990,412)],[(990,412),(975,437),(960,470)],[(960,470),(930,560),(905,588)],[(905,588),(882,622),(874,665),(881,710),(906,755),(950,790),(1000,816),(1019,825)],[(1019,825),(1027,835),(1021,848),(1004,853)],[(1004,853),(965,853),(920,843),(860,829),(780,793),(700,772),(620,773),(540,791),(460,821),(380,850),(320,862)],[(320,862),(285,859),(264,841),(260,820),(270,800)],[(270,800),(300,772),(335,740),(366,698),(383,650),(388,600),(388,574)],[(388,574),(431,574)],[(431,574),(440,374)]])
slab(gp,-.01,.022,mint,.008,4.4);slab(gp,.022,.042,ply,.004,2.6);slab(gp,.042,.078,mint,.016,0,res=6); G=.078
for x,y in ((425,338),(568,302),(701,357),(975,390),(873,602),(829,803),(989,833),(575,766),(437,815),(285,832),(403,590)):
    lathe(x,y,[(10.5,G+.0004),(8.5,G+.0008)],mint,48);screw(x,y,G-.008)
# ---------- pickups
def stadium(x0,y0,x1,y1,r,n=40):
    a=math.atan2(y1-y0,x1-x0);o=[]
    for c,(px,py) in ((a-math.pi/2,(x1,y1)),(a+math.pi/2,(x0,y0))):
        for t in np.linspace(0,math.pi,n): o.append((px+r*math.cos(c+t),py+r*math.sin(c+t)))
    return np.array(o)
pk=[((528,411),(490,551)),((668,421),(657,563)),((831,432),(820,575))]
for (tx,ty),(bx,by) in pk:
    s=stadium(tx,ty,bx,by,24);slab(s,G-.004,G+.003,hole,.001,1.6);slab(s,G-.03,G+.17,cream,.055,0,res=8)
    for k in range(6):
        f=k/5;x=tx+(bx-tx)*f;y=ty+(by-ty)*f;h=G+.17+(.030,.036,.044,.05,.034,.028)[k]
        lathe(x,y,[(8.8,G+.171),(8.0,G+.1715)],hole,40);lathe(x,y,[(7.6,G+.1),(7.6,h-.012),(6.6,h)],pole,48)
    ux,uy=(tx-bx),(ty-by);l=math.hypot(ux,uy);ux/=l;uy/=l;screw(tx+ux*33,ty+uy*33,G,7.4);screw(bx-ux*33,by-uy*33,G,7.4)
# ---------- knobs, selector
fnt=bpy.data.fonts.load('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf')
def text(s,x,y,z,size,m=ink,rot=0,sx=1):
    cu=bpy.data.curves.new('tx','FONT');cu.body=s;cu.font=fnt;cu.size=size/100;cu.align_x='CENTER';cu.align_y='CENTER';cu.extrude=.0006;cu.materials.append(m);o=link(bpy.data.objects.new('tx',cu));o.location=P(x,y,z);o.rotation_euler.z=rot;o.scale.x=sx;return o
def knob(x,y,label,val):
    z=G;pr=[(34.5,z+.005),(35,z+.03),(34,z+.045),(26.5,z+.135),(25,z+.15),(24.6,z+.16),(23.6,z+.37),(22.6,z+.395),(20.5,z+.408),(12,z+.402),(.5,z+.40)];lathe(x,y,pr,cream,180,ridges=(z+.155,z+.375,.75))
    lathe(x,y,[(36.5,z+.0005),(34,z+.001)],hole,64)
knob(473,627,'VOLUME',8);knob(410,729,'TONE',7);knob(327,812,'TONE',10)
slab(stadium(504,765,545,731,2.2),G-.002,G+.0012,hole,.0004)
screw(573,710,G,7.4);screw(485,778,G,7.4)
q=SEL/4;o=lathe(0,0,[(2.6,0),(2.6,.12),(5.0,.15),(6.4,.22),(7.8,.36),(8.0,.42),(6.8,.48),(4,.51),(.4,.52)],cream,64);o.location=P(543-37*q,733+31*q,G);tl=math.radians(20-40*q);o.rotation_euler=(tl*.64,tl*.77,0)
# ---------- bridge
bp=np.array([(331,369),(426,369),(434,372),(438,381),(430,566),(427,572),(421,574),(390,574),(387,578),(386,590),(381,594),(320,592),(316,587),(326,373)]);slab(bp,0,.115,goldw,.022,0,res=5);Bz=.115
lathe(351,565,[(12.5,Bz+.0006),(11.5,Bz+.002),(9.4,Bz-.0)],gold,48);lathe(351,565,[(9.6,Bz+.0012),(9,Bz+.0014)],hole,48)
sy=[400,428,456,485,513,541]
for k,y in enumerate(sy):
    dx=-(y-400)*.075;j=random.uniform(-1,1);x=384+dx+(3,1.5,4,-1,1,3)[k]
    box(x,y,Bz+.115,58,25.6,.15,goldw,.022,.0+.008*j,math.radians(random.uniform(-3.5,3.5)));box(x-24,y,Bz+.16,9,25,.20,gold,.02,.008*j)
    slab(stadium(x-9,y,x+7,y,5.4),Bz+.186,Bz+.1915,hole,.001)
    for q in (-1,1): lathe(x+21,y+q*7.4,[(4.6,Bz+.18),(4.6,Bz+.215),(3.7,Bz+.224),(2.2,Bz+.2245)],steel,32);lathe(x+21,y+q*7.4,[(2.2,Bz+.2250),(1.9,Bz+.2252)],hole,6)
    xs=x-29;xe=333+dx*.55;n=int(9*14);tube([(xe+(xs-xe)*i/n,y+5.2*math.cos(2*math.pi*i/14),Bz+.11+.052*math.sin(2*math.pi*i/14)) for i in range(n+1)],1.15,nick,'feder',3);tube([(xe-6,y,Bz+.11),(xs+4,y,Bz+.11)],2.6,gold,'schr')
    box(322+dx*.55,y,Bz+.11,4.5,11,.11,gold,.02)
for x,y in ((425,393),(418,553)): lathe(x,y,[(9,Bz-.01),(9,Bz+.03),(7.5,Bz+.05)],steel,48);box(x,y,Bz+.047,17,2.4,.02,hole,.001,random.uniform(0,3))
box(323.5,470,Bz+.08,5,204,.16,goldw,.02,-.069)
# ---------- neck
Ls=1797.;xs0=392.
def ny(x,f): # f 0..1 across the board
    a=436+(x-896)*.0735;b_=584+(x-896)*.0555;return a+(b_-a)*f
XE=2080
nk=np.vstack([spline([(897,436),(884,468),(878,510),(883,553),(893,584)],60,False),np.array([(XE,ny(XE,1)),(XE,ny(XE,0))])])
NZ=.36
def fneck(D,X,Y):
    f=(Y-ny(X,0))/(ny(X,1)-ny(X,0));R=5.;t=np.clip(D,0,R);e=(np.sqrt(np.maximum(0,R*R-(R-t)**2))-R)/100;return np.where(D<0,NZ-.35,NZ+e-.055*(2*f-1)**2)
def neck():      # rows along the board, so its edges are straight lines
    ed=[0,.35,.9,1.6,2.4,3.4,5];hl=spline([(897,436),(884,468),(878,510),(883,553),(893,584)],400,False);wd=148.
    fs=np.array([q/wd for q in ed]+list(np.linspace(.05,.95,40))+[1-q/wd for q in ed[::-1]]);us=np.array(ed+[7,10,15,22]+list(np.linspace(30,1200,90)));V=[];n=len(us)
    for f in fs:
        yy=436+f*148;xl=np.interp(yy,hl[:,1],hl[:,0]) if 436<yy<584 else (897 if f<.5 else 893);xx=xl+us;D=np.minimum(us,min(f,1-f)*wd);D=np.where((us<5)&(min(f,1-f)*wd<5),np.maximum(0,5-np.hypot(5-us.clip(0,5),5-min(5,min(f,1-f)*wd))),D);t=np.clip(D,0,5);e=(np.sqrt(np.maximum(0,25-(5-t)**2))-5)/100
        V+= [(x/100,-ny(x,f)/100,NZ+z-.055*(2*f-1)**2) for x,z in zip(xx,e)]
    F=[(i*n+j,(i+1)*n+j,(i+1)*n+j+1,i*n+j+1) for i in range(len(fs)-1) for j in range(n-1)]
    rim=[j for j in range(n-1,0,-1)]+[i*n for i in range(len(fs))]+[(len(fs)-1)*n+j for j in range(1,n)];b0=len(V);V+=[(V[k][0],V[k][1],-.05) for k in rim];F+=[(rim[i],rim[i+1],b0+i+1,b0+i) for i in range(len(rim)-1)]
    me=bpy.data.meshes.new('neck');me.from_pydata(V,[],F);me.polygons.foreach_set('use_smooth',[True]*len(F));me.materials.append(wood);me.update();return link(bpy.data.objects.new('neck',me))
neck()
for n in range(1,23):
    x=xs0+Ls*2**(-n/12)
    if x>XE-4: continue
    pts=[(x+ (f-.5)*-3.2,ny(x,0)-.6+(ny(x,1)-ny(x,0)+1.2)*f,NZ+.013-.055*(2*f-1)**2) for f in np.linspace(0,1,24)];tube(pts,3.1,steel,'bund')
    tube([(q[0],q[1],q[2]-.022) for q in pts],3.9,hole,'nut',2) if 0 else None
for a,b_ in ((20,21),(18,19),(16,17),(14,15),(11,12),(8,9)):
    x=xs0+Ls*(2**(-a/12)+2**(-b_/12))/2
    if x>XE: continue
    for f in ((.5,) if b_!=12 else (.27,.73)): lathe(x,ny(x,f),[(8.4,NZ-.02),(8.4,NZ-.055*(2*f-1)**2+.007),(8,NZ-.055*(2*f-1)**2+.0076)],ply,48)
# ---------- strings
wound=mat('umsponnen',(.60,.58,.54),.27,1);N2,L2,b2=nodes(wound);t2=N2.new('ShaderNodeTexCoord');wv=N2.new('ShaderNodeTexWave');wv.inputs['Scale'].default_value=16;L2.new(t2.outputs['Object'],wv.inputs[0]);bb=N2.new('ShaderNodeBump');bb.inputs['Strength'].default_value=.8;bb.inputs['Distance'].default_value=.004;L2.new(wv.outputs[0],bb.inputs['Height']);L2.new(bb.outputs[0],b2.inputs['Normal'])
rs=(1.95,1.6,1.25,.92,.78,.66)
for k in range(6):
    y0=sy[k];y1=472+(594-472)*k/5;yE=y1+(y1-y0)/(1300-384)*(XE-1300);tube([(376-(y0-400)*.075,y0,Bz+.17),(388-(y0-400)*.075,y0,Bz+.235),(400,y0+.4,Bz+.262),(XE,yE,NZ+.105)],rs[k],wound if k<3 else steel,'saite',5)
# ---------- traces of use: hair-thin pick marks beside the strings, a little dust between the parts
from matplotlib.path import Path as MP
gin=MP(gp);bin_=MP(body);kr=mat('kratzer',lin('d9ecdd'),.22);kr2=mat('kratzer2',lin('8fae98'),.5);st=mat('staub',(.42,.41,.38),.95)
busy=[(473,627,42),(410,729,42),(327,812,42)]+[(x_,y_,13) for x_,y_ in ((425,338),(568,302),(701,357),(975,390),(873,602),(829,803),(989,833),(575,766),(437,815),(285,832),(403,590))]
def free(x,y): return all(math.hypot(x-a,y-b)>r for a,b,r in busy) and not(312<x<440 and 365<y<598) and not any(abs(x-(tx+(bx-tx)*(y-ty)/(by-ty)))<34 and ty-48<y<by+48 for (tx,ty),(bx,by) in pk) and math.hypot((x-524)/40,(y-748)/34)>1
c_=0
while c_<34:
    x,y=random.gauss(700,85),random.choice((random.uniform(385,430),random.uniform(560,640)));l=random.uniform(6,30);a=random.gauss(-1.15,.35)
    if gin.contains_point((x,y),radius=-14) and free(x,y) and gin.contains_point((x+l*math.cos(a),y+l*math.sin(a)),radius=-14) and free(x+l*math.cos(a),y+l*math.sin(a)): tube([(x,y,G+.0004),(x+l*.5*math.cos(a+.06),y+l*.5*math.sin(a+.06),G+.0006),(x+l*math.cos(a),y+l*math.sin(a),G+.0004)],random.uniform(.10,.20),random.choice((kr,kr,kr2)),'kratzer',2);c_+=1
c_=0
while c_<150:
    x,y=random.uniform(120,1040),random.uniform(120,860);g_=gin.contains_point((x,y),radius=-8)
    if (g_ and free(x,y)) or (not g_ and not gin.contains_point((x,y),radius=8) and bin_.contains_point((x,y),radius=-60) and free(x,y) and math.hypot((x-231)/70,(y-706)/95)>1 and not(x>870 and 420<y<600)): lathe(x,y,[(random.uniform(.22,.62),(G if g_ else 0)+.001),(.2,(G if g_ else 0)+.006)],st,6);c_+=1
# ---------- jack plate (boat)
cj=np.array((231.,706.));aj=math.atan2(640-778,292-163);ca,sa=math.cos(aj),math.sin(aj)
el=np.array([(cj[0]+u*ca-v*sa,cj[1]+u*sa+v*ca) for u,v in [(100*math.cos(t),(41-5*math.cos(t))*math.sin(t)) for t in np.linspace(0,2*math.pi,300,endpoint=False)]])
def fj(D,X,Y):
    u=(X-cj[0])*ca+(Y-cj[1])*sa;v=-(X-cj[0])*sa+(Y-cj[1])*ca;R=8.;t=np.clip(D,0,R);z=(np.sqrt(np.maximum(0,R*R-(R-t)**2)))/100+.02
    q=np.sqrt(np.maximum(0,((u+6)/66)**2)+(v/25)**2)-1;in_=1/(1+np.exp(q*16));dish=.40*in_*np.clip(.35+.65*(u+62)/110,0,1);lip=.03*np.exp(-(q/.11)**2);return np.where(D<0,-.05,z-dish+lip)
height(el,fj,gold,1.0,name='jack')
jx,jy=cj[0]+34*ca,cj[1]+34*sa;lathe(jx,jy,[(13.5,-.24),(13.5,-.14),(12,-.12),(8.6,-.12)],nick,48);lathe(jx,jy,[(8.6,-.1195),(8,-.119)],hole,48)
for u in (84,-86): screw(cj[0]+u*ca,cj[1]+u*sa,.095,8)
# strap buttons
for x,y in ((14,440),): o=lathe(0,0,[(6,0),(4.5,.05),(4.5,.13),(9.5,.18),(9.5,.21),(6,.23)],gold,48);o.location=P(x+(8 if x<100 else -12),y,-.42);o.rotation_euler=(0,math.radians(-90 if x<100 else 75),0)
# floor
bpy.ops.mesh.primitive_plane_add(size=60);o=bpy.context.object;o.location=(10,-5,-1.3);o.data.materials.append(felt)
N3,L3,b3=nodes(felt);t3=N3.new('ShaderNodeTexCoord');n3=N3.new('ShaderNodeTexNoise');n3.inputs['Scale'].default_value=300;L3.new(t3.outputs['Object'],n3.inputs[0]);bb=N3.new('ShaderNodeBump');bb.inputs['Strength'].default_value=.6;bb.inputs['Distance'].default_value=.01;L3.new(n3.outputs[0],bb.inputs['Height']);L3.new(bb.outputs[0],b3.inputs['Normal'])
# ---------- light: softbox top left, strip along the upper edge, dim fill
def area(loc,look,sx,sy,e,col=(1,1,1),soft=0):
    d=bpy.data.lights.new('a','AREA');d.shape='RECTANGLE';d.size=sx;d.size_y=sy;d.energy=e;d.color=col;o=bpy.data.objects.new('a',d);S.collection.objects.link(o);o.location=loc
    from mathutils import Vector
    o.rotation_euler=(Vector(look)-Vector(loc)).to_track_quat('-Z','Y').to_euler()
    if soft:
        d.use_nodes=True;N=d.node_tree.nodes;L=d.node_tree.links;em=[n for n in N if n.type=='EMISSION'][0];g=N.new('ShaderNodeNewGeometry');sp=N.new('ShaderNodeSeparateXYZ');L.new(g.outputs['Parametric'],sp.inputs[0]);prev=None
        for k in (0,1):
            m=N.new('ShaderNodeMath');m.operation='SUBTRACT';L.new(sp.outputs[k],m.inputs[0]);m.inputs[1].default_value=.5;a=N.new('ShaderNodeMath');a.operation='ABSOLUTE';L.new(m.outputs[0],a.inputs[0]);r_=N.new('ShaderNodeMapRange');r_.interpolation_type='SMOOTHERSTEP';r_.inputs['From Min'].default_value=.5;r_.inputs['From Max'].default_value=.5-soft;L.new(a.outputs[0],r_.inputs[0])
            if prev is None: prev=r_.outputs[0]
            else: mm=N.new('ShaderNodeMath');mm.operation='MULTIPLY';L.new(prev,mm.inputs[0]);L.new(r_.outputs[0],mm.inputs[1]);prev=mm.outputs[0]
        L.new(prev,em.inputs['Strength'])
    return o
area((-7.5,5.5,9),(5,-4,0),5,5,2100,(1,.985,.96))
area((-4.6,3.0,10),(1.5,-2,0),5.2,7.5,430,(.93,.96,1),.42)          # the grey field on the arm contour
area((8,9.5,5.2),(7,-3,0),19,1.3,900,(.95,.98,1))               # the line along the upper edge
area((19,-11,7),(10,-5,0),5,4,420,(1,.93,.84))
area((4,-17,8),(7,-6,0),13,1.6,300,(.88,.93,1))
top=area((3.0,-3.2,15),(3.4,-4.2,0),4.5,4.5,420,(1,.95,.88),.45)          # straight above, for the gold alone: it needs something to show
gc=bpy.data.collections.new('goldteile');[gc.objects.link(o_) for o_ in C.objects if o_.data.materials and o_.data.materials[0].name in('gold','goldw','stahl')];top.light_linking.receiver_collection=gc
# ---------- the sign: one line of glass tube, traced from the letters
from PIL import ImageFont
from skimage.morphology import skeletonize
def trace(txt,font,px):
    f=ImageFont.truetype(font,px);x0,y0,x1,y1=f.getbbox(txt);im=Image.new('L',(x1-x0+40,y1-y0+40));ImageDraw.Draw(im).text((20-x0,20-y0),txt,font=f,fill=255);k=skeletonize(np.asarray(im)>110);pt=set(map(tuple,np.argwhere(k)))
    nb=lambda p:[(p[0]+i,p[1]+j) for i in(-1,0,1) for j in(-1,0,1) if (i or j) and (p[0]+i,p[1]+j) in pt]
    deg={p:len(nb(p)) for p in pt};left=set(pt);out=[]
    while left:
        st=min(left,key=lambda p:(deg[p]!=1,p[1]));cur=[st];left.discard(st);d=None
        while True:
            c=[q for q in nb(cur[-1]) if q in left]
            if not c: break
            if len(cur)>6: d=np.array(cur[-1])-np.array(cur[-7])
            n=max(c,key=lambda q:(np.dot(np.array(q)-np.array(cur[-1]),d)/ (np.linalg.norm(np.array(q)-np.array(cur[-1]))) if d is not None else 0));cur.append(n);left.discard(n)
        e0,e1=deg[cur[0]]==1,deg[cur[-1]]==1
        if len(cur)>px*.05 or (len(cur)>6 and not e0 and not e1):      # a short piece between two crossings belongs to the letter (the back of the e), a short spur doesn't
            inn=set(cur)
            for end,free in ((0,e0),(-1,e1)):
                c=[q for q in nb(cur[end]) if q not in inn and q not in left]
                if not free and c: cur.insert(0,c[0]) if end==0 else cur.append(c[0])
            out.append((np.array(cur,float)[:,::-1],e0,e1))
    return out,im.size
glass=mat('roehre',(.62,.80,.74),.12,0,.6,.04);N4,L4,b4=nodes(glass);b4.inputs['Emission Color'].default_value=(.075,1.0,.50,1);b4.inputs['Emission Strength'].default_value=4.2*NEON+.03;b4.inputs['Transmission Weight'].default_value=.0
capm=mat('kappe',(.01,.01,.011),.35);wire=mat('halter',(.35,.36,.38),.3,1)
ls,(tw,th)=trace('Luftgitarre',str(OPT.get('font','fonts/Sacramento-Regular.ttf')),700);SX,SY,SW=1282.,150.,650.;sc=SW/tw
for l,e0,e1 in ls:
    n=len(l);st=8;m=l[::st];m=np.vstack([m,l[-1:]]) if n>st else l
    for _ in range(5): m[1:-1]=(m[:-2]+2*m[1:-1]+m[2:])/4
    q=[(SX+a*sc,SY+b_*sc,-.62+.05*math.sin(i*.09)) for i,(a,b_) in enumerate(m)]
    if len(q)<3: continue
    tube(q,3.5,glass,'neon',6)
    for e in [z_ for z_,t_ in ((q[0],e0),(q[-1],e1)) if t_]: lathe(e[0],e[1],[(4.6,e[2]-.06),(4.6,e[2]+.05),(3.2,e[2]+.062)],capm,24)
    for i in range(6,len(q)-3,26): tube([(q[i][0],q[i][1],-1.28),(q[i][0],q[i][1],q[i][2]-.02)],1.0,wire,'halter',3)
wd=bpy.data.worlds.new('w');S.world=wd;wd.use_nodes=True;bg=wd.node_tree.nodes['Background'];bg.inputs[0].default_value=(.55,.62,.75,1);bg.inputs[1].default_value=.035
# ---------- camera
cam=bpy.data.cameras.new('c');cam.type='ORTHO';co=bpy.data.objects.new('c',cam);S.collection.objects.link(co);co.location=((X0+X1)/200,-(Y0+Y1)/200,12);cam.ortho_scale=max(X1-X0,Y1-Y0)/100;S.camera=co
r=S.render;r.engine='CYCLES';S.cycles.samples=SPP;S.cycles.use_denoising=True;S.cycles.denoiser='OPENIMAGEDENOISE';S.cycles.max_bounces=6;S.cycles.use_adaptive_sampling=True;S.cycles.adaptive_threshold=.02;r.threads_mode='AUTO';r.resolution_x=W;r.resolution_y=int(W*(Y1-Y0)/(X1-X0));r.filepath=OUT if OUT.startswith('/') else ''+OUT;S.view_settings.view_transform='AgX';S.view_settings.look='AgX - Medium High Contrast';S.view_settings.exposure=.35
bpy.ops.render.render(write_still=True)
