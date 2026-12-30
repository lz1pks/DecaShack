// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "rtty.h"
#include <algorithm>
#include <cmath>
namespace deca {
static const double BAUD=1000.0/22.0,SHIFT=85; static const int DEC=12; static const double T=22; // 45.4545 baud; 1000 samples per second after decimation, so one bit is 22 of them
static const char LET[33]="\0E\nA SIU\rDRJNFCKTZLWHYPQOBG\0MXV\0",FIG[33]="\0003\n- \a87\r$4',!:(5\")2#6019?&\0./;\0"; enum { LTRS=31,FIGS=27 };
bool rttyKnown(char c){ c=(char)toupper((unsigned char)c); if(c=='\n'||c==' ') return true; if(c<32) return false; for(int i=1;i<32;i++) if(LET[i]==c||FIG[i]==c) return true; return false; }
std::vector<float> rttyEncode(const std::string& t,double f,bool high,std::vector<size_t>* at){ std::vector<int> k(8,LTRS); std::vector<size_t> first; bool fig=false; auto put=[&](int c){ k.push_back(c); }; for(char ch:t){ first.push_back(k.size()); char c=(char)toupper((unsigned char)ch); if(!rttyKnown(c)) continue; if(c=='\n'){ put(8); put(2); continue; } if(c==' '){ put(4); if(fig){ put(FIGS); } continue; } // the shift is repeated after a space: some receivers fall back to letters there, others do not
    int l=0,g=0; for(int i=1;i<32;i++){ if(i==FIGS||i==LTRS) continue; if(LET[i]==c) l=i; if(FIG[i]==c) g=i; } if(l){ if(fig){ put(LTRS); fig=false; } put(l); } else if(g){ if(!fig){ put(FIGS); fig=true; } put(g); } }
  if(k.size()==8) return {}; first.push_back(k.size()); if(at){ at->clear(); for(size_t n:first) at->push_back((size_t)((8+7.5*(double)n)*12000/BAUD)); } if(fig) put(LTRS); put(LTRS); put(LTRS);
  std::vector<std::pair<int,double>> b; b.push_back({1,8}); for(int c:k){ b.push_back({0,1}); for(int i=0;i<5;i++) b.push_back({c>>i&1,1}); b.push_back({1,1.5}); } b.push_back({1,6});
  std::vector<float> o; double ph=0,edge=0,dev=(high?1:-1)*SHIFT,cur=dev; const double a=1-exp(-1.0/14); double c2=dev,c3=dev; // the step between the tones is rounded over about 3 ms: narrower spectrum, full amplitude
  for(auto&q:b){ edge+=q.second*12000/BAUD; double to=q.first?dev:-dev; while((double)o.size()<edge){ cur+=a*(to-cur); c2+=a*(cur-c2); c3+=a*(c2-c3); o.push_back((float)sin(ph)); ph+=2*M_PI*(f+c3)/12000; if(ph>2*M_PI) ph-=2*M_PI; } }
  const int R=60; for(int i=0;i<R&&i<(int)o.size();i++){ float g=(float)(0.5-0.5*cos(M_PI*(i+0.5)/R)); o[i]*=g; o[o.size()-1-i]*=g; } return o; }

void RttyRx::setFreq(double f){ f_=f0_=f; ph_=pm_=ps_=0; acc_=0; dec_=0; bb_.assign((size_t)T,{}); em_=es_=nm_=ns_=0; v_.clear(); lv_.clear(); zm_.clear(); zs_.clear(); next_=0; since_=0; q_=0; sync_=false; figs_=false; pend_.clear(); }
char RttyRx::put(int c){ if(c==LTRS){ figs_=false; return 0; } if(c==FIGS){ figs_=true; return 0; } if(c==4){ figs_=false; return ' '; } if(c==2) return '\n'; if(c==8||!c) return 0; char r=figs_?FIG[c]:LET[c]; return r=='\a'?0:r; }
std::string RttyRx::process(const float* x,int n){ std::string out; const int B=(int)T;
  for(int i=0;i<n;i++){ acc_+=std::complex<double>(cos(ph_),-sin(ph_))*(double)x[i]; ph_+=2*M_PI*f_/12000; if(ph_>2*M_PI) ph_-=2*M_PI; if(++dec_<DEC) continue; dec_=0; bb_.erase(bb_.begin()); bb_.push_back(std::complex<float>(acc_/(double)DEC)); acc_=0;
    // one matched filter per tone, one bit long; the edges are left out a little because the transmitter rounds them
    static const std::vector<std::complex<float>> W=[]{ std::vector<std::complex<float>> w((size_t)T); double s=0; for(int k=0;k<(int)T;k++){ double g=std::min(1.0,std::min(k+0.5,T-k-0.5)/3.0); w[k]=std::polar((float)g,(float)(-2*M_PI*SHIFT*k/1000)); s+=g; } for(auto&v:w) v/=(float)s; return w; }();
    std::complex<float> hi=0,lo=0; for(int k=0;k<B;k++){ hi+=bb_[k]*W[k]; lo+=bb_[k]*std::conj(W[k]); } std::complex<float> &m=high_?hi:lo,&s=high_?lo:hi; double am=std::abs(m),as=std::abs(s);
    // each tone has its own level and noise, so that fading of one of them does not spoil the decision
    auto env=[](double& e,double a){ e+=(a>e?1/8.0:1/220.0)*(a-e); }; auto flo=[](double& e,double a){ e+=(a<e?1/40.0:1/700.0)*(a-e); }; env(em_,am); env(es_,as); flo(nm_,am); flo(ns_,as); double nf=std::min(nm_,ns_),EM=std::max(1e-9,em_-nf),ES=std::max(1e-9,es_-nf),mc=std::max(0.0,std::min(am,em_)-nf),sc=std::max(0.0,std::min(as,es_)-nf);
    double v=mc*EM-sc*ES-0.5*(EM*EM-ES*ES),nrm=0.5*(EM*EM+ES*ES); v_.push_back((float)(v/(nrm+1e-12))); double tot=am+as; lv_.push_back((float)(tot>0?(am-as)/tot:0)); zm_.push_back(m); zs_.push_back(s); since_++;
    const int LEN=12*B; if((int)v_.size()<LEN) continue; if((int)v_.size()>LEN){ v_.pop_front(); lv_.pop_front(); zm_.pop_front(); zs_.pop_front(); next_-=1; }
    // v_ at k is the decision for the bit that ends at k. A character: start (space) ends at p, data at p+T.. p+5T, stop (mark) at p+6T
    const int back=B; if(next_>back+1) continue; auto V=[&](double p){ return (double)v_[(size_t)std::max(0,std::min(LEN-1,(int)lrint(p)))]; };
    auto score=[&](double p){ double q=1.0*(V(p-T)-V(p)+V(p+6*T)); for(int k=1;k<=5;k++) q+=0.55*fabs(V(p+k*T)); return q; };
    double base=std::max(1.0,next_),best=-1e9,bp=base; for(double p=base;p<=base+(sync_?1.3:2.2)*T&&p+6*T<LEN;p+=1){ double q=score(p)-(sync_?0.012*fabs(p-base-0.5*T):0); if(q>best){ best=q; bp=p; } } // best start within the next bits
    // a later, clearly better start belongs to the next character: take the first one that is good
    double raw=score(bp); bool good=V(bp)<-0.12&&V(bp+6*T)>0.12&&raw>1.9; if(!good){ if(sync_&&V(bp)<0.15&&V(bp+6*T)>-0.15&&raw>1.5){ good=true; } else { next_=base+(sync_?1.0:0.5)*T; if(!sync_) pend_.clear(); sync_=false; q_*=0.93; if(next_<=back+1) next_=back+1.5; continue; } }
    int code=0; double pur=0; for(int k=1;k<=5;k++){ if(V(bp+k*T)>0) code|=1<<(k-1); } for(int k=0;k<=6;k++) pur+=fabs((double)lv_[(size_t)std::max(0,std::min(LEN-1,(int)lrint(bp+k*T)))]); pur/=7; q_+=0.18*(std::max(0.0,std::min(1.0,(pur-0.25)/0.55))-q_); sync_=true;
    if(afc){ // turning of the phase inside clearly received bits
      std::complex<double> r=0; for(int k=0;k<=6;k++){ int p=(int)lrint(bp+k*T); if(p<4||p>=LEN-4) continue; bool mk=k==0?false:k==6?true:(code>>(k-1)&1); auto&z=mk?zm_:zs_; std::complex<double> d=std::complex<double>(z[p+2])*std::conj(std::complex<double>(z[p-2])); double a=std::abs(d); if(a>0) r+=std::polar(sqrt(a),std::arg(d)-2*M_PI*((mk==high_)?SHIFT:-SHIFT)*4/1000.0); }
      if(q_>0.35&&std::abs(r)>0){ double e=std::arg(r)/(2*M_PI*4/1000.0); e=std::max(-25.0,std::min(25.0,e)); f_=std::max(f0_-40,std::min(f0_+40,f_+0.12*e)); } }
    char c=put(code); if(q_>squelch){ out+=pend_; pend_.clear(); if(c) out+=c; } else if(c){ if(pur>0.6) pend_+=c; else pend_.clear(); if(pend_.size()>4) pend_.erase(0,1); } else if(code==LTRS) pend_.clear(); // the letters received while the squelch was still opening are printed too
    next_=bp+6.9*T; }
  return out; }
}
