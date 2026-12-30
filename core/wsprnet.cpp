// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "wsprnet.h"
#include <cmath>
#include <cstdio>
#include <ctime>
namespace deca {
static std::string enc(const std::string& s){ std::string o; char b[4]; for(unsigned char c:s){ if((c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='-'||c=='.'||c=='_'||c=='~') o+=(char)c; else { snprintf(b,4,"%%%02X",c); o+=b; } } return o; }
std::string wsprnetForm(const NetSpot& s,const std::string& me,const std::string& grid,double dial,const std::string& ver){
  const time_t t=(time_t)s.slot; const tm* g=gmtime(&t); if(!g) return ""; const tm u=*g; std::string o; auto add=[&](const char* k,const std::string& v){ o+=(o.empty()?"":"&")+std::string(k)+"="+enc(v); }; char b[40]; auto f=[&](const char* fm,double v){ snprintf(b,40,fm,v); return std::string(b); };
  add("function","wspr"); snprintf(b,40,"%02d%02d%02d",u.tm_year%100,u.tm_mon+1,u.tm_mday); add("date",b); snprintf(b,40,"%02d%02d",u.tm_hour,u.tm_min); add("time",b);
  add("sig",std::to_string(s.snr)); add("dt",f("%.1f",std::floor(s.dt*10+0.5)/10+0.0)); add("drift",std::to_string((int)std::lround(s.drift))); add("tqrg",f("%.6f",s.mhz)); add("tcall",s.call); add("tgrid",s.grid); add("dbm",std::to_string(s.dbm));
  add("version",ver.substr(0,10)); add("rcall",me); add("rgrid",grid); add("rqrg",f("%.6f",dial+0.0015)); add("mode","2"); return o; } // rqrg is the middle of the WSPR window, as in WSJT-X
SpotAnswer wsprnetAnswer(int st,const std::string& b){ if(st!=200) return SpotAnswer::RETRY; return b.find("spot(s) added")!=std::string::npos?SpotAnswer::ADDED:SpotAnswer::REFUSED; }
}
