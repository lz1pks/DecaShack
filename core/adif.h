// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// ADIF log records
#pragma once
#include <algorithm>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
namespace deca {
typedef std::map<std::string,std::string> Adif; // upper-case field name -> value
struct AdifSpan { size_t at,len; }; // where a record stands in the text, from its first tag to the end of <EOR>
inline std::vector<Adif> adifParse(const std::string& a,std::vector<AdifSpan>* where=0){ std::vector<Adif> out; Adif r; size_t from=0; for(size_t p=0;(p=a.find('<',p))!=std::string::npos;){ size_t e=a.find('>',p); if(e==std::string::npos) break; const size_t tag=p; std::string t=a.substr(p+1,e-p-1); for(auto&c:t) c=(char)toupper((unsigned char)c); p=e+1; if(t=="EOH"){ r.clear(); continue; } if(t=="EOR"){ if(!r.empty()){ out.push_back(r); if(where) where->push_back({from,p-from}); } r.clear(); continue; } size_t c=t.find(':'); if(c==std::string::npos) continue; long n=atol(t.c_str()+c+1); if(n<0||p+(size_t)n>a.size()) break; if(r.empty()) from=tag; r[t.substr(0,c)]=a.substr(p,n); p+=n; } return out; }
inline std::string adifGet(const Adif& r,const char* k){ auto i=r.find(k); return i==r.end()?"":i->second; }
inline std::string adifTag(const char* k,const std::string& v){ return v.empty()?"":"<"+std::string(k)+":"+std::to_string(v.size())+">"+v+" "; }
inline std::string adifKey(const Adif& r){ std::string m=adifGet(r,"SUBMODE"),s; if(m.empty()) m=adifGet(r,"MODE"); s=adifGet(r,"CALL")+"|"+adifGet(r,"QSO_DATE")+"|"+adifGet(r,"TIME_ON")+"|"+adifGet(r,"BAND")+"|"+m; for(auto&c:s) c=(char)toupper((unsigned char)c); return s; }
}
