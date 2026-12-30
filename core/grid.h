// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Maidenhead locators: position, great-circle distance (km) and initial bearing. A locator stands for the middle of its square.
#pragma once
#include <cmath>
#include <string>
namespace deca {
inline bool isGrid(std::string g){ for(auto&c:g) if(c>='a'&&c<='z') c-=32; if(g.size()!=4&&g.size()!=6) return false; if(g=="RR73") return false; // "RR73" means roger + 73 on the air
  if(g[0]<'A'||g[0]>'R'||g[1]<'A'||g[1]>'R'||g[2]<'0'||g[2]>'9'||g[3]<'0'||g[3]>'9') return false; return g.size()==4||(g[4]>='A'&&g[4]<='X'&&g[5]>='A'&&g[5]<='X'); }
inline bool gridPos(std::string g,double& lat,double& lon){ if(!isGrid(g)) return false; for(auto&c:g) if(c>='a'&&c<='z') c-=32; lon=(g[0]-'A')*20-180+(g[2]-'0')*2; lat=(g[1]-'A')*10-90+(g[3]-'0'); if(g.size()==6){ lon+=(g[4]-'A')/12.0+1/24.0; lat+=(g[5]-'A')/24.0+1/48.0; } else { lon+=1; lat+=0.5; } return true; }
inline bool gridPath(const std::string& from,const std::string& to,double& km,double& deg){ double a,b,c,d; if(!gridPos(from,a,b)||!gridPos(to,c,d)) return false; const double R=3.14159265358979323846/180; a*=R; b*=R; c*=R; d*=R; double h=pow(sin((c-a)/2),2)+cos(a)*cos(c)*pow(sin((d-b)/2),2); km=2*6371.0088*asin(std::sqrt(h>1?1:h)); deg=atan2(sin(d-b)*cos(c),cos(a)*sin(c)-sin(a)*cos(c)*cos(d-b))/R; if(deg<0) deg+=360; return true; }
}
