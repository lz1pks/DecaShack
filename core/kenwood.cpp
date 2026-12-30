// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "kenwood.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
namespace deca { namespace kenwood {
std::string setFreq(long long hz){ char b[32]; if(hz<500000||hz>450000000) return ""; snprintf(b,sizeof b,"FA%011lld;",hz); return b; }
std::string setMode(int m){ if(m<1||m>9||m==8) return ""; char b[8]; snprintf(b,sizeof b,"MD%d;",m); return b; }
bool parseIF(const std::string& r,Status& s){ if(r.size()!=38||r.compare(0,2,"IF")||r[37]!=';') return false; for(int i=2;i<13;i++) if(r[i]<'0'||r[i]>'9') return false; s.freq=atoll(r.substr(2,11).c_str()); s.tx=r[28]=='1'; s.mode=r[29]-'0'; s.valid=true; return true; }
int parseId(const std::string& r){ return r.size()>=6&&!r.compare(0,2,"ID")?atoi(r.c_str()+2):0; }
const char* modeName(int m){ static const char* n[]={"?","LSB","USB","CW","FM","AM","FSK","CW-R","?","FSK-R"}; return m>=0&&m<=9?n[m]:"?"; }
bool parseFreq(const std::string& in,long long& hz){ std::string t; for(char c:in){ if(c==',') c='.'; if((c>='0'&&c<='9')||c=='.') t+=c; else if(c!=' ') return false; } if(t.empty()) return false; int dots=(int)std::count(t.begin(),t.end(),'.'); double v;
  if(dots>=2){ t.erase(std::remove(t.begin(),t.end(),'.'),t.end()); v=atof(t.c_str()); } else { v=atof(t.c_str()); if(v<500) v*=1e6; else if(v<500000) v*=1e3; } hz=(long long)llround(v); return (hz>=500000&&hz<=74800000)||(hz>=118000000&&hz<=450000000); } // between them no radio here transmits: a typing error
std::string formatFreq(long long hz){ char b[32]; snprintf(b,sizeof b,"%lld.%03lld.%03lld",hz/1000000,hz/1000%1000,hz%1000); return b; }
}}
