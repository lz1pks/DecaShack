// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "psk31.h"
#include "varicode.inc"
#include <cmath>
#include <cstring>
#include <map>
namespace deca {
static const int SPS=384, DEC=24; // 12000/31.25 ; 16 samples per symbol after decimation
std::vector<float> psk31Encode(const std::string& t,double f,std::vector<size_t>* at){ std::string b(40,'0'); if(at) at->clear(); for(unsigned char c:t){ if(at) at->push_back(b.size()*SPS+SPS/2); if(c>127) c='?'; if(c=='\n') b+=std::string(VARICODE[13])+"00"; b+=VARICODE[c]; b+="00"; } if(at) at->push_back(b.size()*SPS+SPS/2); b+="000000"; size_t rev=b.size(); b+=std::string(24,'1');
  std::vector<float> o; o.reserve((b.size()+1)*SPS); double ph=0; int s=1; auto put=[&](double a){ o.push_back((float)(a*sin(ph))); ph+=2*M_PI*f/12000; if(ph>2*M_PI)ph-=2*M_PI; };
  // bits are phase changes centred on symbol boundaries: 0 = reversal through a cosine envelope, 1 = steady
  for(int i=0;i<SPS/2;i++) put(s*sin(M_PI*i/SPS)); for(size_t k=0;k<b.size();k++){ if(b[k]=='0'){ for(int i=0;i<SPS;i++) put(s*cos(M_PI*i/SPS)); s=-s; } else for(int i=0;i<SPS;i++) put(s); } for(int i=0;i<SPS/2;i++) put(s*cos(M_PI*i/SPS)); (void)rev; return o; }
void Psk31Rx::setFreq(double f){ f_=f0_=f; ph_=0; h_.clear(); prev_=0; next_=16; syms_=0; sr_=0; dec_=0; cic_=0; k_=0; q2_=0; qa_=0; q_=0; memset(e_,0,sizeof e_); bb_.clear(); }
std::string Psk31Rx::process(const float* x,int n){ std::string out; static std::map<std::string,char> inv; if(inv.empty()) for(int i=0;i<128;i++) inv[VARICODE[i]]=(char)i;
  static float mf[33]; static bool in=false; if(!in){ float s=0; for(int i=0;i<33;i++){ mf[i]=(float)(0.5+0.5*cos(M_PI*(i-16)/16.5)); s+=mf[i]; } for(auto&v:mf)v/=s; in=true; } // 2-symbol raised cosine: passes +-31 Hz
  for(int i=0;i<n;i++){ cic_+=std::complex<double>(cos(ph_),-sin(ph_))*(double)x[i]; ph_+=2*M_PI*f_/12000; if(ph_>2*M_PI) ph_-=2*M_PI; if(++dec_<DEC) continue; dec_=0; h_.push_back(std::complex<float>(cic_)/(float)DEC); cic_=0; if(h_.size()>33) h_.erase(h_.begin()); if(h_.size()<33) continue;
    std::complex<float> y=0; for(int j=0;j<33;j++) y+=h_[j]*mf[j]; double p=std::norm(y); e_[k_&15]=0.96*e_[k_&15]+0.04*p; k_++; if(--next_>0) continue;
    // the envelope dips at reversals: steer the sampling instant to where the averaged envelope is largest
    std::complex<double> tone=0; for(int j=0;j<16;j++) tone+=e_[j]*std::polar(1.0,2*M_PI*j/16); double dc=std::arg(tone)*16/(2*M_PI)-((k_-1)&15); while(dc>8)dc-=16; while(dc<-8)dc+=16;
    next_=16+(dc>0.8?1:dc<-0.8?-1:0); if(++syms_<12&&fabs(dc)>2) next_+=(int)dc;
    std::complex<float> d=y*std::conj(prev_); prev_=y; double a=std::abs(d)+1e-20; std::complex<double> u(d.real()/a,d.imag()/a); std::complex<double> sq=u*u; q2_=0.93*q2_+0.07*sq; q_=std::abs(q2_); if(afc&&q_>0.5){ double err=std::arg(sq)/2/(2*M_PI*0.032); f_+=0.04*err; if(f_>f0_+12)f_=f0_+12; if(f_<f0_-12)f_=f0_-12; }
    sr_=sr_<<1|(d.real()>0?1u:0u); if((sr_&3)==0){ uint32_t v=sr_>>2; std::string s; for(;v;v>>=1) s.insert(s.begin(),(v&1)?'1':'0'); if(!s.empty()){ auto it=inv.find(s); if(it!=inv.end()&&q_>squelch) out+=it->second; } sr_=0; } }
  return out; }
}
