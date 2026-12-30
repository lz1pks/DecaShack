// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "../core/turbo.h"
#include <chrono>
#include <cstdio>
#include <random>
#include <cmath>
using namespace deca;
static bool chk(const std::vector<uint8_t>& b,void* c){ return b==*(std::vector<uint8_t>*)c; }
int main(){ std::mt19937 g(1); std::normal_distribution<float> n; int bad=0;
 struct{int K,E;double snr;} T[]={{240,1440,-6},{1024,4158,-4.0},{2560,4158,2.6},{4160,8316,1.2},{14144,16632,5.7}};
 for(auto&t:T){ auto t0=std::chrono::steady_clock::now(); const Turbo& tc=Turbo::get(t.K); double ti=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
  int fail=0,N=40; double tm=0; long its=0;
  double sig=std::sqrt(0.5*std::pow(10,-t.snr/10));   // BPSK Es/N0
  for(int f=0;f<N;f++){ std::vector<uint8_t> b(t.K),o,d; for(auto&x:b)x=g()&1; tc.encode(b,0,t.E,o);
   std::vector<float> l(t.E),s; for(int i=0;i<t.E;i++) l[i]=((o[i]?1:-1)+sig*n(g))*2/(sig*sig); tc.accumulate(s,l,0); int u; auto a=std::chrono::steady_clock::now(); if(!tc.decode(s,d,10,chk,&b,&u)) fail++; tm+=std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count(); its+=u; }
  double cap=0; printf("K=%d R=%.3f Es/N0=%.1f FER=%d/%d init=%.2fs iter=%.1f ns/bit/iter=%.1f\n",t.K,(double)t.K/t.E,t.snr,fail,N,ti,(double)its/N,tm*1e9/its/t.K); (void)cap; if(fail>N/4) bad=1; }
 return bad; }
