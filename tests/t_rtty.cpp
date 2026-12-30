// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// RTTY over the simulated channel; "wav <file> <mark 0|1>" writes a signal, "read <file>" decodes raw 16-bit 12 kHz sound (for checks against other programs)
#include "../core/rtty.h"
#include "../core/channel.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <future>
using namespace deca; typedef std::string S;
static int lev(const S& a,const S& b){ std::vector<int> p(b.size()+1),q; for(size_t j=0;j<p.size();j++) p[j]=(int)j; for(size_t i=0;i<a.size();i++){ q=p; p[0]=(int)i+1; for(size_t j=0;j<b.size();j++) p[j+1]=std::min(std::min(p[j],q[j+1])+1,q[j]+(a[i]!=b[j])); } return p.back(); }
static S strip(const S& s){ S o; for(char c:s) if(c!='\r'&&c!='\n') o+=c; size_t a=o.find_first_not_of(' '),b=o.find_last_not_of(' '); return a==S::npos?"":o.substr(a,b-a+1); }
static S run(const S& m,int ch,double snr,double df,uint32_t seed,bool high=true,bool rxHigh=true,double ppm=0){ auto in=rttyEncode(m,1500+df,high); if(ppm!=0){ std::vector<float> r; for(double t=0;t+1<in.size();t+=1+ppm*1e-6){ size_t k=(size_t)t; r.push_back((float)(in[k]+(in[k+1]-in[k])*(t-k))); } in=r; } for(auto&v:in) v*=1.41421356f; std::vector<float> x(12000*2,0.f); x.insert(x.end(),in.begin(),in.end()); x.insert(x.end(),12000*2,0.f); std::vector<float> o(x.size()); Channel c(channelProfile(ch,snr),seed); c.process(x.data(),o.data(),(int)x.size());
  RttyRx r; r.setMarkHigh(rxHigh); r.setFreq(1500); S t; for(size_t i=0;i+240<=o.size();i+=240) t+=r.process(&o[i],240); return strip(t); }
int main(int c,char** a){ const S m="CQ CQ CQ DE LZ1AAA LZ1AAA K UR RST 599 599 QTH SOFIA NAME IVAN HR 14.085 MHZ, WX 21C? TU 73 DE LZ2BBB/P K"; int bad=0;
  if(c>3&&!strcmp(a[1],"wav")){ auto w=rttyEncode(m,1500,atoi(a[3])!=0); FILE* f=fopen(a[2],"wb"); std::vector<float> z(12000,0.f); w.insert(w.begin(),z.begin(),z.end()); w.insert(w.end(),z.begin(),z.end()); for(float v:w){ short s=(short)(v*12000); fwrite(&s,2,1,f); } fclose(f); puts(m.c_str()); return 0; }
  if(c>2&&!strcmp(a[1],"read")){ FILE* f=fopen(a[2],"rb"); RttyRx r; r.setFreq(c>3?atof(a[3]):1500); short s[240]; S t; while(fread(s,2,240,f)==240){ float x[240]; for(int i=0;i<240;i++) x[i]=s[i]/32768.f; t+=r.process(x,240); } fclose(f); puts(t.c_str()); return 0; }
  auto T=[&](const char* n,int ch,double snr,double df,double lim,bool h=true,double ppm=0){ const int R=16; int e=0,we=-1; S w; std::vector<std::future<S>> fu; for(int k=0;k<R;k++) fu.push_back(std::async(std::launch::async,[=]{ return run(m,ch,snr,df,300+k,h,h,ppm); })); for(auto&f:fu){ S s=f.get(); int l=lev(m,s); e+=l; if(l>we){ we=l; w=s; } } double r=100.0*e/(R*m.size()); bool ok=r<=lim; bad|=!ok; printf("%-28s snr %5.1f: errors %5.1f %% (limit %.0f) %s\n",n,snr,r,lim,ok?"ok":"FAIL"); if(c>1) printf("   [%s]\n",w.c_str()); };
  T("clean",0,30,0,0); T("mark low",0,30,0,0,false); T("weak",0,-3,0,3); T("weaker",0,-6,0,15); T("weakest",0,-8,0,50); T("tuned 20 Hz off",0,5,20,3); T("tuned 20 Hz off",0,5,-20,3); T("Good fading",1,10,0,6); T("Moderate fading",2,10,5,8); T("Poor fading",3,10,0,15); T("clock 200 ppm",0,10,0,1,true,200);
  { S s=run(m,0,30,0,1,true,false); bool ok=lev(m,s)>(int)m.size()/2; bad|=!ok; printf("wrong sideband is not read: %s\n",ok?"ok":"FAIL"); } S k; for(int i=33;i<127;i++) if(rttyKnown((char)i)&&!islower(i)) k+=(char)i; { S s=run("ABC "+k+" 1 A 2 B",0,30,0,1); bool ok=s=="ABC "+k+" 1 A 2 B"; bad|=!ok; printf("all %d characters: %s\n",(int)k.size(),ok?"ok":"FAIL"); if(!ok) printf("[%s]\n[%s]\n",k.c_str(),s.c_str()); }
  { int n=0; std::mt19937 g(5); std::normal_distribution<float> N; RttyRx r; for(int i=0;i<12000*600;i+=240){ float x[240]; for(auto&v:x) v=N(g); n+=(int)r.process(x,240).size(); } bool ok=n<=60; bad|=!ok; printf("characters printed in 10 min of noise: %d %s\n",n,ok?"ok":"FAIL"); }
  puts(bad?"RTTY FAIL":"RTTY PASS"); return bad; }
