// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "stations.h"
#include "country.h"
#include "embed.h"
#include "freqs.h"
#include "grid.h"
#include <algorithm>
#include <cmath>
#include <mutex>
namespace deca {
static const double D=3.14159265358979323846/180;
std::string bandsText(unsigned b){ std::string s; for(int i=0;i<NBANDS;i++) if(b>>i&1){ if(!s.empty()) s+=' '; for(const wchar_t* p=BANDS[i].name;*p;p++) if(*p!=L' ') s+=(char)*p; } return s; }
void SessionMap::add(const std::string& call,const std::string& grid,int band,const std::string& mode,double t,bool worked){ std::string c; for(char ch:call) if(ch!='<'&&ch!='>'&&ch!=' ') c+=ch>='a'&&ch<='z'?ch-32:ch; if(c.empty()) return;
  bool nw=!s_.count(c); MapStation& s=s_[c]; unsigned bit=band>=0&&band<31?1u<<band:1u<<31; MapStation o=s; s.call=c; s.heard|=bit; if(worked) s.worked|=bit; s.last=std::max(s.last,t); { double& q=s.at[band>=0&&band<31?band:31]; q=std::max(q,t); } if(!mode.empty()) s.mode=mode;
  if(isGrid(grid)&&!(s.grid.size()==6&&grid.size()==4)){ s.grid=grid; for(auto&x:s.grid) if(x>='a'&&x<='z') x-=32; } if(nw){ s.country=countryOf(c); s.located=countryPos(c,s.lat,s.lon); } if(!s.grid.empty()) s.located=s.exact=gridPos(s.grid,s.lat,s.lon);
  if(nw||s.heard!=o.heard||s.worked!=o.worked||s.grid!=o.grid) v_++; }
unsigned SessionMap::shownKey(double t) const { unsigned k=2166136261u; for(auto&e:s_) k=(k^e.second.since(t))*16777619u; return k; }
double MapView::fwd(double la){ la=std::max(-90.0,std::min(90.0,la)); return 1.25*log(tan(45*D+0.4*la*D))/D; } double MapView::inv(double y){ return 2.5*(atan(exp(0.8*y*D))/D-45); }
static double wrap(double d){ d=fmod(d,360); return d>=180?d-360:d<-180?d+360:d; }
void MapView::clamp(){ scale=std::max(minScale(),std::min(maxScale(),scale)); lon=wrap(lon); double top=fwd(90),half=h/2.0/scale; y=half>=top?0:std::max(half-top,std::min(top-half,y)); }
void MapView::world(double l){ scale=0; lon=l; y=fwd(20); clamp(); }
void MapView::toPix(double la,double lo,double& px,double& py) const { px=w/2.0+wrap(lo-lon)*scale; py=h/2.0-(fwd(la)-y)*scale; }
void MapView::toGeo(double px,double py,double& la,double& lo) const { lo=wrap(lon+(px-w/2.0)/scale); la=inv(std::max(fwd(-90),std::min(fwd(90),y-(py-h/2.0)/scale))); }
void MapView::zoom(double px,double py,double f){ double a=lon+(px-w/2.0)/scale,b=y-(py-h/2.0)/scale; scale*=f; scale=std::max(minScale(),std::min(maxScale(),scale)); lon=a-(px-w/2.0)/scale; y=b+(py-h/2.0)/scale; clamp(); }
void MapView::pan(double dx,double dy){ lon-=dx/scale; y+=dy/scale; clamp(); }
void MapView::fit(const std::vector<std::pair<double,double>>& v){ if(v.empty()) return; std::vector<double> lo; double y0=1e9,y1=-1e9; for(auto&p:v){ lo.push_back(wrap(p.second)); double q=fwd(p.first); y0=std::min(y0,q); y1=std::max(y1,q); } std::sort(lo.begin(),lo.end());
  size_t g=0; double gap=lo[0]+360-lo.back(); for(size_t i=1;i<lo.size();i++) if(lo[i]-lo[i-1]>gap){ gap=lo[i]-lo[i-1]; g=i; } // the widest empty part of the globe stays outside
  double span=360-gap; lon=wrap(lo[g]+span/2); y=(y0+y1)/2; scale=std::min({w*0.80/std::max(span,0.1),h*0.80/std::max(y1-y0,0.1),40.0}); clamp(); }
int placeLabels(std::vector<MapLabel>& v,int w,int h,int th){ std::vector<int> ix(v.size()); for(size_t i=0;i<ix.size();i++) ix[i]=(int)i; std::stable_sort(ix.begin(),ix.end(),[&](int a,int b){ return v[a].prio>v[b].prio; });
  struct R{ int x0,x1,y; }; std::vector<std::vector<R>> row((size_t)std::max(1,h/th+3)); int none=0; auto put=[&](MapLabel& l,int x,int y){ if(x<2||y<2||x+l.w>w-2||y+th>h-2) return false; int r=y/th; for(int k=std::max(0,r-1);k<=r+1&&k<(int)row.size();k++) for(auto&o:row[k]) if(x<o.x1&&x+l.w>o.x0&&y<o.y+th&&y+th>o.y) return false; row[r].push_back({x,x+l.w,y}); l.lx=x; l.ly=y; return l.shown=true; };
  for(int i:ix){ MapLabel& l=v[i]; l.shown=false; int x=(int)l.x,y=(int)l.y; if(x<0||y<0||x>=w||y>=h) continue; bool ok=false; for(int k=0;k<=12&&!ok;k++) for(int s=0;s<(k?2:1)&&!ok;s++){ int dy=(s?-k:k)*th-th/2; ok=put(l,x+7+(k>1?8:0),y+dy)||put(l,x-7-l.w-(k>1?8:0),y+dy); } if(!ok) none++; } return none; }
const GeoMap& geoMap(int lv){ static GeoMap g[2]; static std::once_flag f; std::call_once(f,[]{ const std::string& s=embedded(EMB_MAP); size_t p=0; auto u=[&]()->int{ if(p+2>s.size()) return 0; int v=(unsigned char)s[p]|(unsigned char)s[p+1]<<8; p+=2; return v; };
    auto line=[&]{ GeoLine l; int n=u(); l.x0=l.y0=32767; l.x1=l.y1=-32768; for(int i=0;i<n;i++){ int16_t x=(int16_t)u(),y=(int16_t)u(); l.p.push_back({x,y}); l.x0=std::min(l.x0,x); l.x1=std::max(l.x1,x); l.y0=std::min(l.y0,y); l.y1=std::max(l.y1,y); } return l; };
    for(auto&m:g){ int n=u(); for(int i=0;i<n;i++){ m.land.emplace_back(); for(int r=u();r>0;r--) m.land.back().push_back(line()); } for(int k=u();k>0;k--) m.border.push_back(line()); } }); return g[lv?1:0]; }
}
