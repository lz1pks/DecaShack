// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Clock correction: time server answers, choice of the best one, and the error taken from received signals.
#include "../core/clock.h"
#include <cmath>
#include <cstdio>
using namespace deca; typedef std::string S; static int bad=0,n=0; static void ck(bool c,const char* w){ n++; if(!c){ bad++; printf("FAIL %s\n",w); } }
static void put(S& p,size_t k,double unix_){ double s=unix_+2208988800.0; uint64_t q=(uint64_t)floor(s),f=(uint64_t)((s-floor(s))*4294967296.0),v=(q&0xffffffffu)<<32|f; for(int i=0;i<8;i++) p[k+i]=(char)(v>>(56-8*i)); }
static S answer(const S& q,double t2,double t3,int stratum=2,int li=0){ S p(48,'\0'); p[0]=(char)(li<<6|4<<3|4); p[1]=(char)stratum; p.replace(24,8,q.substr(40,8)); put(p,32,t2); put(p,40,t3); return p; }
int main(){ const uint64_t id=0x0123456789abcdefull; S q=ntpRequest(id),why; NtpSample s; ck(q.size()==48&&(q[0]&7)==3&&((q[0]>>3)&7)==4&&(unsigned char)q[40]==1&&(unsigned char)q[47]==0xef,"request"); { bool z=true; for(int i=1;i<40;i++) z&=q[i]==0; ck(z,"the request says nothing about this PC"); }
  // PC 1.7 s slow, 40 ms on the way there, 60 ms back, server needs 5 ms
  double now=1798272000.25,t1=now-1.7,t4=now-1.7+0.105; ck(ntpAnswer(answer(q,now+0.040,now+0.045),id,t1,t4,s,why)&&fabs(s.offset-1.69)<0.0011&&fabs(s.delay-0.1)<0.001,"slow PC"); ck(ntpAnswer(answer(q,now,now),id,now+3600,now+3600.02,s,why)&&fabs(s.offset+3600.01)<0.001,"an hour fast");
  double y37=2114380800.5; ck(ntpAnswer(answer(q,y37,y37),id,y37-1,y37-1,s,why)&&fabs(s.offset-1)<0.001,"after 2036, when the NTP seconds start again"); ck(ntpAnswer(answer(q,now,now),id,now-4.1e8,now-4.1e8,s,why)&&fabs(s.offset-4.1e8)<0.01,"PC with an empty clock battery");
  ck(!ntpAnswer(answer(q,now,now),id+1,now,now,s,why),"another question"); ck(!ntpAnswer(answer(q,now,now,0),id,now,now,s,why),"refused"); ck(!ntpAnswer(answer(q,now,now,16),id,now,now,s,why),"stratum 16"); ck(!ntpAnswer(answer(q,now,now,2,3),id,now,now,s,why),"server not set"); ck(!ntpAnswer(answer(q,now,now),id,now-3,now,s,why),"too slow"); ck(!ntpAnswer(answer(q,now,now).substr(0,47),id,now,now,s,why),"cut"); ck(!ntpAnswer(q,id,now,now,s,why),"echo of the question"); { S z=answer(q,now,now); for(int i=32;i<48;i++) z[i]=0; ck(!ntpAnswer(z,id,now,now,s,why),"no time"); } ck(!ntpAnswer("",id,now,now,s,why),"empty");
  ck(!ntpBest({},s)&&!ntpBest({{1,0.01}},s),"one answer is not enough"); ck(ntpBest({{1.30,0.40},{1.20,0.02},{1.21,0.05}},s)&&s.offset==1.20,"quickest"); ck(!ntpBest({{1.2,0.02},{5,0.03}},s),"answers that disagree"); ck(ntpBest({{9,0.3},{1.2,0.02},{1.21,0.03}},s)&&s.offset==1.2,"one wrong");
  { SignalClock c; double m=0; std::vector<S> a={"K1ABC","DL1XYZ","F5ABC","G4ABC"}; ck(!c.add({1.4f,1.5f,1.6f,1.5f},a,m),"one slot is not enough"); ck(c.add({1.5f,1.4f,1.5f,2.9f},a,m)&&fabs(m+1.5)<0.11,"signals late: clock is fast"); ck(!c.add({1.5f,1.5f,1.5f,1.5f},a,m),"starts again afterwards"); }
  { SignalClock c; double m=0; std::vector<S> a={"K1ABC","DL1XYZ","F5ABC","G4ABC"}; for(int i=0;i<9;i++) ck(!c.add({0.2f,-0.1f,0.3f,0.1f},a,m),"good clock is left alone"); }
  { SignalClock c; double m=0; for(int i=0;i<9;i++) ck(!c.add({2,2,2},{"K1ABC","K1ABC","DL1XYZ"},m),"two stations may be wrong themselves"); } { SignalClock c; double m=0; std::vector<S> a={"K1ABC","DL1XYZ","F5ABC","G4ABC"}; for(int i=0;i<9;i++) ck(!c.add({-1,2,0.1f,1.2f},a,m),"no common error"); }
  { SignalClock c; double m=0; std::vector<S> a={"K1ABC","DL1XYZ","F5ABC","G4ABC"}; c.add({-0.9f,-0.8f,-0.9f,-1.0f},a,m); ck(c.add({-0.9f,-0.8f,-0.9f,-1.0f},a,m)&&fabs(m-0.9)<0.01,"signals early: clock is slow"); }
  printf("clock: %d checks, %d failed\n%s\n",n,bad,bad?"CLOCK FAIL":"CLOCK PASS"); return bad!=0; }
