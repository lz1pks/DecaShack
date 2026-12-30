// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// CW: character error rate over speeds, noise, fading, hand keying and tuning error.
#include "../core/cw.h"
#include "../core/channel.h"
#include <cstdio>
#include <future>
#include <string>
using namespace deca;
static std::string squeeze(const std::string& s){ std::string o; for(char c:s) if(c!=' '||(!o.empty()&&o.back()!=' ')) o+=c; while(!o.empty()&&o.back()==' ') o.pop_back(); return o; }
static int lev(const std::string&a,const std::string&b){ std::vector<int> p(b.size()+1); for(size_t j=0;j<=b.size();j++)p[j]=(int)j; for(size_t i=1;i<=a.size();i++){ int d=p[0]; p[0]=(int)i; for(size_t j=1;j<=b.size();j++){ int t=p[j]; p[j]=std::min(std::min(p[j],p[j-1])+1,d+(a[i-1]!=b[j-1])); d=t; } } return p[b.size()]; }
static std::string run(const std::string& m,double wpm,int ch,double snr,double df,double jit,int seed,double* w=0){ std::vector<float> a; std::mt19937 g(seed); std::normal_distribution<double> N;
  if(jit>0){ for(char c:m){ auto v=cwEncode(std::string(1,c),700,wpm*(1+jit*N(g))); a.insert(a.end(),v.begin(),v.end()); if(c==' ') a.resize(a.size()+(size_t)(4*14400/wpm*(1+jit*N(g))),0.f); } } else a=cwEncode(m,700,wpm);
  std::vector<float> in(12000*2,0.f); for(float x:a) in.push_back(x*1.41421356f); in.resize(in.size()+12000*2,0.f); std::vector<float> o(in.size()); ChannelCfg cc=channelProfile(ch,snr); Channel C(cc,seed); C.process(in.data(),o.data(),(int)in.size());
  CwRx r; r.setFreq(700+df); std::string t; double pw=0; for(size_t i=0;i+240<=o.size();i+=240){ t+=r.process(&o[i],240); if(i<in.size()*3/4&&r.wpm()>0) pw=r.wpm(); } if(w)*w=pw; return squeeze(t); }
int main(int c,char**){ std::string m="CQ CQ CQ DE LZ1AAA LZ1AAA K UR RST 599 5NN QTH SOFIA NAME IVAN 73 DE LZ2BBB/P TU EE"; int bad=0; auto T=[&](const char* n,double wpm,int ch,double snr,double df,double jit,double lim){ int e=0; double w=0; const int R=12; std::vector<std::future<std::pair<std::string,double>>> fu; for(int k=0;k<R;k++) fu.push_back(std::async(std::launch::async,[=]{ double v=0; std::string q=run(m,wpm,ch,snr,df,jit,100+k,&v); return std::make_pair(q,v); })); std::string s,wst; int we=-1; for(int k=0;k<R;k++){ auto pr=fu[k].get(); s=pr.first; w=pr.second; int le=lev(m,s); e+=le; if(le>we){ we=le; wst=s; } } double r=e/(double)(R*m.size()); printf("%-34s wpm %4.1f snr %5.1f: errors %5.1f %% (limit %.0f) speed %.1f %s\n",n,wpm,snr,100*r,lim,w,100*r<=lim?"ok":"FAIL"); if(100*r>lim){ bad=1; } if(c>1) printf("   [%s]\n",wst.c_str()); };
  for(double w:{8.,12.,18.,25.,35.,45.}) T("clean",w,0,20,0,0,3); T("weak",18,0,-3,0,0,3); T("weaker",18,0,-6,0,0,20); T("weak, fast",30,0,0,0,0,6); T("tuned 45 Hz off",20,0,5,45,0,6); T("tuned 45 Hz off",20,0,5,-45,0,6); T("hand keying, 10 % jitter",18,0,10,0,0.1,6); T("Good fading",20,1,10,10,0,8); T("Moderate fading",20,2,10,-10,0,12); T("Poor fading",20,3,10,0,0,25);
  { int ch=0; std::mt19937 g(5); std::normal_distribution<float> N; CwRx r; for(int i=0;i<12000*600;i+=240){ float x[240]; for(auto&v:x) v=N(g); for(char q:r.process(x,240)) ch+=q!=' '; } printf("characters printed in 10 min of noise: %d %s\n",ch,ch<=60?"ok":"FAIL"); if(ch>60) bad=1; }
  puts(bad?"CW FAIL":"CW PASS"); return bad; }
