// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Real-station impairments: sound-card clock error, SSB filter roll-off, tuning error, carrier interference, noise-only false alarms
#include "../core/channel.h"
#include "../core/stork_phy.h"
#include <cstdio>
#include <cstring>
using namespace deca; using namespace deca::stork;
static bool chk(const std::vector<uint8_t>& b,void* c){ return b==*(std::vector<uint8_t>*)c; }
static std::vector<float> resample(const std::vector<float>& x,double ppm){ std::vector<float> y; double st=1+ppm*1e-6; for(double p=16;p<x.size()-17;p+=st){ long i=(long)p; double f=p-i,a=0; for(int k=-15;k<=16;k++){ double d=k-f; a+=x[i+k]*(fabs(d)<1e-9?1:sin(M_PI*d)/(M_PI*d))*(0.5+0.5*cos(M_PI*d/17)); } y.push_back((float)a); } return y; }
static std::vector<float> ssb(const std::vector<float>& x){ // FIR band-pass, -6 dB at 300 and 2700 Hz
  const int N=121; float h[N]; for(int i=0;i<N;i++){ double m=i-N/2,w=0.54+0.46*cos(2*M_PI*m/(N-1)); auto s=[&](double f){ return m==0?2*f:sin(2*M_PI*f*m)/(M_PI*m); }; h[i]=(float)((s(2700/12000.)-s(300/12000.))*w); } std::vector<float> y(x.size(),0.f); for(size_t n=N;n<x.size();n++){ float a=0; for(int k=0;k<N;k++) a+=h[k]*x[n-k]; y[n]=a; } return y; }
static double run(int lv,double snr,double ppm,bool filt,double foff,double qrm,int N){ int ok=0,tot=0; std::mt19937 g(lv+3); const Turbo& tc=Turbo::get(LEVELS[lv].K); int ns=LEVELS[lv].maxSlots;
  for(int f=0;f<N;f++){ Header h; h.level=lv; h.nslots=ns; std::vector<std::vector<uint8_t>> s(ns,std::vector<uint8_t>(slotBytes(lv))); for(auto&a:s)for(auto&b:a)b=(uint8_t)g(); auto x=modulate(h,9,s,{},false); std::vector<float> in(6000,0.f); in.insert(in.end(),x.begin(),x.end()); in.resize(in.size()+4000,0.f); if(filt) in=ssb(in); if(ppm!=0) in=resample(in,ppm); ChannelCfg c; c.snrDb=snr; c.freqOff=foff; std::vector<float> o(in.size()); Channel C(c,g()); C.process(in.data(),o.data(),(int)in.size()); if(qrm>-90) for(size_t i=0;i<o.size();i++) o[i]+=(float)(1.414*pow(10,qrm/20)*sin(2*M_PI*1234.5*i/12000)); if(filt) o=ssb(o);
    tot+=ns; Receiver r; r.setMasks(9,9); r.peakMode=false; r.onFrame=[&](Frame& F){ if(F.h.pack()!=h.pack()) return; for(int i=0;i<ns;i++){ std::vector<uint8_t> b(LEVELS[lv].K),d; for(int k=0;k<LEVELS[lv].K;k++) b[k]=(s[i][k>>3]>>(7-(k&7)))&1; std::vector<float> so; tc.accumulate(so,F.llr[i],0); ok+=tc.decode(so,d,10,chk,&b); } }; for(size_t i=0;i<o.size();i+=240) r.process(&o[i],(int)std::min<size_t>(240,o.size()-i)); } return (double)ok/tot; }
int main(){ int bad=0; auto T=[&](const char* n,double v,double need){ printf("%-46s %.2f %s\n",n,v,v>=need?"ok":"FAIL"); if(v<need) bad=1; };
 T("clock +100 ppm, 64QAM 3/4, 22 dB",run(12,22,100,false,0,-99,4),1); T("clock -100 ppm, 16QAM, 14 dB",run(10,14,-100,false,0,-99,4),1); T("clock +100 ppm, 32-FSK 1/6, -11 dB",run(0,-11,100,false,0,-99,6),0.8);
 T("SSB filter 300-2700 twice, 64QAM 3/5, 20 dB",run(11,20,0,true,0,-99,4),1); T("SSB filter twice, QPSK, 6 dB",run(6,6,0,true,0,-99,4),1); T("tuning error +80 Hz, 16QAM, 14 dB",run(10,14,0,false,80,-99,4),1); T("tuning error -80 Hz, 32-FSK, -9 dB",run(1,-9,0,false,-80,-99,6),0.9);
 T("carrier QRM equal to signal, QPSK 1/4, 12 dB",run(5,12,0,false,5,0,4),0.95); T("carrier QRM -10 dB, 16QAM 1/2, 15 dB",run(9,15,0,false,5,-10,4),0.95);
 { Receiver r; r.setMasks(0x4321,0); int hd=0; r.onHeader=[&](const Header&,uint16_t){ hd++; }; std::mt19937 g(5); std::normal_distribution<float> n; std::vector<float> x(12000); for(int s=0;s<1800;s++){ for(auto&v:x) v=n(g); r.process(x.data(),12000); } printf("false headers in 30 min of noise: %d\n",hd); if(hd>2) bad=1; }
 puts(bad?"ROBUST FAIL":"ROBUST PASS"); return bad; }
