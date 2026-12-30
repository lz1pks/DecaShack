// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "snr.h"
#include "../third_party/ft8_lib/fft/kiss_fftr.h"
#include <algorithm>
#include <cmath>
namespace deca {
void SnrMeter::set(Kind k,double w){ k_=k; w_=w; reset(); }
void SnrMeter::reset(){ b_.clear(); p_.clear(); d_.clear(); on_=all_=0; f_=0; r_=Snr(); }
void SnrMeter::add(const float* x,int n,double c,bool key){ if(fabs(c-f_)>20){ reset(); } f_=c; // tuned to another signal; the slow steps of the automatic tuning are followed
  static thread_local kiss_fftr_cfg cfg=kiss_fftr_alloc(N,0,0,0); static thread_local std::vector<float> win; if(win.empty()) for(int i=0;i<N;i++) win.push_back((float)(0.5-0.5*cos(2*M_PI*(i+0.5)/N)));
  all_+=n; if(key) on_+=n; b_.insert(b_.end(),x,x+n);
  while((int)b_.size()>=N){ std::vector<float> a(N),p(N/2+1); std::vector<kiss_fft_cpx> o(N/2+1); for(int i=0;i<N;i++) a[i]=b_[i]*win[i]; kiss_fftr(cfg,a.data(),o.data()); for(int i=0;i<=N/2;i++) p[i]=o[i].r*o[i].r+o[i].i*o[i].i; b_.erase(b_.begin(),b_.begin()+HOP);
    p_.push_back(std::move(p)); d_.push_back(all_?(float)on_/all_:0.f); on_=all_=0; if((int)p_.size()>ROWS){ p_.pop_front(); d_.pop_front(); } if(p_.size()>=12&&p_.size()%4==0) work(); } }
void SnrMeter::work(){ r_=Snr(); const double df=12000.0/N; const double half=k_==PSK?45:k_==RTTY?140:k_==CW?50:w_/2+20; const int M=N/2; std::vector<double> s(M+1,0.0); for(auto&p:p_) for(int i=0;i<=M;i++) s[i]+=p[i]; for(auto&v:s) v/=(double)p_.size();
  auto med=[&](double a,double b){ int i=std::max(1,(int)ceil(a/df)),j=std::min(M-1,(int)floor(b/df)); if(j-i<6) return -1.0; std::vector<double> v(s.begin()+i,s.begin()+j+1); std::nth_element(v.begin(),v.begin()+v.size()/2,v.end()); return v[v.size()/2]; };
  bool sure=true; const double G=k_==CW?130:k_==RTTY?120:15,R=k_==OLIVIA?130:80; // the noise at each side, near and further away; keying has sidebands of its own
  auto side=[&](int d){ double c=f_+d*(half+G+R/2),n=c-R/2<60?-1:med(c-R/2,c+R/2),e=c+d*R; double m=e-R/2<60?-1:med(e-R/2,e+R/2); if(n<0) return n; if(m>0&&n>4*m){ sure=false; return n; } return m>0?(n+m)/2:n; }; // near much stronger than far: the edge of a filter
  double a=side(-1),b=side(1),n0; if(a<0&&b<0) return; if(a<0||b<0){ n0=std::max(a,b); } else { double hi=std::max(a,b),lo=std::min(a,b); if(hi>30*lo){ n0=hi; sure=false; } /* one side is cut off */ else if(hi>2.5*lo){ n0=lo; sure=false; } /* another signal at one side */ else n0=(a+b)/2; }
  if(n0<=1e-9) return; // silence, not a radio
  int i0=std::max(1,(int)lrint((f_-half)/df)),i1=std::min(M-1,(int)lrint((f_+half)/df)),nb=i1-i0+1; double t=0; for(int i=i0;i<=i1;i++) t+=s[i]; double sig=t/n0-nb,least=4*sqrt((nb+nb*(double)nb/(0.6*(a<0||b<0?2:4)*R/df))/(0.55*p_.size())); if(sig<least) return; // not more than the noise itself varies
  if(k_==CW){ double on=0; for(float v:d_) on+=v; on/=(double)d_.size(); if(on<0.12) return; sig/=on; }
  r_.ok=true; r_.sure=sure; r_.db=10*log10(sig*df/2500); }
}
