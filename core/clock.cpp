// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "clock.h"
#include <algorithm>
#include <cmath>
namespace deca {
static uint64_t be(const std::string& p,size_t k,int n){ uint64_t v=0; for(int i=0;i<n;i++) v=v<<8|(unsigned char)p[k+i]; return v; }
static double unixOf(uint64_t t){ uint64_t s=t>>32; if(s<0x80000000u) s+=0x100000000ull; return (double)s-2208988800.0+(double)(t&0xffffffffu)/4294967296.0; } // the 32-bit seconds since 1900 start again in 2036
std::string ntpRequest(uint64_t n){ std::string p(48,'\0'); p[0]=0x23; for(int i=0;i<8;i++) p[40+i]=(char)(n>>(56-8*i)); return p; }
bool ntpAnswer(const std::string& p,uint64_t nonce,double t1,double t4,NtpSample& s,std::string& why){ if(p.size()<48||(p[0]&7)!=4){ why="not a time server answer"; return false; } if(be(p,24,8)!=nonce){ why="answer to another question"; return false; } int st=(unsigned char)p[1]; if(st==0){ why="the server refused"; return false; } if(((unsigned char)p[0]>>6)==3||st>15){ why="the server itself has no correct time"; return false; }
  if(!be(p,32,8)||!be(p,40,8)){ why="no time in the answer"; return false; } double t2=unixOf(be(p,32,8)),t3=unixOf(be(p,40,8)); s.delay=(t4-t1)-(t3-t2); if(s.delay<-0.05||s.delay>2||t3<t2-0.001){ why="the answer took too long"; return false; } s.delay=std::max(0.0,s.delay); s.offset=((t2-t1)+(t3-t4))/2; return true; }
bool ntpBest(const std::vector<NtpSample>& v,NtpSample& b){ if(v.size()<2) return false; b=*std::min_element(v.begin(),v.end(),[](const NtpSample& x,const NtpSample& y){ return x.delay<y.delay; }); int ok=0; for(auto&s:v) ok+=fabs(s.offset-b.offset)<=(s.delay+b.delay)/2+0.05; return ok>=2; }
bool SignalClock::add(const std::vector<float>& dt,const std::vector<std::string>& calls,double& c){ if(dt.empty()) return false; b_.push_back({dt,calls}); while(b_.size()>4) b_.pop_front(); std::vector<float> v; std::set<std::string> who; for(auto&b:b_){ v.insert(v.end(),b.dt.begin(),b.dt.end()); for(auto&x:b.calls) if(!x.empty()) who.insert(x); } if(b_.size()<2||v.size()<6||who.size()<4) return false;
  std::sort(v.begin(),v.end()); double m=v[v.size()/2],spread=v[v.size()*3/4]-v[v.size()/4]; if(fabs(m)<0.4||spread>0.6) return false; c=-m; b_.clear(); return true; } // signals that come late mean a clock that is ahead
}
