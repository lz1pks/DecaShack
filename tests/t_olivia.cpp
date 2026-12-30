// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Olivia: every submode over the simulated HF channel, frequency error, both sidebands, noise only. The comparison with fldigi's own code is described in the README.
#include "../core/olivia.h"
#include "../core/channel.h"
#include <algorithm>
#include <cstdio>
#include <random>
#include <thread>
#include <atomic>
using namespace deca; static std::atomic<int> bad{0},n{0}; static void ck(bool c,const char* w,double v=0){ n++; if(!c){ bad++; printf("FAILED: %s (%.3f)\n",w,v); } }
static double err(const std::string& a,const std::string& b){ std::vector<int> d(b.size()+1); for(size_t j=0;j<=b.size();j++) d[j]=(int)j; for(size_t i=1;i<=a.size();i++){ int p=d[0]; d[0]=(int)i; for(size_t j=1;j<=b.size();j++){ int t=d[j]; d[j]=std::min({d[j]+1,d[j-1]+1,p+(a[i-1]!=b[j-1])}); p=t; } } return (double)d[b.size()]/a.size(); }
static std::string run(int k,const std::string& t,double off,double snr,int ch,int seed,bool rtx=false,bool rrx=false){ auto w=oliviaEncode(t,1200+off,k,rtx); double p=0; for(float v:w) p+=v*v; p=sqrt(p/w.size()); std::vector<float> x(12000*3+seed*997%4000,0.f); for(float v:w) x.push_back((float)(v/p)); x.resize(x.size()+12000*5); std::vector<float> y(x.size()); Channel c(channelProfile(ch,snr-0.79),seed); c.process(x.data(),y.data(),(int)x.size()); OliviaRx r; r.set(k,1200,rrx); std::string o; for(size_t i=0;i<y.size();i+=240) o+=r.process(&y[i],(int)std::min<size_t>(240,y.size()-i)); return o; }
int main(){ const std::string T="CQ CQ de LZ1AAA LZ1AAA KN22 pse k\nUR RST 599 {Olivia} 0123456789 ~ the quick brown fox. "; ck(oliviaKnown('a')&&oliviaKnown('\n')&&!oliviaKnown((char)0xe4)&&!oliviaKnown(8),"characters"); ck(oliviaEncode("",1500,2).empty()&&oliviaEncode("\xd0\x90",1500,2).empty(),"nothing to send");
  { double W[]={0.9765625,1.953125,1.46484375,2.9296875,1.953125,3.90625,2.44140625}; for(int k=0;k<OLIVIA_KINDS;k++) ck(fabs(oliviaCps(k)-W[k])<1e-9,"characters per second",oliviaCps(k)); }
  std::vector<std::thread> th; for(int part=0;part<3;part++) th.emplace_back([&,part]{ for(int k=part;k<OLIVIA_KINDS;k+=3){ auto& o=oliviaKind(k); double sp=(double)o.width/o.tones; std::string g=run(k,T,0,20,0,1); ck(g==T,o.name); g=run(k,T,sp*1.5,3,0,2); ck(g==T,"off frequency"); g=run(k,T,-sp*1.4,3,0,3); ck(g==T,"off frequency, low"); g=run(k,T,5,10,0,4,true,true); ck(g==T,"reversed, LSB"); g=run(k,T,0,20,0,5,true,false); ck(err(T,g)>0.5,"the wrong sideband must not print the text"); double e=0; for(int s=0;s<3;s++) e+=err(T,run(k,T,sp*0.3,k<2?-8:-9,0,10+s))/3; ck(e<0.04,"weak signal",e); e=0; for(int s=0;s<3;s++) e+=err(T,run(k,T,-sp*0.3,-3,2,20+s))/3; ck(e<0.05,"fading",e);
      OliviaRx r; r.set(k,1500); std::mt19937 rg(k); std::normal_distribution<float> nd; std::string z; std::vector<float> x(240); double c1=0; for(int i=0;i<50*60*6;i++){ for(auto&v:x){ c1+=2*M_PI*1480/12000; v=0.1f*nd(rg)*(i%1500<50?4:1)+(i>9000?0.05f*(float)sin(c1):0); } z+=r.process(x.data(),240); } ck(z.size()<=6,"prints on noise",(double)z.size()); } }); for(auto&t:th) t.join();
  if(bad){ printf("%d of %d checks FAILED\n",(int)bad,(int)n); return 1; } printf("%d checks passed\n",(int)n); }
