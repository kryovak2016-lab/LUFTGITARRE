#include "Engine.h"
#include <cstring>
#include <map>
using namespace gtr;
struct Midi{double t;int on,note;float vel;};
// low keys: C1 open, C#1 palm mute, D1 flageolet, D#1 tremolo, E1 dead note, F1 slide, F#1 let ring, G1 stop, G#1 slide down
struct Perf{Guitar&g;Rng r;double late;double bpm;int art=OPEN,latched=OPEN;bool slide=false,ring=false;int strOf[128];bool held[128]={0};double busy[7]={0};int lastNote=0,lastStr=0;float lastVel=0;double lastT=-9;bool usedWhileHeld=false;int pos=5;
 Perf(Guitar&G,uint32_t s,double l,double b):g(G),late(l),bpm(b){r.s=s;std::fill(strOf,strOf+128,0);}
 int alloc(int n,double t,uint32_t&used){int b=0;double bs=1e9;int src=n;if(art==HARM)src=n-(n>=76?24:n>=69?19:12);for(int s=1;s<7;s++){int f=src-openNote[s];if(f<0||f>19)continue;double c=art==HARM?f*1.0:std::abs(f-pos)*.8+(f==0?1.5:0);if(used&(1u<<s))c+=50;if(busy[s]>t)c+=art==HARM?9:(ring?12:6);if(c<bs){bs=c;b=s;}}if(!b)b=n<45?1:6;used|=1u<<b;return b;}
 int64_t at(double t){return std::max<int64_t>(0,(int64_t)((t+late+.0045*(r.u()+r.u()-1)+.02)*SR));}
 void run(std::vector<Midi> m,double end){std::stable_sort(m.begin(),m.end(),[](const Midi&a,const Midi&b){return a.t<b.t||(a.t==b.t&&a.on<b.on);});
  std::map<int,double> off;for(size_t i=0;i<m.size();){double t=m[i].t;std::vector<Midi> on;size_t j=i;
   for(;j<m.size()&&m[j].t<t+1e-6;j++){auto&e=m[j];if(e.note<36){int k=e.note-24;if(e.on){usedWhileHeld=false;if(k<=4){latched=art;art=k;}if(k==5)slide=true;if(k==6)ring=true;if(k==7){g.add(at(t),4,0,.35f,0,0);std::fill(busy,busy+7,0.);}if(k==8)for(int n=36;n<128;n++)if(held[n])g.add(at(t),2,n-7,0,0,strOf[n]);}
      else{if(k==5)slide=false;if(k==6){ring=false;for(int s=1;s<7;s++){busy[s]=0;g.add(at(t),3,0,1.2f,0,s);}}}}
     else if(e.on)on.push_back(e);
     else{held[e.note]=false;if(!ring&&strOf[e.note]){int s=strOf[e.note];bool taken=false;for(int n=36;n<128;n++)if(held[n]&&strOf[n]==s)taken=true;if(!taken){g.add(at(t),3,0,art==HARM?4.f:1.f,0,s);busy[s]=0;}}}}
   i=j;std::sort(on.begin(),on.end(),[](const Midi&a,const Midi&b){return a.note<b.note;});uint32_t used=0;int c=0;
   for(auto&e:on){usedWhileHeld=true;int cnt=0;for(int n=36;n<128;n++)cnt+=held[n];bool leg=on.size()==1&&lastNote&&held[lastNote]&&!ring&&std::abs(e.note-lastNote)<=(slide?12:4)&&art<=MUTE;int64_t T=at(t+c*.011);double len=9;
     for(size_t q=j;q<m.size();q++)if(!m[q].on&&m[q].note==e.note){len=m[q].t-t;break;}
     if(leg&&slide){g.add(T,2,e.note,e.vel,art,lastStr);strOf[e.note]=lastStr;}
     else if(leg&&e.vel<lastVel-.08f){g.add(T,1,e.note,std::max(e.vel,.45f),art,lastStr);strOf[e.note]=lastStr;}
     else{int s=alloc(e.note,t,used);strOf[e.note]=s;if(art==TREM){double st=60/bpm/6;int k=0;for(double u=0;u<len-.02;u+=st,k++){float sw=.62f+.38f*(float)(u/len);g.add(at(t+u),0,e.note,e.vel*sw*(k%2?.80f:.92f)*(1+.08f*r.b()),OPEN,s);}}
       else g.add(T,0,e.note,std::min(1.f,e.vel*(1+.07f*r.b())),art,s,slide?e.note-2:0);busy[s]=t+(ring?99:len);}
     held[e.note]=true;lastNote=e.note;lastStr=strOf[e.note];lastVel=e.vel;lastT=t;c++;}}
  g.go();}
};
int run(int c,char**a,std::vector<Smp>&lib){std::vector<Midi> m;FILE*h=fopen(a[1],"r");double bpm,end;if(fscanf(h,"%lf %lf",&bpm,&end)!=2)return 1;struct X{double t;float v;int k;};std::vector<X> ctl;char k[8];
 while(fscanf(h,"%7s",k)==1){if(k[0]=='n'){Midi e;if(fscanf(h,"%lf %d %d %f",&e.t,&e.on,&e.note,&e.vel)!=4)break;m.push_back(e);}else{X x;if(fscanf(h,"%lf %f",&x.t,&x.v)!=2)break;x.k=k[0];ctl.push_back(x);}}
 bool dry=c>3&&!strcmp(a[3],"dry");
 Guitar G[2];Amp A[2];float dr=1.f;for(int i=0;i<2;i++){G[i].init(&lib,1234+i*777);Perf P(G[i],99+i*31,i?.006:-.002,bpm);P.run(m,end);for(auto&x:ctl)if(x.k!='d')G[i].add((int64_t)((x.t+.02)*SR),x.k=='v'?5:6,(int)x.v,x.v,0,0);G[i].go();A[i].init(i?dr*1.1f:dr,i?1.05f:.97f);G[i].p.vibRate=i?5.0f:5.3f;}
 Room R;R.init(1.5,3800);int N=(int)(end*SR);std::vector<float> o(2*N);
 float dn=1,dt=1;for(int n=0;n<N;n++){for(auto&x:ctl)if(x.k=='d'&&n==(int)(x.t*SR))dt=x.v;dn+=(dt-dn)*.001f;float mk=std::pow(dn,-.705f);float d[2],y[2];for(int i=0;i<2;i++){d[i]=G[i].tick();y[i]=dry?d[i]:A[i].p(d[i]*3.2f*dn)*mk;}float l=0,r=0;if(!dry)R.p((y[0]+y[1])*.5f,l,r);o[2*n]=y[0]*.93f+y[1]*.10f+l*.20f;o[2*n+1]=y[1]*.93f+y[0]*.10f+r*.20f;}
 FILE*w=fopen(a[2],"wb");fwrite(o.data(),4,o.size(),w);fclose(w);return 0;}

int main(int c,char**a){auto lib=load("pack.bin");if(FILE*f=fopen("palm.txt","r")){for(int i=0;i<20;i++)if(fscanf(f,"%f",&PM[i])!=1)break;fclose(f);}if(FILE*f=fopen("tone.txt","r")){for(int i=0;i<32;i++)if(fscanf(f,"%f",&K[i])!=1)break;fclose(f);}
 if(c>1&&!strcmp(a[1],"serve")){char*b[4]={a[0],a[2],a[3],nullptr};for(;;){for(int i=0;i<20;i++)if(scanf("%f",&PM[i])!=1)return 0;if(scanf("%f",&K[7])!=1)return 0;run(3,b,lib);puts("ok");fflush(stdout);}}
 return run(c,a,lib);}
