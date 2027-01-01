// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "chart.h"
#include "stork_phy.h"
#include <algorithm>
#include <cmath>
#include <map>
namespace deca { typedef std::string S;
const char* const SPEED_NAME[CS_COUNT]={"Speed during the contact","Highest speed","Average speed","Lowest speed"};
std::vector<ChartPoint> chartPoints(const std::vector<Contact>& c,const std::vector<int>& ix,const S& mode,int sp){ std::vector<ChartPoint> o; for(int i:ix){ const Contact& x=c[i]; if(x.mode!=mode) continue;
    if(sp!=CS_STEPS){ double v=sp==CS_HIGH?x.hi:sp==CS_AVG?x.avg:x.lo; if(x.hasSnr&&v>0) o.push_back({x.snr,v,i,-1,x.type}); continue; }
    auto v=courseRead(x.course); for(size_t k=0;k<v.size();k++){ const CourseStep& s=v[k]; if(!s.has||s.rx<=0||s.rxSecs<0.4*x.step) continue; /* too little of this step was data */ S t=x.type; if(!x.mode.compare(0,5,"STORK")&&s.level>=0&&s.level<stork::NLEVELS) t=(x.mode=="STORK FM"?stork::FM:stork::HF).lv[s.level].name; o.push_back({s.snr,s.rx/std::min(s.rxSecs,(double)x.step),i,(double)k*x.step,t}); } }
  return o; }
std::vector<ChartMean> chartMeans(const std::vector<ChartPoint>& p,const S& type){ std::map<int,ChartMean> m; for(auto&q:p) if(type.empty()||q.type==type){ ChartMean& a=m[(int)floor(q.snr/5)]; a.snr+=q.snr; a.bps+=q.bps; a.n++; } std::vector<ChartMean> o; for(auto&e:m) if(e.second.n>=3) o.push_back({e.second.snr/e.second.n,e.second.bps/e.second.n,e.second.n}); return o; }
double Axis::place(double v) const { if(log) return std::log(std::max(v,1e-9)/lo)/std::log(hi/lo); return (v-lo)/(hi-lo); }
Axis axisFor(double lo,double hi,int n,bool zero,bool mayLog){ Axis a; if(!std::isfinite(lo)||!std::isfinite(hi)) lo=0,hi=1; if(hi<lo) std::swap(lo,hi); n=std::max(2,n);
  if(mayLog&&lo>0&&hi/lo>30){ a.log=true; static const double M[]={1,2,5}; auto down=[](double v){ double e=pow(10,floor(log10(v)+1e-9)); for(int i=2;i>=0;i--) if(M[i]*e<=v*1.0000001) return M[i]*e; return e; }; a.lo=down(lo); a.hi=a.lo; for(int d=(int)lrint(floor(log10(a.lo)+1e-9));a.hi<hi*0.9999999;d++) for(double q:M){ double v=q*pow(10,d); if(v<=a.hi*1.0000001) continue; a.hi=v; if(v>=hi*0.9999999) break; }
    for(int all=1;all>=0;all--){ a.ticks.clear(); for(int d=(int)lrint(floor(log10(a.lo)+1e-9));d<=(int)ceil(log10(a.hi)+1e-9);d++) for(double q:M) if(all||q==1){ double v=q*pow(10,d); if(v>=a.lo*0.999&&v<=a.hi*1.001) a.ticks.push_back(v); } if((int)a.ticks.size()<=n) break; } return a; }
  if(zero){ lo=std::min(0.0,lo); hi=std::max(0.0,hi); } if(hi-lo<1e-9){ hi=lo+1; } double raw=(hi-lo)/n,e=pow(10,floor(log10(raw))),st=raw<=e?e:raw<=2*e?2*e:raw<=5*e?5*e:10*e; a.lo=floor(lo/st+1e-9)*st; a.hi=ceil(hi/st-1e-9)*st; for(int i=0;a.lo+i*st<=a.hi+st*1e-6;i++) a.ticks.push_back(a.lo+i*st); return a; }
}
