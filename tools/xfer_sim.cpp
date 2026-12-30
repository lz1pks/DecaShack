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

// xfer <ch> <snr> <bytes> <seed> avg|pep <lat> : time of one transfer
int main(int c,char**v){ int ch=atoi(v[1]); double snr=atof(v[2]); size_t N=atoi(v[3]); uint32_t seed=atoi(v[4]); bool pep=!strcmp(v[5],"pep"); double lat=atof(v[6]);
 ChannelCfg cc=channelProfile(ch,snr); cc.freqOff=11.3; Sim s(cc,seed,pep,lat);
 std::vector<uint8_t> data(N); std::mt19937 g(seed); for(auto&x:data)x=(uint8_t)g(); size_t got=0; bool bad=false; double tEnd=-1;
 s.b.l.onRaw=[&](const uint8_t*d,size_t n){ if(got+n>N||memcmp(d,&data[got],n)) bad=true; got+=n; if(got>=N&&tEnd<0) tEnd=s.t; };
 s.a.l.connect("LZ2BBB"); double t0=-1; const char*st="ok";
 while(s.t<10800){ s.step(); if(t0<0&&s.a.l.state()==Link::ISS){ t0=s.t; s.a.l.sendRaw(data); } if(tEnd>=0) break; if(s.a.l.state()==Link::IDLE){ st=t0<0?"NOCONNECT":"LOST"; break; } }
 if(tEnd<0&&!strcmp(st,"ok")) st="TIMEOUT"; if(bad) st="CORRUPT";
 printf("%d %s %g %zu seed %u conn %.1f xfer_bps %.0f sess_bps %.0f %s\n",ch,v[5],snr,N,seed,t0,tEnd<0?0.0:got*8/(tEnd-t0),tEnd<0?0.0:got*8/tEnd,st); return 0; }
