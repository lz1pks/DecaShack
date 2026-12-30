// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Watterson HF channel simulator (ITU-R F.1487 / CCIR 520 profiles) at 12 kHz, noise referenced to 3 kHz.
#pragma once
#include <cmath>
#include <complex>
#include <random>
#include <vector>
namespace deca {
struct ChannelCfg { double snrDb=100,delayMs=0,dopplerHz=0,freqOff=0,ppm=0; bool fading=false; };
inline ChannelCfg channelProfile(int id,double snr){ ChannelCfg c; c.snrDb=snr; // 0 AWGN 1 good 2 moderate 3 poor
  if(id==1){c.fading=true;c.delayMs=0.5;c.dopplerHz=0.1;} if(id==2){c.fading=true;c.delayMs=1;c.dopplerHz=0.5;} if(id==3){c.fading=true;c.delayMs=2;c.dopplerHz=1;} return c; }
class Channel {
public:
  Channel(const ChannelCfg& c,uint32_t seed):c_(c),g_(seed){ for(int k=0;k<HT;k++){ int m=k-HT/2; h_[k]=(m&1)?(float)(2/(M_PI*m)*(0.54+0.46*cos(2*M_PI*m/HT))):0.f; } hist_.assign(4096,0.f);
    for(int p=0;p<2;p++) for(int i=0;i<NS;i++){ std::normal_distribution<double> n; f_[p][i]=c.dopplerHz/2*n(g_); a_[p][i]=std::uniform_real_distribution<double>(0,2*M_PI)(g_); } }
  // in: unit-rms signal (zeros when silent)
  void process(const float* in,float* out,int n){ std::normal_distribution<float> N; float ns=(float)std::sqrt(std::pow(10,-c_.snrDb/10)*2.0); int d=(int)std::lrint(c_.delayMs*12);
    for(int i=0;i<n;i++,t_++){ hist_[t_&4095]=in[i]; std::complex<float> z=an(t_); 
      if(c_.fading){ if((t_&31)==0) upd(); z=z*tap_[0]+an(t_-d)*tap_[1]; }
      if(c_.freqOff!=0){ double a=2*M_PI*std::fmod(c_.freqOff*t_/12000.0,1.0); z*=std::complex<float>((float)cos(a),(float)sin(a)); }
      out[i]=z.real()+ns*N(g_); } }
private:
  static const int HT=128,NS=48; ChannelCfg c_; std::mt19937 g_; float h_[HT]; std::vector<float> hist_; long long t_=0; double f_[2][NS],a_[2][NS]; std::complex<float> tap_[2];
  std::complex<float> an(long long t){ if(t<HT) return 0.f; float q=0; for(int k=1;k<HT;k+=2) q+=h_[k]*hist_[(t-k)&4095]; return {hist_[(t-HT/2)&4095],q}; }
  void upd(){ for(int p=0;p<2;p++){ std::complex<double> s; for(int i=0;i<NS;i++) s+=std::polar(1.0,2*M_PI*f_[p][i]*t_/12000.0+a_[p][i]); tap_[p]=std::complex<float>(s*std::sqrt(0.5/NS)); } }
};
}
