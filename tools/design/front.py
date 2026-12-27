# the amp under the guitar: black grained covering, a black plate with a gold rim, milky buttons lit from behind, the knobs of the guitar.
# python3 front.py WIDTH SAMPLES OUT.png 0,0,1500,360 lit=0|1   (points = the plugin's, y from 600 down)
import sys
S_=open('guitar.py').read();exec(S_.split('# ---------- body')[0].replace("(100,110,1975,860)","(0,0,1500,360)"))
exec('def area'+S_.split('def area')[1].split('area((-7.5')[0])
LIT=float(OPT.get('lit',0))
def rrect(x0,y0,x1,y1,r,n=14):
    o=[]
    for cx,cy,a in ((x1-r,y0+r,-math.pi/2),(x1-r,y1-r,0),(x0+r,y1-r,math.pi/2),(x0+r,y0+r,math.pi)):
        for t in np.linspace(0,math.pi/2,n): o.append((cx+r*math.cos(a+t),cy+r*math.sin(a+t)))
    return np.array(o)
tolex=mat('bezug',(.006,.006,.007),.42,0,0,spec=.45);N,L,b=nodes(tolex);t=N.new('ShaderNodeTexCoord');v=N.new('ShaderNodeTexVoronoi');v.inputs['Scale'].default_value=17;v.feature='SMOOTH_F1';L.new(t.outputs['Object'],v.inputs['Vector']);n_=N.new('ShaderNodeTexNoise');n_.inputs['Scale'].default_value=60;n_.inputs['Detail'].default_value=5;L.new(t.outputs['Object'],n_.inputs['Vector']);m_=N.new('ShaderNodeMath');m_.operation='ADD';L.new(v.outputs['Distance'],m_.inputs[0]);L.new(n_.outputs[0],m_.inputs[1]);bp_=N.new('ShaderNodeBump');bp_.inputs['Strength'].default_value=.75;bp_.inputs['Distance'].default_value=.02;L.new(m_.outputs[0],bp_.inputs['Height']);L.new(bp_.outputs[0],b.inputs['Normal'])
plate=mat('platte',(.010,.0103,.0115),.34,.0,.35,.22);wear(plate,5,.27,.44,.05,260)
well=mat('grund',(.002,.002,.002),.6)
slab(np.array([(-40,-6),(1540,-6),(1540,400),(-40,400)],float),-.5,0,tolex,.06)
P0=rrect(20,16,1480,346,15);slab(rrect(16,12,1484,350,18),-.05,.006,well,.003);slab(P0,-.05,.045,plate,.014,res=5);Z=.045
tube([(a,b_,Z+.004) for a,b_ in np.vstack([rrect(17.5,13.5,1482.5,348.5,17,24),rrect(17.5,13.5,1482.5,348.5,17,24)[:1]])],2.3,gold,'rand',5)
tube([(-40,2.5,.03),(1540,2.5,.03)],4.2,gold,'keder',6)
for y in (74,178): tube([(34,y,Z-.004),(1466,y,Z-.004)],.8,gold,'linie',3)
# ---------- buttons: a gold frame, a milky cap
milk=[]
def pad(x,y,w,h):
    i=len(milk);m=mat('milch%d'%i,lin('c9c8b4'),.36,0,.25,.12,sss=.25);wear(m,8+i%5,.30,.46,.05,160);N,L,b=nodes(m)
    # light from behind: bright in the middle, deeper at the edge
    tc=N.new('ShaderNodeTexCoord');sp=N.new('ShaderNodeSeparateXYZ');L.new(tc.outputs['Object'],sp.inputs[0]);e=[]
    for k,c,s_ in ((0,x/100,w/200),(1,-y/100,h/200)):
        a=N.new('ShaderNodeMath');a.operation='SUBTRACT';L.new(sp.outputs[k],a.inputs[0]);a.inputs[1].default_value=c;q=N.new('ShaderNodeMath');q.operation='DIVIDE';L.new(a.outputs[0],q.inputs[0]);q.inputs[1].default_value=s_;z=N.new('ShaderNodeMath');z.operation='POWER';ab=N.new('ShaderNodeMath');ab.operation='ABSOLUTE';L.new(q.outputs[0],ab.inputs[0]);L.new(ab.outputs[0],z.inputs[0]);z.inputs[1].default_value=2.2;e.append(z.outputs[0])
    ad=N.new('ShaderNodeMath');ad.operation='ADD';L.new(e[0],ad.inputs[0]);L.new(e[1],ad.inputs[1]);r=N.new('ShaderNodeMapRange');r.interpolation_type='SMOOTHSTEP';r.inputs['From Min'].default_value=0;r.inputs['From Max'].default_value=1.7;r.inputs['To Min'].default_value=1.55*LIT;r.inputs['To Max'].default_value=.42*LIT;L.new(ad.outputs[0],r.inputs[0]);L.new(r.outputs[0],b.inputs['Emission Strength']);b.inputs['Emission Color'].default_value=(.20,1.0,.62,1);milk.append(m)
    if LIT: b.inputs['Base Color'].default_value=(.10,.22,.17,1)
    dx,dy,ro=random.uniform(-.5,.5),random.uniform(-.4,.4),random.uniform(-.004,.004)
    slab(rrect(x-w/2-3,y-h/2-3,x+w/2+3,y+h/2+3,8),Z-.02,Z+.012,gold,.010,res=4);slab(rrect(x-w/2-1,y-h/2-1,x+w/2+1,y+h/2+1,6.5),Z-.01,Z+.0128,well,.0005)
    o=slab(rrect(x-w/2+1,y-h/2+1,x+w/2-1,y+h/2-1,6),Z-.02,Z+.105,m,.040,res=8);o.location.x+=dx/100;o.location.y+=dy/100
for i in range(5): pad(86+102*i,128,84,50)
pad(628,128,84,50)
for i in range(4): pad(768+159*i,135,140,36)
# ---------- windows: the display and two small ones
glassm=mat('scheibe',(.0025,.0035,.0032),.08,0,1,.03);wear(glassm,3,.05,.12)
def window(x0,y0,x1,y1):
    slab(rrect(x0-3,y0-3,x1+3,y1+3,6),Z-.02,Z+.010,gold,.008,res=4);slab(rrect(x0-.6,y0-.6,x1+.6,y1+.6,4),Z-.02,Z+.0108,well,.0005);slab(rrect(x0,y0,x1,y1,3.5),Z-.03,Z+.006,glassm,.004)
window(1076,26,1462,64);window(1344,103,1462,124);window(1344,132,1462,153)
slab(rrect(693,88,1321,104,7),Z-.02,Z+.004,well,.003)      # the row of lamps
# ---------- knobs
def knob(x,y,k):
    z=Z;d=random.uniform(-.8,.8);pr=[(35.2+d*.2,z+.005),(35.6,z+.03),(34.6,z+.045),(27,z+.135),(25.5,z+.15),(25,z+.16),(24,z+.37),(23,z+.395),(20.8,z+.408),(12,z+.402),(.5,z+.40)]
    ring=[(46.2,z+.0004),(46.2,z-.012),(40.8,z-.012),(40.8,z+.0004)]
    slab(np.array([(x+46.4*math.cos(a),y+46.4*math.sin(a)) for a in np.linspace(0,2*math.pi,120,endpoint=False)]),z-.02,z+.0030,well,.001);slab(np.array([(x+40.6*math.cos(a),y+40.6*math.sin(a)) for a in np.linspace(0,2*math.pi,120,endpoint=False)]),z-.02,z+.0060,plate,.002)
    lathe(x+random.uniform(-.25,.25),y+random.uniform(-.25,.25),pr,own(x,y,z),180,rot=random.uniform(0,3),ridges=(z+.155,z+.375,.75));lathe(x,y,[(37.4,z+.0062),(35,z+.0065)],well,64)
cream2=[mat('creme%d'%i,lin(c),.34,0,.15,.15,sss=.12) for i,c in enumerate(('dcd6ae','d8d1a8','dfd9b4'))]
for i,m in enumerate(cream2): wear(m,5+i,.27,.47,.06,150)
kr=mat('kratz',lin('eee7c8'),.22);kr2=mat('kratz2',lin('b3a87f'),.5)
def own(x,y,z):      # no knob like the other: its own yellow, its own shine, hair-thin scratches, grime where the fingers don't reach
    q=random.random();a=np.array(lin('ded9b6'));b_=np.array(lin('cbbd8c'));m=mat('creme',tuple(a+(b_-a)*q),.32,0,.10+.12*random.random(),.15,sss=.12);wear(m,random.uniform(3,9),.20+.1*random.random(),.50+.12*random.random(),.06,150)
    N,L,b=nodes(m);node=lambda t,**k:(lambda n:([setattr(n,i,v) for i,v in k.items()],n)[1])(N.new(t))
    g=node('ShaderNodeNewGeometry');v=node('ShaderNodeVectorMath',operation='SUBTRACT');L.new(g.outputs['Position'],v.inputs[0]);v.inputs[1].default_value=(x/100,-y/100,0);f=node('ShaderNodeVectorMath',operation='MULTIPLY');L.new(v.outputs[0],f.inputs[0]);f.inputs[1].default_value=(1,1,0);r=node('ShaderNodeVectorMath',operation='LENGTH');L.new(f.outputs[0],r.inputs[0])
    d=node('ShaderNodeMapRange');L.new(r.outputs['Value'],d.inputs[0]);d.inputs['From Max'].default_value=.36;c=node('ShaderNodeValToRGB');L.new(d.outputs[0],c.inputs[0]);e=c.color_ramp.elements;e[0].position=0;e[0].color=(.10,.10,.10,1);e[1].position=1;e[1].color=(.75,.75,.75,1)
    for p_,w in ((.60,.08),(.665,.35),(.71,1.),(.76,.55),(.84,.12),(.95,.18)): h=e.new(p_);h.color=(w,w,w,1)
    n=node('ShaderNodeTexNoise');n.inputs['Scale'].default_value=random.uniform(5,9);n.inputs['Detail'].default_value=6;o=node('ShaderNodeVectorMath',operation='ADD');L.new(v.outputs[0],o.inputs[0]);o.inputs[1].default_value=tuple(random.uniform(-9,9) for _ in range(3));L.new(o.outputs[0],n.inputs['Vector'])
    t=node('ShaderNodeMapRange',interpolation_type='SMOOTHSTEP');L.new(n.outputs[0],t.inputs[0]);k=random.uniform(.40,.52);t.inputs['From Min'].default_value=k;t.inputs['From Max'].default_value=k+.24
    u=node('ShaderNodeMath',operation='MULTIPLY');L.new(c.outputs[0],u.inputs[0]);L.new(t.outputs[0],u.inputs[1]);w=node('ShaderNodeMath',operation='MULTIPLY');L.new(u.outputs[0],w.inputs[0]);w.inputs[1].default_value=random.uniform(.55,.9)
    mx=node('ShaderNodeMix',data_type='RGBA');L.new(w.outputs[0],mx.inputs[0]);mx.inputs[6].default_value=b.inputs['Base Color'].default_value;mx.inputs[7].default_value=(*lin('6f6038'),1);L.new(mx.outputs[2],b.inputs['Base Color'])
    for _ in range(random.randint(2,7)):
        r,t,l,d=random.uniform(2,17),random.uniform(0,6.28),random.uniform(3,12),random.uniform(0,6.28);p=[(x+r*math.cos(t)+l*s*math.cos(d+.1*s),y+r*math.sin(t)+l*s*math.sin(d+.1*s)) for s in (-.5,-.25,0,.25,.5)]
        if all(math.hypot(u-x,v-y)<19.5 for u,v in p): tube([(u,v,z+.4035+.0028*(1-abs(i-2)/2)) for i,(u,v) in enumerate(p)],random.uniform(.06,.13),random.choice((kr,kr2)),'kratz',2)
    return m
KX=[74+104*i for i in range(14)]
for i,x in enumerate(KX): knob(x,254,i*7+1)
for x in (28,1472):
    for y in (24,338): screw(x,y,Z-.004,5.2)
# dust: a few grains between the parts, never on them
dust=mat('staub',(.30,.29,.27),.9)
def clear(x,y): return not(66<y<180) and 24<y<336 and all(math.hypot(x-k,y-254)>50 for k in KX) and not(20<y<72 and x>1060)
c_=0
while c_<90:
    x,y=random.uniform(30,1470),random.uniform(20,344)
    if clear(x,y): lathe(x,y,[(random.uniform(.25,.6),Z+.001),(.2,Z+.006)],dust,6);c_+=1
area((-7.5,5.5,9),(5,-2,0),5,5,1500,(1,.985,.96));area((3,7.5,8),(7,-2,0),15,2.5,420,(.95,.98,1),.3);area((19,-7,8),(10,-2,0),5,4,330,(1,.93,.84));area((7,-11,7),(7,-2,0),13,1.6,160,(.88,.93,1))
top=area((7.5,-1.8,15),(7.5,-1.8,0),16,4,1500,(1,.95,.88),.4);gc=bpy.data.collections.new('goldteile');[gc.objects.link(o_) for o_ in C.objects if o_.data.materials and o_.data.materials[0].name in('gold','goldw')];top.light_linking.receiver_collection=gc
exec(S_.split("# ---------- camera")[0].split("wd=bpy.data")[1].join(["wd=bpy.data",""]));exec(S_.split("# ---------- camera")[1])
