#pragma once
// Guitar engine: six strings, real plucks, articulations switched by low keys.
#include <vector>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <cstdint>
namespace gtr {
constexpr double SR=48000; constexpr double PI=3.14159265358979;
// tone constants, fitted by measurement
inline float K[32]={/*0 body shelf hz*/700,/*1 shelf db*/6,/*2 coil hz*/3700,/*3 coil db*/9,/*4 coil q*/1.1f,/*5 comb pos*/.155f,/*6 comb depth*/.55f,/*7 drive*/.6f,/*8 cab lp*/4700,/*9 cab lp q*/.9f,/*10 mid hz*/800,/*11 mid db*/0,/*12 low hz*/160,/*13 low db*/0,/*14..19 fall times ms*/85,118,80,58,30,24,/*20..25 start levels*/1,1,1,1.2f,.9f,1.1f,/*26 power*/1.55f,/*27 thump*/.115f,/*28 click*/.016f,/*29 hi mid hz*/1500,/*30 hi mid db*/0,/*31 sag*/.55f};
struct Smp{int note,str,soft,rr;float ct;std::vector<float> x;};
struct Rng{uint32_t s=1;float u(){s=s*1664525u+1013904223u;return (s>>8)/16777216.f;}float b(){return 2*u()-1;}};
struct LP1{float z=0,a=1;void f(double hz){a=1-std::exp(-2*PI*hz/SR);}float p(float x){z+=a*(x-z);return z;}};
struct Biq{double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
 float p(float x){double y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return (float)y;}
 void set(int t,double f,double q,double g,double fs=SR){double A=pow(10,g/40),w=2*PI*f/fs,c=cos(w),s=sin(w),al=s/(2*q),a0;
  if(t==0){a0=1+al;b0=(1-c)/2;b1=1-c;b2=b0;a1=-2*c;a2=1-al;}
  else if(t==1){a0=1+al;b0=(1+c)/2;b1=-(1+c);b2=b0;a1=-2*c;a2=1-al;}
  else if(t==2){a0=1+al/A;b0=1+al*A;b1=-2*c;b2=1-al*A;a1=-2*c;a2=1-al/A;}
  else{double r=2*sqrt(A)*al;int k=t==3?1:-1; // 3 low shelf, 4 high shelf
   a0=(A+1)+k*(A-1)*c+r;b0=A*((A+1)-k*(A-1)*c+r);b1=k*2*A*((A-1)-k*(A+1)*c);b2=A*((A+1)-k*(A-1)*c-r);a1=-k*2*((A-1)+k*(A+1)*c);a2=(A+1)+k*(A-1)*c-r;}
  b0/=a0;b1/=a0;b2/=a0;a1/=a0;a2/=a0;}};
enum Art{OPEN,MUTE,HARM,TREM,DEAD};
enum Pick{BRIDGE,MIDDLE,NECK,BRIDGE_MID,MID_NECK};
static const int openNote[7]={0,40,45,50,55,59,64};
struct Delay{std::vector<float> b;int w=0;Delay(){b.assign(8192,0);}void clear(){std::fill(b.begin(),b.end(),0.f);}
 void push(float x){b[w]=x;w=(w+1)&8191;}
 float rd(double d)const{double p=w-1-d;int i=(int)std::floor(p);float f=(float)(p-i);auto g=[&](int k){return b[(i+k)&8191];};
  float c0=g(0),c1=.5f*(g(1)-g(-1)),c2=g(-1)-2.5f*g(0)+2*g(1)-.5f*g(2),c3=.5f*(g(2)-g(-1))+1.5f*(g(0)-g(1));return((c3*f+c2)*f+c1)*f+c0;}};
// palm mute: the real pick stroke (first period of the recording) rings in a string loop that loses energy to the hand on every pass
inline float PM[20]={/*0 fundamental db/s*/34,/*1 overtones db/s*/420,/*2 corner x f0*/2.3f,/*3 hand settles ms*/28,/*4 start damping*/.45f,/*5 thud*/.05f,/*6 skin noise*/.006f,/*7 excitation periods*/1.0f,/*8 second plane mix*/.35f,/*9 dispersion*/.12f,/*10 level*/1.0f,/*11 pitch settle st*/.12f,/*12 comp threshold*/.05f,/*13 comp amount*/.7f,/*14 comp attack ms*/6,/*15 comp release ms*/90,/*16 mid hz*/1000,/*17 mid db*/-5,/*18 pick db at 2.8k*/2,/*19 low db*/0};
struct Palm{bool on=false;Delay in,lp[2];Biq lf[2];float ap[2]={0,0},apx[2]={0,0};double P=300;double pd=0;float aL=0,aH=0;int n=0;float gL=1,gH=1;Biq tb,sk,eq[3];float th=0,thK=0;float env=0,cA=.01f,cR=.001f;double winA=0,winB=0;float mix=.3f,disp=0,mul=1;double fc=0;double f0=0;float det=0;
 void start(double note,double decay,bool dead,Rng&r,float vel){on=true;n=0;f0=440*std::pow(2.,(note-69)/12);P=SR/f0;fc=std::min(PM[2]*f0,9000.);
  double k=(1.75-1.5*decay)*(1+.10*r.b());aL=(float)((dead?620:PM[0])*k);aH=(float)((dead?1100:PM[1])*k*std::pow(2.,(note-55)/70.));
  for(auto&q:lf)q.set(0,fc,.7071,0);mix=PM[8]*(1+.3f*r.b());disp=PM[9]*(note<56?1.f:.4f);det=.00055f*(1+r.u());
  winA=200+PM[7]*P;winB=winA+.9*P;gains(PM[4]);
  tb.set(0,115+35*r.u(),1.2,0);sk.set(0,1500+500*r.u(),.7,0);th=(dead?3.f:1.f)*PM[5]*(.5f+.6f*vel)*(1+.3f*r.b());thK=(float)std::exp(-1/(.016*SR));mul=PM[10];eq[0].set(2,PM[16],.7,PM[17]);eq[1].set(2,2800,.8,PM[18]);eq[2].set(3,230,.7,PM[19]);cA=(float)(1-std::exp(-1/(PM[14]*.001*SR)));cR=(float)(1-std::exp(-1/(PM[15]*.001*SR)));}
 void gains(double m){gL=(float)std::pow(10.,-aL*m*P/SR/20);gH=(float)std::pow(10.,-aH*m*P/SR/20);
  // keep the fundamental in tune: phase of gH+(gL-gH)*LP2 at f0, plus the dispersion allpass
  double w=2*PI*f0/SR,cw=std::cos(w),sw=std::sin(w),c2=std::cos(2*w),s2=std::sin(2*w);auto&q=lf[0];double nr=q.b0+q.b1*cw+q.b2*c2,ni=-q.b1*sw-q.b2*s2,dr=1+q.a1*cw+q.a2*c2,di=-q.a1*sw-q.a2*s2,d=dr*dr+di*di;double hr=(nr*dr+ni*di)/d,hi=(ni*dr-nr*di)/d;
  double re=gH+(gL-gH)*hr,im=(gL-gH)*hi;double ph=-std::atan2(im,re);double an=disp+cw,ai=-sw,bn=1+disp*cw,bi=-disp*sw;double pa=-(std::atan2(ai,an)-std::atan2(bi,bn));pd=(ph+pa)/w;}
 float p(float x,double bendRate,Rng&r){if((n&31)==0){double t=n/SR*1000-4;double s=t<=0?0:1-std::exp(-t/PM[3]);gains(PM[4]+(1.25-PM[4])*s);}
  double Pe=P/bendRate;float e=x-.995f*in.rd(Pe);in.push(x);if(n>winA)e*=n>=winB?0.f:(float)(.5+.5*std::cos(PI*(n-winA)/(winB-winA)));
  float o=0;for(int k=0;k<2;k++){float y=lp[k].rd(Pe*(1+(k?det:-det*.3f))-pd-1);float z=gH*y+(gL-gH)*lf[k].p(y);if(k)z*=.9985f;float a=disp*z+apx[k]-disp*ap[k];apx[k]=z;ap[k]=a;float v=e+a;lp[k].push(v);o+=v*(k?mix:1-mix);}
  float up=std::min(1.f,n/200.f);n++;float w=r.b();o+=tb.p(w*2.f)*th*up+sk.p(w)*PM[6]*(th/PM[5])*up;th*=thK;
  // compressor on the muted string: holds the round tail up
  for(auto&q:eq)o=q.p(o);float lv=std::abs(o)*1.4f;env+=(lv-env)*(lv>env?cA:cR);float c=env>PM[12]?std::pow(env/PM[12],-PM[13]):1.f;return o*c*mul;}
};
struct Voice{float vel=.8f;const Smp*s=nullptr;double pos=0,rate=1;double note=0,from=0,to=0;int slideN=0,slideT=0;float g=0,fade=1,fadeK=0;
 int art=0,age=0;float eL=1,eM=1,eH=1,kL=1,kM=1,kH=1;LP1 l1,l2,soft;float softMix=0;int hn=1;Delay src,brd;double vib=0;bool on=false;float env=1,envT=1,envK=0.0006f;LP1 sq;float sqz=0;
 LP1 t1;Palm palm;float drop=0;float fin=0,finK=0;Biq fb;};
struct Params{int pickup=MID_NECK;float muteDecay=.5f;float fretNoise=.5f;float vibDepth=.0f;float vibRate=5.2f;float bend=0;float spread=1;};
struct Guitar{ // one player
 std::vector<Smp>*lib;Voice v[7][2];int cur[7]={0};Rng r;Params p;int last[7]={0};LP1 body;double vph=0;float vd=0;
 struct Ev{int64_t t;int type;int note;float vel;int art;int str;int from;};std::vector<Ev> q;int64_t now=0;
 float dcT=0;
 Biq coil[7][2];
 void init(std::vector<Smp>*l,uint32_t seed){for(int s=1;s<7;s++){coil[s][0].set(3,K[0],.6,K[1]);coil[s][1].set(2,K[2],K[4],K[3]);}lib=l;r.s=seed;body.f(180);}
 const Smp* choose(int note,int str,bool soft){const Smp*b=nullptr;float bs=1e9;for(auto&s:*lib){float d=std::abs(s.note-note)*1.f;if(s.note<note)d+=.4f;d+=std::abs(s.str-str)*2.2f;d+=(s.soft!=(int)soft)?2.5f:0;d+=(s.rr==last[str])?1.2f:0;d+=r.u()*.9f;if(d<bs){bs=d;b=&s;}}last[str]=b->rr;return b;}
 void setMute(Voice&w,int art,double note){double k=std::pow(2.,-(note-52)/30.);double dL=1e9,dM=1e9,dH=1e9;if(art==MUTE||art==DEAD){w.palm.start(note,p.muteDecay,art==DEAD,r,w.vel);w.drop=PM[11]*(.5f+.6f*w.vel);w.brd.clear();w.kL=w.kM=w.kH=1;(void)k;return;}
  if(art==MUTE){double m=.45+1.5*p.muteDecay;dL=.092*k*m;dM=.047*k*m;dH=.024*k*m;}
  if(art==DEAD){dL=.022;dM=.016;dH=.013;}
  auto c=[](double t){return (float)(t>1e8?1.0:std::exp(-1/(t*SR)));};w.kL=c(dL);w.kM=c(dM);w.kH=c(dH);}
 // hammer: note is fretted on a ringing string without a pick stroke
 void start(int note,float vel,int art,int str,bool hammer,int slideFrom){
  Voice&o=v[str][cur[str]];if(o.on)o.fadeK=(float)(1./((hammer?.009:.0035)*SR));
  cur[str]^=1;Voice&w=v[str][cur[str]];w=Voice();w.art=art;w.on=true;w.vel=vel;w.note=note;
  int src=note;w.hn=1;
  if(art==HARM){w.hn=note>=76?4:note>=69?3:2;src=note-(w.hn==2?12:w.hn==3?19:24);while(src<36){src+=12;w.hn=std::max(1,w.hn/2);}}
  w.s=choose(src,str,vel<.62f||hammer);
  w.rate=std::pow(2.,(src-w.s->note-w.s->ct/100.+r.b()*.018*p.spread)/12.);
  w.pos=hammer?SR*(.016+.006*r.u()):r.u()*20;
  w.g=(float)(std::pow(vel,1.25)*(hammer?.72:1)*(art==HARM?1.5:art==MUTE?1.7:1)*(1+.05*r.b()));
  w.l1.f(320);w.l2.f(1600);w.soft.f(700+7000*vel);w.softMix=hammer?.75f:std::max(0.f,(.8f-vel)*1.1f);
  if(hammer){w.env=0;w.envK=1.f/(float)(.007*SR);}else w.envK=1.f;
  w.sq.f(2600);w.t1.f(900);
  setMute(w,art,note);
  if(slideFrom&&slideFrom!=note){w.from=slideFrom-note;w.to=0;int st=std::abs(slideFrom-note);w.slideT=(int)(SR*(.05+.021*st));w.slideN=0;}
 }
 // slide the ringing string to a new fret
 bool slideTo(int str,int note){Voice&w=v[str][cur[str]];if(!w.on||w.fadeK>0)return false;double nowOff=off(w);w.from=w.note-note+nowOff;w.note=note;
  w.rate*=std::pow(2.,0);double base=note;w.rate=w.rate*std::pow(2.,(base-(note+w.from-nowOff))/12.);w.to=0;w.slideN=0;w.slideT=(int)(SR*(.05+.024*std::abs(w.from)));w.g*=1.05f;return true;}
 double off(Voice&w){if(w.slideT<=0||w.slideN>=w.slideT)return 0;double t=(double)w.slideN/w.slideT;t=t*t*(3-2*t);double c=w.from*(1-t);double fl=std::round(c);double e=c-fl; // steps over the frets
  return fl+ (std::abs(e)>.36?(e>0?1:-1)*(.5-(.5-std::abs(e))/.14*.5)*1.0:0);}
 void stop(int str,double sec){for(auto&w:v[str])if(w.on&&w.fadeK==0)w.fadeK=(float)(1./(sec*SR));}
 // finger leaves or damps the string: highs die first
 void damp(int str,double scale){Voice&w=v[str][cur[str]];if(!w.on)return;auto c=[&](double t){return (float)std::exp(-1/(t*scale*SR));};w.kL=std::min(w.kL,c(.034));w.kM=std::min(w.kM,c(.020));w.kH=std::min(w.kH,c(.010));w.fb.set(0,420,.9,0);w.fin=.055f*w.g*(1+.4f*r.b());w.finK=(float)std::exp(-1/(.012*SR));}
 float strOut(int s){float sum=0;double T0=1/(440*std::pow(2.,(openNote[s]-69)/12.));
  for(auto&w:v[s]){if(!w.on)continue;double o=off(w);
   double vb=(p.bend+vd*std::sin(vph+s*.05)*(w.art==HARM?0.3:1)+o+w.drop)/12.;w.drop*=.99955f;w.pos+=w.rate*std::pow(2.,vb);
   int i=(int)w.pos;if(i+3>=(int)w.s->x.size()||i<1){if(i<1){w.age++;continue;}w.on=false;continue;}
   float f=(float)(w.pos-i);const float*x=&w.s->x[i];float c1=.5f*(x[1]-x[-1]),c2=x[-1]-2.5f*x[0]+2*x[1]-.5f*x[2],c3=.5f*(x[2]-x[-1])+1.5f*(x[0]-x[1]);
   float y=((c3*f+c2)*f+c1)*f+x[0];
   if(w.hn>1){w.src.push(y);double P=SR/(440*std::pow(2.,(w.note-69+12*vb)/12.));float a=0;for(int k=0;k<w.hn;k++)a+=w.src.rd(1+k*P);float dry=y;y=a/w.hn; // finger on the node: only every n-th partial survives
     float att=std::exp(-w.age/(float)(.006*SR));y+=dry*att*.35f; w.softMix=.55f;w.soft.f(2300);}
   // move the pickup: undo the bridge position, apply the wanted one
   if(w.palm.on)y=w.palm.p(y,std::pow(2.,vb),r);
   {float u=coil[s][1].p(coil[s][0].p(y));w.brd.push(u);auto tap=[&](double d){return u-K[6]*w.brd.rd(1+d*T0*SR);};float z;
    switch(p.pickup){case BRIDGE:z=1.2f*u;break;case MIDDLE:z=tap(K[5]);break;case NECK:z=tap(.25);break;case BRIDGE_MID:z=.5f*(u+tap(K[5]));break;default:z=.5f*(tap(K[5])+tap(.25));}y=z;}
   if(w.softMix>0){float lp=w.soft.p(y);y+=std::min(1.f,w.softMix)*(lp-y);}
   float lo=w.l1.p(y),mid=w.l2.p(y)-lo,hi=y-lo-mid;w.eL*=w.kL;w.eM*=w.kM;w.eH*=w.kH;
   y=lo*w.eL+mid*w.eM+hi*w.eH;if(w.fin>1e-5f){y+=w.fb.p(r.b())*w.fin;w.fin*=w.finK;}
   if(w.env<1)w.env=std::min(1.f,w.env+w.envK);y*=w.env;
   if(w.slideT>0&&w.slideN<w.slideT){float a=std::sin(PI*w.slideN/w.slideT);float nz=r.b();float h=nz-w.sq.p(nz);w.slideN++;y+=w.t1.p(h)*0+h*a*.004f*p.fretNoise*(s<=3?1.6f:.5f);}
   if(w.fadeK>0){w.fade-=w.fadeK;if(w.fade<=0){w.on=false;continue;}}
   w.age++;if((w.age>4800&&w.eL<1e-5)||(w.palm.on&&w.palm.n>SR*1.6)){w.on=false;continue;}
   sum+=y*w.g*w.fade*w.fade*(s>=4?1.18f:1.f);}
  return sum;}
 void add(int64_t t,int type,int note,float vel,int art,int str,int from=0){q.push_back({t,type,note,vel,art,str,from});}
 void go(){std::stable_sort(q.begin(),q.end(),[](const Ev&a,const Ev&b){return a.t<b.t;});qi=0;}size_t qi=0;
 float tick(){while(qi<q.size()&&q[qi].t<=now){auto&e=q[qi++];switch(e.type){case 0:start(e.note,e.vel,e.art,e.str,false,e.from);break;case 1:start(e.note,e.vel,e.art,e.str,true,0);break;case 2:slideTo(e.str,e.note);break;case 3:damp(e.str,e.vel);break;case 4:for(int s=1;s<7;s++)damp(s,e.vel);break;case 5:p.vibDepth=e.vel;break;case 6:p.pickup=e.note;break;case 7:for(int s=1;s<7;s++)stop(s,.02);break;}}
  now++;vph+=2*PI*p.vibRate/SR;vd+=(p.vibDepth-vd)*.00006f;float y=0;for(int s=1;s<7;s++)y+=strOut(s);return y;}
};
struct Amp{ // clean amp and speaker, 4x oversampled
 Biq hp,dc,up[2],dn[2],cab[7];float drive=.6f,bias=.18f,sag=0;
 void init(float drv,float var){drive=drv*K[7];hp.set(1,75,.7,0);dc.set(1,30,.7,0);
  for(int i=0;i<2;i++){up[i].set(0,17000,i?1.3:.54,0,SR*4);dn[i].set(0,17000,i?1.3:.54,0,SR*4);}
  cab[0].set(1,72,.8,0);cab[1].set(2,K[12]*var,.8,K[13]);cab[2].set(2,K[10]*var,.7,K[11]);cab[3].set(2,K[29]*var,.8,K[30]);cab[4].set(0,K[8]*var,K[9],0);cab[5].set(0,K[8]*1.25*var,.6,0);cab[6].set(4,7500,.7,-5);}
 float p(float x){x=hp.p(x)*drive;float e=std::abs(x);sag+=(e-sag)*(e>sag?.002f:.00012f);x/=1+K[31]*sag;float o=0;
  for(int k=0;k<4;k++){float u=k==0?x*4:0;for(auto&b:up)u=b.p(u);float y=std::tanh(u+bias)-std::tanh(bias);y=y-.08f*y*y*y;for(auto&b:dn)y=b.p(y);if(k==3)o=y;}
  o=dc.p(o);for(auto&b:cab)o=b.p(o);return o;}
};
struct Room{ // small plate
 std::vector<float> d[8];int n[8]={1423,1777,2137,2503,2857,3203,3557,3907},i[8]={0};LP1 lp[8];Biq hp;float g[8];std::vector<float> pre;int pi=0;std::vector<float> ap[4];int an[4]={241,397,563,719},ai[4]={0};
 void init(double t60,double tone){for(int k=0;k<8;k++){d[k].assign(n[k],0);lp[k].f(tone);g[k]=(float)std::pow(10,-3.*n[k]/(t60*SR));}hp.set(1,220,.7,0);pre.assign((int)(.022*SR),0);for(int k=0;k<4;k++)ap[k].assign(an[k],0);}
 void p(float x,float&L,float&R){float y=hp.p(pre[pi]);pre[pi]=x;pi=(pi+1)%pre.size();for(int k=0;k<4;k++){float b=ap[k][ai[k]];float o=b-.62f*y;ap[k][ai[k]]=y+.62f*o;ai[k]=(ai[k]+1)%an[k];y=o;}
  float o[8],s=0;for(int k=0;k<8;k++){o[k]=lp[k].p(d[k][i[k]])*g[k];s+=o[k];}s*=.25f;L=o[0]+o[2]-o[4]+o[6];R=o[1]-o[3]+o[5]+o[7];for(int k=0;k<8;k++){d[k][i[k]]=y*.35f+o[k]-s;i[k]=(i[k]+1)%n[k];}}
};
inline std::vector<Smp> load(const char*f){std::vector<Smp> v;FILE*h=fopen(f,"rb");int n=0;if(!h||fread(&n,4,1,h)!=1)return v;for(int i=0;i<n;i++){Smp s;int len=0;size_t c=fread(&s.note,4,4,h)+fread(&s.ct,4,1,h)+fread(&len,4,1,h);s.x.resize(len);c+=fread(s.x.data(),4,len,h);(void)c;v.push_back(std::move(s));}fclose(h);return v;}
}
