// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "spots.h"
#include "country.h"
#include "freqs.h"
#include "ftx.h"
#include "grid.h"
#include <algorithm>
namespace deca {
typedef std::string S;
static S up(S s){ for(auto&c:s) c=(char)toupper((unsigned char)c); return s; }
static S base(const S& c){ S b; size_t p=0; for(;;){ size_t q=c.find('/',p); S w=c.substr(p,q==S::npos?q:q-p); if(w.size()>b.size()) b=w; if(q==S::npos) return b; p=q+1; } }
bool spotCall(const S& c0,const S& me){ if(c0.size()==4&&isalpha((unsigned char)c0[0])&&isalpha((unsigned char)c0[1])&&isdigit((unsigned char)c0[2])&&isdigit((unsigned char)c0[3])) return false; /* KN22, RR73 */ S c=up(c0); bool d=false,a=false; if(c.size()<3||c.size()>12) return false; for(char x:c){ if(x>='0'&&x<='9') d=true; else if(x>='A'&&x<='Z') a=true; else if(x!='/') return false; } return d&&a&&!me.empty()&&base(c)!=base(up(me))&&!countryOf(c).empty(); }
bool spotFromFtx(const S& t,const S& me,Spot& s){ S c,g; if(!ftxIsCq(t,&c,&g)){ std::vector<S> w; S x; for(char ch:t+" "){ if(ch!=' ') x+=ch; else if(!x.empty()){ w.push_back(x); x.clear(); } } if(w.size()<3||!isGrid(w.back())) return false; c=w[1]; g=w.back(); } if(!spotCall(c,me)) return false; s.call=up(c); s.grid=isGrid(g)?up(g):""; return true; } // a call in <> was looked up from a short code and may be wrong: spotCall refuses it
std::string callAt(const std::string& t,size_t p){ auto w=[](char c){ return (c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='/'; }; if(p>=t.size()||!w(t[p])) return ""; size_t a=p,b=p+1; while(a>0&&w(t[a-1])) a--; while(b<t.size()&&w(t[b])) b++; std::string c=t.substr(a,b-a); for(char&x:c) if(x>='a'&&x<='z') x-=32; return spotCall(c,"-")?c:""; }
uint32_t spotTime(const S& h,uint32_t now){ if(h.size()<6) return now; int v=atoi(h.substr(0,6).c_str()),sec=v/10000*3600+v/100%100*60+v%100; uint32_t t=now-now%86400+sec; return t>now+30?t-86400:t; }
bool SpotQueue::add(const Spot& s){ S k=s.call+"|"+s.mode+"|"+std::to_string(bandOf(s.hz)); auto i=last_.find(k); if(i!=last_.end()&&s.time-i->second.t<(uint32_t)REPEAT&&(i->second.grid||s.grid.empty())) return false; last_[k]={s.time,!s.grid.empty()}; if((int)q_.size()>=MOST) q_.erase(q_.begin()); q_.push_back(s); if(last_.size()>5000) for(auto j=last_.begin();j!=last_.end();){ if(s.time-j->second.t>=(uint32_t)REPEAT) j=last_.erase(j); else ++j; } return true; }
std::vector<Spot> SpotQueue::take(uint32_t now){ std::vector<Spot> o; for(auto&s:q_) if(now<=s.time||now-s.time<=(uint32_t)KEEP) o.push_back(s); q_.clear(); return o; }
static void n(S& o,uint64_t v,int b){ while(b--) o+=(char)(v>>(8*b)&255); }
static void str(S& o,const S& s,size_t most){ S x=s.substr(0,most); o+=(char)x.size(); o+=x; }
static S set(int id,S body){ while(body.size()%4) body+='\0'; S o; n(o,id,2); n(o,body.size()+4,2); return o+body; }
std::vector<S> spotPackets(const SpotReceiver& r,const std::vector<Spot>& s,uint32_t& seq,uint32_t id,uint32_t now){ // field numbers: private enterprise 30351
  auto field=[](S& o,int f,int len){ n(o,0x8000+f,2); n(o,len,2); n(o,30351,4); }; const int V=0xffff; S ts,tr,rx; n(ts,0x50e3,2); n(ts,7,2); field(ts,1,V); field(ts,5,5); field(ts,6,1); field(ts,10,V); field(ts,3,V); field(ts,11,1); n(ts,150,2); n(ts,4,2); n(tr,0x50e2,2); n(tr,5,2); n(tr,1,2); for(int f:{2,4,8,9,13}) field(tr,f,V);
  str(rx,r.call,32); str(rx,r.grid,16); str(rx,r.software,80); str(rx,"",0); str(rx,r.rig,128); S head=set(2,ts)+set(3,tr)+set(0x50e2,rx); std::vector<S> out; S body; int cnt=0; auto flush=[&]{ if(!cnt) return; S x=head+set(0x50e3,body),p; n(p,10,2); n(p,16+x.size(),2); n(p,now,4); n(p,seq,4); n(p,id,4); out.push_back(p+x); seq+=cnt; cnt=0; body.clear(); };
  for(auto&q:s){ S e; str(e,q.call,32); n(e,(uint64_t)q.hz,5); n(e,(uint8_t)(int8_t)std::max(-127,std::min(127,q.snr)),1); str(e,q.mode,16); str(e,q.grid,16); n(e,1,1); n(e,q.time,4); if(16+head.size()+4+body.size()+e.size()+3>952) flush(); body+=e; cnt++; } flush(); return out; }
}
