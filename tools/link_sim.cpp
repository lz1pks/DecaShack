// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Two complete stations over a simulated HF path, sample by sample.
//   link_sim <channel 0-3> <snr> <seconds> [seed] [mode avg|pep] [turnaround latency s]
//   link_sim app <channel> <snr>        message + file both ways, checks integrity
#include "../core/channel.h"
#include "../core/stork_link.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
using namespace deca; using namespace deca::stork;
struct Stn{ Link l; std::vector<float> w; size_t p=0; bool tx=false; std::vector<float> lat; Stn(const char*c,uint32_t s):l(c,s){} };
struct Sim{ Stn a,b; Channel ab,ba; float g; std::vector<float> dA,dB; size_t dl; double t=0;
 Sim(ChannelCfg c,uint32_t seed,bool pep,double lat):a("LZ1AAA",seed*2+1),b("LZ2BBB",seed*2+2),ab(c,seed*7+1),ba(c,seed*7+5),g(pep?1.41421356f:1.f){ a.l.peakNorm=b.l.peakNorm=pep; dl=(size_t)(lat*FS/240)*240; dA.assign(dl,0.f); dB.assign(dl,0.f); }
 void step(){ const int N=240; float oa[N],ob[N],ia[N],ib[N]; auto gen=[&](Stn&s,float*o){ memset(o,0,sizeof(float)*N); if(!s.tx&&s.l.pollTx(s.w)){ s.tx=true; s.p=0; } if(s.tx){ for(int i=0;i<N&&s.p<s.w.size();i++) o[i]=s.w[s.p++]*g; } }; gen(a,oa); gen(b,ob);
  auto dly=[&](std::vector<float>&d,float*o){ d.insert(d.end(),o,o+N); memcpy(o,d.data(),sizeof(float)*N); d.erase(d.begin(),d.begin()+N); }; bool ta=a.tx,tb=b.tx; dly(dA,oa); dly(dB,ob); ab.process(oa,ib,N); ba.process(ob,ia,N);
  a.l.rx(ia,N,ta); b.l.rx(ib,N,tb); if(a.tx&&a.p>=a.w.size()){ a.tx=false; a.l.txDone(); } if(b.tx&&b.p>=b.w.size()){ b.tx=false; b.l.txDone(); } t+=N/(double)FS; } };
int main(int c,char**v){
 if(c>1&&!strcmp(v[1],"app")){ Sim s(channelProfile(atoi(v[2]),atof(v[3])),5,true,0.2); std::string gotB,gotA; std::vector<uint8_t> fB,fA,f1(9000),f2(3000); for(size_t i=0;i<f1.size();i++) f1[i]=(uint8_t)(i*i>>3^i); for(size_t i=0;i<f2.size();i++) f2[i]=(uint8_t)(i%50);
  for(Stn*x:{&s.a,&s.b}) x->l.onLog=[&s,x](const std::string&m){ printf("%7.1f %s: %s\n",s.t,x==&s.a?"A":"B",m.c_str()); }; std::string bc;
  s.b.l.onText=[&](const std::string&f,const std::string&t,bool b){ (b?bc:gotB)=t; printf("%7.1f B got%s from %s: %s\n",s.t,b?" broadcast":"",f.c_str(),t.c_str()); }; s.a.l.onText=[&](const std::string&f,const std::string&t,bool){ gotA=t; printf("%7.1f A got from %s: %s\n",s.t,f.c_str(),t.c_str()); };
  s.b.l.onFile=[&](const std::string&n,const std::vector<uint8_t>&d){ fB=d; printf("%7.1f B file %s %zu\n",s.t,n.c_str(),d.size()); }; s.a.l.onFile=[&](const std::string&n,const std::vector<uint8_t>&d){ fA=d; printf("%7.1f A file %s %zu\n",s.t,n.c_str(),d.size()); };
  s.a.l.broadcast("CQ CQ de LZ1AAA KN22 testing Stork broadcast, longer than one slot"); while(s.t<14) s.step();
  s.a.l.connect("lz2bbb"); bool sent=false,sb=false,d=false; while(s.t<900){ s.step(); if(!sent&&s.a.l.state()==Link::ISS){ s.a.l.sendText("Hello Boris, 73!"); s.a.l.sendFile("..\\..\\evil/photo.jpg",f1); sent=true; } if(!sb&&!gotB.empty()){ s.b.l.sendText("Hi, copy you fine"); s.b.l.sendFile("log.txt",f2); sb=true; } if(!d&&fB==f1&&fA==f2){ s.a.l.disconnect(); d=true; } if(d&&s.a.l.state()==Link::IDLE&&s.b.l.state()==Link::IDLE&&s.a.l.idleTx()&&s.b.l.idleTx()) break; }
  bool ok=d&&gotA=="Hi, copy you fine"&&gotB=="Hello Boris, 73!"&&(bc.size()>60||atof(v[3])<0)&&s.t<899; printf("APP TEST ch%s snr%s: %s at %.0f s\n",v[2],v[3],ok?"PASS":"FAIL",s.t); return !ok; }
 int ch=atoi(v[1]); double snr=atof(v[2]),T=atof(v[3]); uint32_t seed=c>4?atoi(v[4]):1; bool pep=c>5&&!strcmp(v[5],"pep"); ChannelCfg cc=channelProfile(ch,snr); cc.freqOff=11.3; Sim s(cc,seed,pep,c>6?atof(v[6]):0.1);
 std::vector<uint8_t> data(1<<20); std::mt19937 g(seed); for(auto&x:data)x=(uint8_t)g(); size_t got=0; bool bad=false; s.b.l.onRaw=[&](const uint8_t*d,size_t n){ if(got+n>data.size()||memcmp(d,&data[got],n)) bad=true; got+=n; };
 s.a.l.connect("LZ2BBB"); double t0=-1,t1=-1; size_t g0=0; bool lost=false; while(s.t<T+200){ s.step(); if(t0<0&&s.a.l.state()==Link::ISS){ t0=s.t; s.a.l.sendRaw(data); } if(t0>=0&&t1<0&&s.t>t0+40){ t1=s.t; g0=got; } if(t1>=0&&s.t>t1+T) break; if(t0>=0&&s.a.l.state()==Link::IDLE){ lost=true; break; } if(t0<0&&s.a.l.state()==Link::IDLE) break; }
 auto&st=s.b.l.stats; printf("%d %s %.1f net_bps %.0f lvl %d ok %d bad %d to %d %s\n",ch,pep?"pep":"avg",snr,t1<0?0.0:(got-g0)*8/(s.t-t1),st.rxLevel,st.slotsOk,st.slotsBad,s.a.l.stats.timeouts,bad?"CORRUPT":lost?"LOST":t0<0?"NOCONNECT":"clean"); return bad; }
