// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "cw.h"
#include "../third_party/ft8_lib/fft/kiss_fft.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
namespace deca {
static const size_t LOOK=250; // 0.5 s
static const std::map<char,std::string>& table(){ static const std::map<char,std::string> t={
  {'A',".-"},{'B',"-..."},{'C',"-.-."},{'D',"-.."},{'E',"."},{'F',"..-."},{'G',"--."},{'H',"...."},{'I',".."},{'J',".---"},{'K',"-.-"},{'L',".-.."},{'M',"--"},{'N',"-."},{'O',"---"},{'P',".--."},{'Q',"--.-"},{'R',".-."},{'S',"..."},{'T',"-"},{'U',"..-"},{'V',"...-"},{'W',".--"},{'X',"-..-"},{'Y',"-.--"},{'Z',"--.."},
  {'0',"-----"},{'1',".----"},{'2',"..---"},{'3',"...--"},{'4',"....-"},{'5',"....."},{'6',"-...."},{'7',"--..."},{'8',"---.."},{'9',"----."},{'.',".-.-.-"},{',',"--..--"},{'?',"..--.."},{'/',"-..-."},{'=',"-...-"},{'-',"-....-"},{':',"---..."},{'\'',".----."},{'"',".-..-."},{'@',".--.-."},{'!',"-.-.--"},{'+',".-.-."},{'(',"-.--."},{')',"-.--.-"}}; return t; }
static const std::map<std::string,std::string>& pro(){ static const std::map<std::string,std::string> t={{"AR",".-.-."},{"SK","...-.-"},{"BT","-...-"},{"KN","-.--."},{"AS",".-..."},{"SN","...-."}}; return t; }
static const std::map<std::string,std::string>& inverse(){ static const std::map<std::string,std::string> t=[]{ std::map<std::string,std::string> m; for(auto&p:pro()) m[p.second]="<"+p.first+">"; for(auto&p:table()) if(!m.count(p.second)||p.first=='='||p.first=='+'||p.first=='(') m[p.second]=std::string(1,p.first); return m; }(); return t; }
bool cwKnown(char c){ return c==' '||table().count((char)toupper((unsigned char)c)); }
std::vector<float> cwEncode(const std::string& text,double pitch,double wpm,std::vector<size_t>* at){ std::vector<size_t> ei; /* first element of each character */
  std::vector<std::pair<bool,int>> el; auto sym=[&](const std::string& s){ for(char c:s){ el.push_back({true,c=='.'?1:3}); el.push_back({false,1}); } if(!s.empty()) el.back().second=3; };
  for(size_t i=0;i<text.size();i++){ ei.resize(i+1,el.size()); unsigned char c=(unsigned char)text[i]; if(c=='<'){ size_t e=text.find('>',i); if(e!=std::string::npos){ std::string k=text.substr(i+1,e-i-1); for(auto&x:k) x=(char)toupper((unsigned char)x); auto p=pro().find(k); if(p!=pro().end()) { size_t n=el.size(); sym(p->second); ei.resize(e+1,n); } i=e; continue; } }
    if(c<=' '){ if(!el.empty()){ el.back().second=7; ei[i]=el.size()-1; } continue; } /* a space is the pause itself */ auto p=table().find((char)toupper(c)); if(p!=table().end()) sym(p->second); }
  std::vector<float> o; const double unit=1.2*12000/wpm; const int R=std::min(72,(int)(unit*0.3)); double ph=0,edge=0; long long done=0; std::vector<size_t> es; // 6 ms shaped edges, no key clicks
  for(auto&e:el){ es.push_back((size_t)done); edge+=e.second*unit; long long n=(long long)llround(edge)-done; done+=n; for(long long k=0;k<n+(e.first?R:0);k++){ size_t at=(size_t)(done-n+k); if(at>=o.size()) o.push_back(0.f); if(e.first){ double g=1; if(k<R) g=0.5-0.5*cos(M_PI*(k+0.5)/R); if(k>=n) g=std::min(g,0.5+0.5*cos(M_PI*(k-n+0.5)/R)); o[at]=(float)g; } } }
  es.push_back((size_t)done); if(at){ at->clear(); ei.resize(text.size()+1,el.size()); for(size_t k:ei) at->push_back(es[k]); }
  for(auto&v:o){ v*=(float)sin(ph); ph+=2*M_PI*pitch/12000; if(ph>2*M_PI) ph-=2*M_PI; } return o; }

void CwRx::setFreq(double f){ f_=f0_=f; acc_=0; dec_=0; bb_.assign(64,{}); spec_.clear(); avg_.assign(512,0.f); fresh_=0; S_=N_=q_=0; key_=locked_=false; spaced_=true; cur_=0; t_=0; runs_.clear(); hist_.clear(); sym_.clear(); u_=60; env_.clear(); past_.clear(); since_=0; maxLeft_=0; navg_=0; window(); }
void CwRx::window(){ int m=std::max(8,std::min(60,(int)lrint(1.15*u_/2))); if(!locked_) m=12; if((int)win_.size()==m) return; win_.resize(m); float s=0; for(int i=0;i<m;i++){ win_[i]=(float)(0.5-0.5*cos(2*M_PI*(i+0.5)/m)); s+=win_[i]; } for(auto&w:win_) w/=s; }
// Dot length from the last marks and gaps: the candidate under which 1:3 marks and 1:3:7 gaps fit best.
void CwRx::estimate(){ double best=-1e18,bu=u_; auto g=[](double d,double m,double s){ double z=(d-m)/s; return exp(-0.5*z*z)/s; }; int marks=0; for(auto&r:hist_) marks+=r.on; if(!marks) return;
  for(double u=22;u<250;u*=1.03){ double lu=log(u),L=-0.5*pow((lu-log(60.0))/0.7,2)*0.5; if(locked_) L-=0.5*pow((lu-log(u_))/0.7,2); double w=1; for(auto r=hist_.rbegin();r!=hist_.rend();++r){ double d=log(r->ms); double p=r->on?0.55*g(d,lu,0.2)+0.45*g(d,lu+1.0986,0.13):0.6*g(d,lu,0.25)+0.28*g(d,lu+1.0986,0.22)+0.12*g(d,lu+1.9459,0.35); L+=w*log(p+0.004); w*=0.95; } if(L>best){ best=L; bu=u; } }
  double w=1,sw=0,sl=0; for(auto r=hist_.rbegin();r!=hist_.rend();++r){ double d=log(r->ms/bu); double e=r->on?std::min(fabs(d),fabs(d-1.0986)):std::min(std::min(fabs(d),fabs(d-1.0986)),fabs(d-1.9459)); sl+=w*std::min(e,0.6); sw+=w; w*=0.95; } double fit=1-sl/sw/0.3; q_=std::max(0.0,std::min(1.0,fit));
  if(!locked_&&(marks>=5||cur_>700)) locked_=true; u_=locked_?0.5*u_+0.5*bu:bu; if(marks<=6) u_=bu; }
void CwRx::flushSym(std::string& out){ if(sym_.empty()) return; auto i=inverse().find(sym_); bool ok=q_>0.3; if(ok){ out+=i==inverse().end()?"*":i->second; spaced_=false; } sym_.clear(); }
void CwRx::drain(std::string& out,bool charEnd){
  for(size_t i=0;i<runs_.size();) if(runs_[i].on&&runs_[i].ms<0.4*u_){ if(i+1<runs_.size()&&i>0){ runs_[i-1].ms+=runs_[i].ms+runs_[i+1].ms; runs_.erase(runs_.begin()+i,runs_.begin()+i+2); } else runs_.erase(runs_.begin()+i); } else i++; // noise blips stored before the speed was known
  for(auto&r:runs_){ if(r.on) sym_+=r.ms<1.9*u_?'.':'-'; else if(r.ms>1.9*u_){ flushSym(out); if(r.ms>4.8*u_&&!spaced_){ out+=' '; spaced_=true; } } } runs_.clear(); if(charEnd) flushSym(out); }
void CwRx::afcStep(){ static thread_local kiss_fft_cfg cfg=kiss_fft_alloc(512,0,0,0); kiss_fft_cpx a[512],b[512]; for(int i=0;i<512;i++){ float w=(float)(0.5-0.5*cos(2*M_PI*i/512)); a[i].r=spec_[i].real()*w; a[i].i=spec_[i].imag()*w; } kiss_fft(cfg,a,b); for(int i=0;i<512;i++) avg_[i]=0.75f*avg_[i]+0.25f*(b[i].r*b[i].r+b[i].i*b[i].i);
  int M=60,bi=0; std::vector<float> v; for(int i=-M;i<=M;i++){ v.push_back(avg_[(i+512)&511]); if(avg_[(i+512)&511]>avg_[(bi+512)&511]) bi=i; } std::nth_element(v.begin(),v.begin()+M,v.end()); float pk=avg_[(bi+512)&511]; navg_++; if(navg_<3||pk<(navg_<8?30:14)*v[M]||abs(bi)==M) return; float l=avg_[(bi+511)&511],r=avg_[(bi+513)&511]; double d=l+r>0?0.5*(sqrt(r)-sqrt(l))/(2*sqrt(pk)-sqrt(l)-sqrt(r)+1e-9):0; double e=(bi+d)*500/512.0;
  bool jump=fabs(e)>15; double nf=std::max(f0_-90,std::min(f0_+90,f_+(jump?e:0.3*e))); if(jump){ navg_=0; std::fill(avg_.begin(),avg_.end(),0.f); spec_.clear(); } f_=nf; }
std::string CwRx::process(const float* x,int n){ std::string out; for(int i=0;i<n;i++){ acc_+=std::complex<double>(cos(ph_),-sin(ph_))*(double)x[i]; ph_+=2*M_PI*f_/12000; if(ph_>2*M_PI) ph_-=2*M_PI; if(++dec_<24) continue; dec_=0; std::complex<float> z(acc_/24.0); acc_=0; bb_.erase(bb_.begin()); bb_.push_back(z); t_++;
    if(afc){ spec_.push_back(z); if(spec_.size()>=512){ afcStep(); if(!spec_.empty()) spec_.erase(spec_.begin(),spec_.begin()+128); } }
    std::complex<float> y=0; size_t o=bb_.size()-win_.size(); for(size_t k=0;k<win_.size();k++) y+=bb_[o+k]*win_[k]; // look half a second ahead and behind: the key is down when the level is near the strongest seen around that moment, so fades are followed
    env_.push_back((float)std::abs(y)); if(env_.size()<2*LOOK+1) continue; if(env_.size()>2*LOOK+1) env_.pop_front(); if(--maxLeft_<=0){ maxLeft_=5; { int w=std::max(45,std::min((int)LOOK,(int)((locked_?2.5*u_:300)/2))); S_=*std::max_element(env_.begin()+(LOOK-w),env_.begin()+(LOOK+w+1)); } past_.push_back(env_.back()); if(past_.size()>500) past_.pop_front(); if(++since_>=10||N_<=0){ since_=0; std::vector<float> v; const auto& src=past_.size()<100?env_:past_; v.assign(src.begin(),src.end()); size_t q=v.size()*3/20; std::nth_element(v.begin(),v.begin()+q,v.end()); N_=v[q]*2.2; } } double a=env_[LOOK];
    double st=std::max(0.0,std::min(1.0,(S_/N_-6)/9)); // strong signal: threshold low on the slope, to keep marks that sink in a fade
    double lo=std::max(N_+(0.33-0.13*st)*(S_-N_),2.1*N_),hi=std::max(N_+(0.42-0.15*st)*(S_-N_),2.5*N_); bool k=key_?a>lo:a>hi;
    cur_+=2; if(k&&a>lev_) lev_=a; if(k!=key_){ // a run ends
      double g=locked_?0.35*u_:9; if(cur_-2<g&&!runs_.empty()){ cur_+=runs_.back().ms; runs_.pop_back(); key_=k; continue; } // too short: belongs to what came before
      double skew=(0.05+0.13*st)*(locked_?u_:0); Run r{key_,std::max(4.0,cur_-2+(key_?-skew:skew)),key_?lev_:0}; lev_=0; key_=k; cur_=2; if(r.on&&r.ms<g) { cur_+=r.ms; continue; } if(r.on&&!hist_.empty()){ auto weak=[&](const Run& h){ return h.lev<0.3*r.lev&&h.lev<6*N_; }; // a real signal has appeared: forget the noise before it
        for(size_t i=0;i<runs_.size();) if(runs_[i].on&&weak(runs_[i])) runs_.erase(runs_.begin()+i); else i++;
        size_t had=hist_.size(); while(!hist_.empty()&&(!hist_.front().on||weak(hist_.front()))) hist_.pop_front(); if(hist_.empty()&&had>1){ locked_=false; u_=60; sym_.clear(); } }
      runs_.push_back(r); if(r.on||r.ms<1500){ hist_.push_back(r); if(hist_.size()>36) hist_.pop_front(); }
      if(r.on){ estimate(); window(); } }
    if(!key_){ if(locked_&&cur_>1.9*u_&&(!runs_.empty()||!sym_.empty())) drain(out,true); if(!locked_&&cur_>700&&!hist_.empty()&&!runs_.empty()){ estimate(); if(locked_) drain(out,true); }
      if(locked_&&cur_>4.8*u_&&!spaced_){ out+=' '; spaced_=true; } if(cur_>4000&&locked_){ locked_=false; hist_.clear(); runs_.clear(); q_=0; window(); } }
    else if(cur_>2500){ runs_.clear(); hist_.clear(); sym_.clear(); locked_=false; q_=0; cur_=0; } } // steady carrier, not Morse
  return out; }
}
