// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "wsjtx.h"
#include <cmath>
#include <cstring>
namespace deca { namespace wsjtx {
typedef std::string S; static const uint32_t MAGIC=0xadbccbda,SCHEMA=2;
struct Out { S b; Out(int type,const S& id){ u32(MAGIC); u32(SCHEMA); u32((uint32_t)type); s(id); } Out& u8(int v){ b+=(char)v; return *this; } Out& u32(uint32_t v){ for(int k=24;k>=0;k-=8) b+=(char)(v>>k); return *this; } Out& u64(uint64_t v){ u32((uint32_t)(v>>32)); return u32((uint32_t)v); } Out& s(const S& t){ u32((uint32_t)t.size()); b+=t; return *this; } Out& f(double v){ uint64_t x; memcpy(&x,&v,8); return u64(x); } Out& t(double e){ double d=floor(e/86400); u64((uint64_t)(2440588+(long long)d)); u32((uint32_t)llround((e-d*86400)*1000)); return u8(1); } }; // t: Julian day number, milliseconds, 1 = UTC
S heartbeat(const S& id,const S& v){ return Out(HEARTBEAT,id).u32(3).s(v).s("").b; }
S status(const S& id,const Status& s){ return Out(STATUS,id).u64((uint64_t)s.dial).s(s.mode).s(s.dxCall).s(s.report).s(s.mode).u8(s.txEnabled).u8(s.transmitting).u8(s.decoding).u32(s.rxDf).u32(s.txDf).s(s.myCall).s(s.myGrid).s(s.dxGrid).u8(0).s("").u8(0).u8(0).u32(0xffffffffu).u32(s.period?s.period:0xffffffffu).s("Default").s(s.txMessage).b; }
S decode(const S& id,const Decode& d,bool n){ return Out(DECODE,id).u8(n).u32(d.ms).u32((uint32_t)d.snr).f(d.dt).u32(d.df).s(d.mode).s(d.text).u8(d.low).u8(0).b; }
S clear(const S& id){ return Out(CLEAR,id).b; }
S close(const S& id){ return Out(CLOSE,id).b; }
S logged(const S& id,const Qso& q){ return Out(LOGGED,id).t(q.off).s(q.call).s(q.grid).u64((uint64_t)q.hz).s(q.mode).s(q.sent).s(q.rcvd).s("").s("").s("").t(q.on).s("").s(q.myCall).s(q.myGrid).s("").s("").s("").b; }
S loggedAdif(const S& id,const S& r){ return Out(ADIF,id).s("\n<adif_ver:5>3.1.0\n<programid:9>DecaShack\n<EOH>\n"+r+" <EOR>").b; }
bool parse(const S& p,In& m){ size_t k=0; bool ok=true; auto u8=[&]()->uint32_t{ if(k+1>p.size()){ ok=false; return 0; } return (unsigned char)p[k++]; }; auto u32=[&]()->uint32_t{ uint32_t v=0; for(int i=0;i<4;i++) v=v<<8|u8(); return v; }; auto str=[&]()->S{ uint32_t n=u32(); if(!ok||n==0xffffffffu) return ""; if(n>p.size()-k){ ok=false; return ""; } S s=p.substr(k,n); k+=n; return s; };
  if(u32()!=MAGIC||!ok) return false; uint32_t sc=u32(); if(sc<1||sc>3) return false; m=In(); m.type=(int)u32(); m.id=str(); if(!ok) return false;
  if(m.type==HALT) m.autoOnly=u8()!=0; else if(m.type==REPLY){ m.d.ms=u32(); m.d.snr=(int)u32(); uint64_t v=u32(); v=v<<32|u32(); memcpy(&m.d.dt,&v,8); m.d.df=u32(); m.d.mode=str(); m.d.text=str(); m.d.low=u8()!=0; } return ok; }
} }
