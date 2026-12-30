// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "country.h"
#include "embed.h"
#include <algorithm>
#include <mutex>
#include <unordered_map>
#include <cstdlib>
#include <vector>
namespace deca {
typedef std::string S; struct Cty { std::vector<S> name; std::vector<std::pair<double,double>> pos; std::unordered_map<S,int> pre,exact; };
static const Cty& cty(){ static Cty c; static std::once_flag f; std::call_once(f,[]{ const S& t=embedded(EMB_CTY); static const char* const same[][2]={{"Fed. Rep. of Germany","Germany"},{"Asiatic Turkey","Turkey"},{"European Turkey","Turkey"},{"Sicily","Italy"},{"African Italy","Italy"},{"Bear Island","Svalbard"},{"Vienna Intl Ctr","Austria"}}; bool head=true; S cur; for(size_t p=0;p<t.size();){ size_t e=t.find('\n',p); if(e==S::npos) e=t.size(); S l=t.substr(p,e-p); p=e+1;
      if(head){ size_t k=l.find(':'); if(k==S::npos) continue; S n=l.substr(0,k); for(auto&s:same) if(n==s[0]) n=s[1]; c.name.push_back(n); { std::vector<S> h; S y; for(char ch:l) if(ch==':'){ h.push_back(y); y.clear(); } else y+=ch; c.pos.push_back(h.size()>5?std::make_pair(atof(h[4].c_str()),-atof(h[5].c_str())):std::make_pair(0.0,0.0)); } head=false; continue; } int id=(int)c.name.size()-1;
      for(char ch:l){ if(ch!=','&&ch!=';'){ if(ch!=' '&&ch!='\r') cur+=ch; continue; } S x=cur.substr(0,cur.find_first_of("([<{~")); cur.clear(); if(!x.empty()&&x[0]=='=') c.exact[x.substr(1)]=id; else if(!x.empty()) c.pre[x]=id; if(ch==';') head=true; } } }); return c; }
static int prefix(const S& x){ const Cty& c=cty(); for(size_t n=std::min<size_t>(x.size(),8);n;n--){ auto i=c.pre.find(x.substr(0,n)); if(i!=c.pre.end()) return i->second; } return -1; }
static bool dig(char c){ return c>='0'&&c<='9'; } static bool alp(char c){ return c>='A'&&c<='Z'; }
static int whole(const S& x){ const Cty& c=cty(); auto i=c.exact.find(x); if(i!=c.exact.end()) return i->second; if(x.compare(0,3,"KG4")==0&&!(x.size()==5&&alp(x[3])&&alp(x[4]))&&x.size()>3) return prefix("K4"); return prefix(x); } // KG4 plus two letters is Guantanamo, any other KG4 is in the USA
enum { UNKNOWN=-1,SEA=-2,AIR=-3 };
static int entity(const S& in){ S x; for(char ch:in){ if(ch>='a'&&ch<='z') ch-=32; if(alp(ch)||dig(ch)||ch=='/') x+=ch; else if(ch!='<'&&ch!='>') return UNKNOWN; } const Cty& c=cty(); auto nm=[](int i){ return i; }; { auto i=c.exact.find(x); if(i!=c.exact.end()) return nm(i->second); }
  std::vector<S> v; for(size_t p=0;;){ size_t q=x.find('/',p); S w=x.substr(p,q==S::npos?q:q-p); if(!w.empty()) v.push_back(w); if(q==S::npos) break; p=q+1; } char area=0; while(v.size()>1){ const S& w=v.back(); if(w=="MM") return SEA; if(w=="AM") return AIR; if(w.size()==1&&dig(w[0])) area=w[0]; else if(w.size()>1&&w!="QRP"&&w!="QRPP"&&w!="LH"&&w!="PM") break; v.pop_back(); }
  if(v.empty()||v[0].empty()) return UNKNOWN; if(v.size()==1){ S w=v[0]; if(w.size()<3) return UNKNOWN; if(area){ if(w.size()>3&&S("AKNW").find(w[0])!=S::npos&&S("HLP").find(w[1])!=S::npos&&dig(w[2])) return nm(prefix("K1")); size_t k=1; while(k<w.size()&&!dig(w[k])) k++; if(k<w.size()&&w[k]!=area){ w[k]=area; return nm(prefix(w)); } } return nm(whole(w)); }
  const S &a=v[0],&b=v[1]; bool first=a.size()<=b.size(); int r=whole(first?a:b); return nm(r>=0?r:whole(first?b:a)); } // DL/LZ1AA and LZ1AA/DL are both in Germany
S countryOf(const S& in){ int i=entity(in); return i==SEA?"At sea":i==AIR?"In the air":i<0?"":cty().name[i]; }
static S dxcc(const S& n){ return n=="Shetland Islands"?"Scotland":n; } // the country file has it apart for the WAE award only
S dxccOf(const S& in){ int i=entity(in); return i<0?"":dxcc(cty().name[i]); }
std::vector<S> dxccList(){ std::vector<S> v; for(auto&n:cty().name) v.push_back(dxcc(n)); std::sort(v.begin(),v.end()); v.erase(std::unique(v.begin(),v.end()),v.end()); return v; }
bool countryPos(const S& in,double& la,double& lo){ int i=entity(in); if(i<0) return false; la=cty().pos[i].first; lo=cty().pos[i].second; return true; }
}
