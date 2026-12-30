// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "awards.h"
#include "country.h"
#include "grid.h"
namespace deca {
static std::string up(std::string s){ for(auto&c:s) c=(char)toupper((unsigned char)c); return s; }
int bandIndex(const std::string& b){ std::string x=up(b); for(int i=0;i<NBANDS;i++){ std::string n; for(const wchar_t* p=BANDS[i].name;*p;p++) if(*p!=' ') n+=(char)toupper((int)*p); if(n==x) return i; } return -1; }
static int recBand(const Adif& r){ int b=bandIndex(adifGet(r,"BAND")); return b<0?bandOf((long long)(atof(adifGet(r,"FREQ").c_str())*1e6+0.5)):b; }
// Confirmed as ARRL counts it: a paper card or LoTW. An eQSL does not count for DXCC.
bool confirmed(const Adif& r){ for(const char* k:{"QSL_RCVD","LOTW_QSL_RCVD"}){ std::string v=up(adifGet(r,k)); if(v=="Y"||v=="V") return true; } std::string g=up(adifGet(r,"CREDIT_GRANTED")); return g.find("DXCC")!=std::string::npos; }
Awards awardsOf(const std::string& a){ Awards o; std::map<std::string,AwardRow> c,g; for(auto&n:dxccList()) c[n].name=n; for(auto&r:adifParse(a)){ int b=recBand(r); unsigned bit=b<0?0:1u<<b; const unsigned ANY=1u<<NBANDS; bool q=confirmed(r); auto put=[&](AwardRow& x){ x.w|=bit|ANY; if(q) x.c|=bit|ANY; }; std::string n=dxccOf(adifGet(r,"CALL")); if(!n.empty()){ auto i=c.find(n); if(i!=c.end()) put(i->second); } std::string l=up(adifGet(r,"GRIDSQUARE")).substr(0,4); if(isGrid(l)){ AwardRow& x=g[l]; x.name=l; put(x); } }
  auto fin=[](std::map<std::string,AwardRow>& m,std::vector<AwardRow>& v,int* w,int* q){ for(auto&i:m){ for(int b=0;b<=NBANDS;b++){ w[b]+=i.second.w>>b&1; q[b]+=i.second.c>>b&1; } v.push_back(i.second); } }; fin(c,o.countries,o.cw,o.cc); fin(g,o.grids,o.gw,o.gc); return o; }
void Worked::add(const std::string& call,int b){ std::string n=dxccOf(call); if(!n.empty()) c_[n]|=b<0?0:1u<<b; }
void Worked::load(const std::string& a){ clear(); for(auto&r:adifParse(a)) add(adifGet(r,"CALL"),recBand(r)); }
Need Worked::need(const std::string& call,int b) const { std::string n=dxccOf(call); if(n.empty()) return Need::NO; auto i=c_.find(n); return i==c_.end()?Need::COUNTRY:b>=0&&!(i->second>>b&1)?Need::BAND:Need::NO; }
}
