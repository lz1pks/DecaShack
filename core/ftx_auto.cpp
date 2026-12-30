// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "ftx_auto.h"
#include <algorithm>
#include <cmath>
#include <sstream>
namespace deca {
static std::vector<std::string> split(const std::string& s){ std::istringstream i(s); std::vector<std::string> v; std::string w; while(i>>w) v.push_back(w); return v; }
static std::string bare(std::string c){ c.erase(std::remove_if(c.begin(),c.end(),[](char x){ return x=='<'||x=='>'; }),c.end()); return c; }
static bool call(const std::string& s){ bool d=false,a=false; if(s.size()<3) return false; for(char c:s){ d|=isdigit((unsigned char)c)!=0; a|=isalpha((unsigned char)c)!=0; } return a&&d&&s.find('.')==std::string::npos; }
void FtxAuto::start(Kind k,FtxQso& q,double now){ kind=k; queue_.clear(); skip_.clear(); tries_=0; if(now-lastT_>slot*2) last_.clear(); if(q.step>=1&&q.step<=5&&!q.cqWait&&!q.dx.empty()) return; if(k==CQ) q.callCq(); else { q.step=0; q.cqWait=false; q.dx.clear(); } q.done=false; }
void FtxAuto::done(FtxQso& q){ if(!q.done) return; if(finished) finished(q); q.done=false; q.step=0; skip_[q.dx]=1e18; tries_=0; }
void FtxAuto::next(double now,FtxQso& q,int& par,float& freq){ tries_=0; while(!queue_.empty()){ Call c=queue_.front(); queue_.pop_front(); if(now-c.t>slot*9) continue; q.answer(c.line,c.snr); if(!q.step) continue; par=1-c.parity; say("Answering "+c.call); return; }
  if(kind==CQ){ if(!q.cqWait||q.step!=6) q.callCq(); return; } q.step=0; q.cqWait=false; if(now-lastT_>slot*1.6) return; const FtxDecode* b=0; std::string bc;
  for(auto&d:last_){ std::string c,g; if(!ftxIsCq(d.text,&c,&g)||c==q.my||!call(c)||(worked&&worked(c))) continue; auto s=skip_.find(c); if(s!=skip_.end()&&now<s->second) continue; auto w=split(d.text); std::string to=w.size()>2&&bare(w[1])!=c?w[1]:""; // "CQ DX", "CQ NA"...: call only if we are wanted
    if(!to.empty()&&to!="POTA"&&to!="SOTA"&&to!="QRP"&&!(to=="DX"&&km&&!g.empty()&&km(g)>=4000)) continue; if(!b||d.snr>b->snr){ b=&d; bc=c; } }
  if(b){ q.answer(b->text,(int)lrintf(b->snr)); par=1-lastPar_; freq=b->freq; say("Calling "+bc); } }
void FtxAuto::batch(const std::vector<FtxDecode>& d,int parity,double now,FtxQso& q,int& par,float& freq){ if(kind==OFF) return; last_=d; lastPar_=parity; lastT_=now; bool active=q.step&&!q.cqWait&&!q.dx.empty(),moved=false,busy=false;
  for(auto&x:d){ auto w=split(x.text); if(w.size()<2) continue; std::string to=bare(w[0]),from=bare(w[1]); if(to==q.my){ if(active&&from==q.dx){ if(!moved){ int s=q.step; moved=q.onDecode(x.text,(int)lrintf(x.snr)); if(q.step!=s||q.done) tries_=0; } continue; }
      std::string e=w.size()>2?w[2]:""; if(!call(from)||e=="73"||e=="RR73"||e=="RRR") continue; bool have=false; for(auto&c:queue_) if(c.call==from){ c.line=x.text; c.snr=(int)lrintf(x.snr); c.parity=parity; c.t=now; have=true; } if(!have){ Call c{from,x.text,(int)lrintf(x.snr),parity,now}; auto p=queue_.end(); while(p!=queue_.begin()&&(p-1)->t==now&&(p-1)->snr<c.snr) --p; queue_.insert(p,c); } }
    else if(active&&from==q.dx&&to!="CQ"&&call(to)&&q.step<=2) busy=true; }
  if(active){ if(q.done) done(q); else if(busy&&!moved){ say(q.dx+" is working another station"); skip_[q.dx]=now+slot*8; q.step=0; } else if(!moved&&tries_>=(q.step<=2?maxFirst:maxNext)){ say("No answer from "+q.dx); skip_[q.dx]=now+600; q.step=0; } }
  if(!q.step||q.cqWait) next(now,q,par,freq); }
void FtxAuto::sent(double now,FtxQso& q,int& par,float& freq){ if(kind==OFF||!q.step) return; if(q.step<6) tries_++; q.onSent(); if(q.done){ done(q); if(kind==CQ||!queue_.empty()) next(now,q,par,freq); } }
}
