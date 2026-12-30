// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// JS8: message packing against JS8Call's own output, waveform and decoder at low signal levels, putting frames together.
#include "../core/js8.h"
#include <cmath>
#include <cstdio>
#include <random>
using namespace deca; typedef std::string S; static int bad=0,n=0; static void ck(bool c,const char* w){ n++; if(!c){ bad++; printf("FAIL %s\n",w); } }
static const char* const REF[][2]={
#include "js8_ref.inc"
};
int main(){ for(auto&r:REF){ S l=r[0]; std::vector<S> p; size_t a=0; for(int i=0;i<4;i++){ size_t q=l.find('|',a); p.push_back(l.substr(a,q-a)); a=q+1; } S o,t; for(auto&f:js8Build(p[0],p[1],p[2],l.substr(a),atoi(p[3].c_str()))){ o+=f.data+"/"+std::to_string(f.bits)+" "; t+=js8Unpack(f).text; } ck(o+"=> "+t==r[1],r[0]); }
  std::mt19937 g(3); std::normal_distribution<float> nd; const double lim[4]={-17,-15,-12,-20}; for(int sp=0;sp<4;sp++){ auto&k=js8Speed(sp);  std::vector<float> x((size_t)((JS8_PRE+k.period-0.6)*12000)); for(auto&v:x) v=nd(g); double A=sqrt(2*pow(10,lim[sp]/10)*2500/6000); int c=0; for(double f:{700.0,1503.3,2222.0}){ auto w=js8Wave(js8Build("LZ1AAA","KN22","LZ2BBB","SNR -0"+std::to_string(c+5),sp)[0],sp,f); size_t s=(size_t)((JS8_PRE+k.start+0.1*c++)*12000); for(size_t i=0;i<w.size()&&s+i<x.size();i++) x[s+i]+=(float)A*w[i]; }
    auto d=js8Decode(sp,x); int ok=0; for(auto&q:d) if(js8Unpack(q.f).text.compare(0,19,"LZ1AAA: LZ2BBB SNR ")==0&&fabs(q.snr-lim[sp])<3&&fabs(q.dt)<0.3) ok++; printf("  %s: 3 weak signals, %d decoded\n",k.name,ok); ck(ok==3&&d.size()<=3,"weak signals"); for(auto&v:x) v=nd(g); ck(js8Decode(sp,x).empty(),"noise gives nothing"); for(auto&v:x) v=0; ck(js8Decode(sp,x).empty(),"silence gives nothing"); }
  { Js8Assembler A; S text="THE QUICK BROWN FOX JUMPS OVER THE LAZY DOG 73"; auto f=js8Build("LZ1AAA","KN22","LZ2BBB","MSG "+text,0); double t=1000; int id=0; for(auto&q:f){ auto c=A.add({q,1500,0,-5,0},t); ck(c.size()==1&&(!id||id==c[0]),"one message"); id=c[0]; A.add({q,1501,0,-5,0},t); t+=15; } auto* m=A.get(id); ck(m&&m->done&&m->from=="LZ1AAA"&&m->to=="LZ2BBB"&&m->cmd==" MSG","assembled header"); S pre="LZ1AAA: LZ2BBB MSG "; ck(m->text.compare(0,pre.size(),pre)==0,"assembled text"); S b=m->text.substr(pre.size()); ck(js8Checksum(m->cmd,b)&&b==text,"checksum"); b[2]='X'; ck(!js8Checksum(m->cmd,b)||b!=text,"damage noticed"); auto l=js8Build("DL/LZ1AA","KN22","K1ABC","SNR?",0); ck(l.size()==2,"long call frames"); int i2=0; for(auto&q:l){ i2=A.add({q,900,0,-5,0},t)[0]; t+=15; } m=A.get(i2); ck(m->from=="DL/LZ1AA"&&m->to=="K1ABC"&&m->cmd==" SNR?"&&m->done,"long call"); A.add({f[0],600,0,-5,0},t); ck(A.expire(t+20).empty()&&A.expire(t+60).size()==1,"expiry"); }
  ck(js8Unpack({"short",0}).type<0&&js8Unpack({"????????????",0}).type<0,"rubbish"); printf("js8: %d checks, %d failed\n%s\n",n,bad,bad?"JS8 FAIL":"JS8 PASS"); return bad!=0; }
