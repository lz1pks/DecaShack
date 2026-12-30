// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "olivia.h"
#include "../third_party/ft8_lib/fft/kiss_fft.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <memory>
namespace deca {
static const int N=64; static const uint64_t CODE=0xE257E6D0291574ECull; static const double FS=12000;
const OliviaKind& oliviaKind(int k){ static const OliviaKind t[OLIVIA_KINDS]={{"4/125",4,125},{"4/250",4,250},{"8/250",8,250},{"8/500",8,500},{"16/500",16,500},{"16/1000",16,1000},{"32/1000",32,1000}}; return t[k<0||k>=OLIVIA_KINDS?2:k]; }
static int bitsOf(int m){ int b=0; while(m>1){ m>>=1; b++; } return b; }
double oliviaCps(int k){ auto& o=oliviaKind(k); return (double)bitsOf(o.tones)*o.width/o.tones/N; }
bool oliviaKnown(char c){ return c=='\n'||(c>=32&&c<127); }
template<class T> static void walsh(T* v){ for(int s=1;s<N;s*=2) for(int i=0;i<N;i+=2*s) for(int j=i;j<i+s;j++){ T a=v[j],b=v[j+s]; v[j]=a+b; v[j+s]=a-b; } }
static inline int chip(int ch,int t){ return (__builtin_popcount((ch&63)&~t)&1)^(ch>>6&1); }
static inline int scr(int ch,int t){ return (int)(CODE>>((ch*13+t)&63)&1); }
// One block: as many characters as a tone carries bits, 64 symbols. Every character is spread over all symbols, each time on another bit of the tone.
static void block(const uint8_t* c,int B,uint8_t* sym){ memset(sym,0,N); for(int f=0;f<B;f++) for(int t=0;t<N;t++) if(chip(c[f]&127,t)^scr(f,t)) sym[t]|=1<<((f+t)%B); for(int t=0;t<N;t++) sym[t]^=sym[t]>>1; }
std::vector<float> oliviaEncode(const std::string& text,double fc,int kind,bool rev,std::vector<size_t>* at_){ auto& o=oliviaKind(kind); const int M=o.tones,B=bitsOf(M),T=(int)lrint(FS*M/o.width); const double sp=(double)o.width/M*(rev?-1:1);
  std::vector<uint8_t> c(1,0); std::vector<size_t> bl; for(char ch:text){ bl.push_back(c.size()/B); if(oliviaKnown(ch)) c.push_back((uint8_t)ch); } bl.push_back((c.size()+B-1)/B); if(c.size()==1) return {}; while(c.size()%B) c.push_back(0);
  std::vector<uint8_t> s; for(size_t i=0;i<c.size();i+=B){ s.resize(s.size()+N); block(&c[i],B,&s[s.size()-N]); }
  // Two alternating edge tones before and after, as fldigi sends them: they help to tune. 4 x 250 ms, 2 before the data and 2 after with the same length
  const int E=3000; std::vector<float> w; auto tones=[&]{ for(int k=0;k<4;k++){ double f=fc+(k&1?0.5:-0.5)*o.width*(rev?-1:1); for(int i=0;i<E;i++){ double g=std::min(1.0,std::min(i+0.5,E-i-0.5)/120); w.push_back((float)(0.7*sin(2*M_PI*f*i/FS)*sin(g*M_PI/2)*sin(g*M_PI/2))); } } };
  tones(); size_t at=w.size(); if(at_){ at_->clear(); for(size_t b:bl) at_->push_back(at+T/2+b*N*T); } w.resize(at+(s.size()+1)*T,0.f); double ph=0; uint32_t rnd=0x1234567; std::vector<float> h(2*T); for(int i=0;i<2*T;i++) h[i]=(float)(0.5-0.5*cos(M_PI*(i+0.5)/T));
  double pf=0; for(size_t k=0;k<s.size();k++){ double f=fc+(s[k]-(M-1)/2.0)*sp; ph+=M_PI*(pf+f)*T/FS; /* phase goes on at the middle between two symbols */ rnd=rnd*1664525+1013904223; double p=ph+(rnd>>16&1?M_PI/2:-M_PI/2); ph=fmod(p,2*M_PI); pf=f; float* q=&w[at+k*T]; for(int i=0;i<2*T;i++) q[i]+=(float)(h[i]*sin(ph+2*M_PI*f*(i+0.5-T)/FS)); }
  float mx=0; for(size_t i=at;i<w.size();i++) mx=std::max(mx,fabsf(w[i])); for(size_t i=at;i<w.size();i++) w[i]/=mx; tones(); return w; }

struct Plan { kiss_fft_cfg c; explicit Plan(int n):c(kiss_fft_alloc(n,0,0,0)){} ~Plan(){ free(c); } };
static kiss_fft_cfg plan(int n){ static thread_local std::map<int,std::unique_ptr<Plan>> m; auto& p=m[n]; if(!p) p.reset(new Plan(n)); return p->c; }
static const int BLOCKS=6; // how many blocks are kept: what came before the signal was recognised is printed too
static const float M_LOCK=5.0f,M_ACC=4.1f,M_KEEP=3.75f; // the metric is about 2.7 for noise and up to 8 for a perfect signal. Set by the noise test in tests/t_olivia.cpp
// The receiver mixes the signal to zero, reduces the sampling rate and measures the power of every tone in steps of 1/8 symbol and 1/4 tone distance. For every possible start and frequency it looks how well the 64 symbols fit the code; the right one stands out.
void OliviaRx::set(int kind,double fc,bool rev){ kind_=kind<0||kind>=OLIVIA_KINDS?2:kind; auto& o=oliviaKind(kind_); rev_=rev; f0_=fc; off_=0; q_=0; ph_=0; M_=o.tones; B_=bitsOf(M_); sp_=(double)o.width/M_;
  dec_=o.width>=1000?4:o.width>=500||sp_>40?8:16; const double fs=FS/dec_; T_=(int)lrint(fs/sp_); W_=2*T_; H_=T_/TP; const int fl=dec_*8+1; fir_.assign(fl,0); double s=0; for(int i=0;i<fl;i++){ double m=i-(fl-1)/2.0,w=0.42-0.5*cos(2*M_PI*(i+0.5)/fl)+0.08*cos(4*M_PI*(i+0.5)/fl),c=0.8/dec_; fir_[i]=(float)((m==0?1:sin(M_PI*m*c)/(M_PI*m*c))*w); s+=fir_[i]; } for(auto&v:fir_) v/=(float)s; lp_.assign(fl,{}); fp_=0; dp_=0;
  win_.resize(W_); for(int i=0;i<W_;i++) win_[i]=(float)(0.5-0.5*cos(2*M_PI*(i+0.5)/W_)); buf_.assign(W_,{}); have_=0;
  nf_=(M_-1)*FD+1+2*F; rows_=N*TP*BLOCKS; pow_.assign((size_t)rows_*nf_,0); soft_.assign((size_t)rows_*NC*B_,0); met_.assign((size_t)rows_*NC,0); hop_=0; noise_=0; acc_.assign((size_t)NC*N*TP,0); lock_=false; miss_=0; end_=-1; cand_=-1; candM_=0; }
// How well do the 64 symbols that end at this step fit? The strongest code word of each character against the energy of everything
float OliviaRx::metric(long long end,int f) const { float sum=0,tot=0,v[5][N]; long long r=((end-(long long)(N-1)*TP)%rows_+rows_)%rows_; for(int t=0;t<N;t++){ const float* L=&soft_[((size_t)r*NC+f)*B_]; int b=t%B_; for(int k=0;k<B_;k++){ float x=L[b]; if(++b==B_) b=0; tot+=x*x; v[k][t]=scr(k,t)?-x:x; } r+=TP; if(r>=rows_) r-=rows_; }
  for(int k=0;k<B_;k++){ walsh(v[k]); float m=0; for(int i=0;i<N;i++){ float a=fabsf(v[k][i]); if(a>m) m=a; } sum+=m; } return tot>0?sum/sqrtf(tot*B_):0; }
// The final decoding uses that every tone carries bits of several characters: what is known of one helps the others
std::string OliviaRx::decode(long long end,int f) const { auto P=[&](int t)->const float*{ long long h=end-(long long)(N-1-t)*TP; return &pow_[(size_t)((h%rows_+rows_)%rows_)*nf_]+f; }; uint8_t c[5]={}; float nz=(float)std::max(noise_,1e-20); double pk=0; for(int t=0;t<N;t++){ const float* p=P(t); float m=0; for(int k=0;k<M_;k++) m=std::max(m,p[k*FD]); pk+=m; } double sg=std::max(1.0*nz,pk/N-(1+log((double)M_))*nz*0.8); nz=std::max(nz,(float)sg*0.12f); // signal power per tone; the symbols overlap, so a strong signal disturbs itself a little
  std::vector<float> lm((size_t)N*M_); for(int t=0;t<N;t++){ const float* p=P(t); for(int k=0;k<M_;k++){ int s=k; s^=s>>4; s^=s>>2; s^=s>>1; double a=2*sqrt(sg*p[(rev_?M_-1-k:k)*FD])/nz,l=a<3?a*a/(4+a*0.9):a-0.5*log(2*M_PI*a); lm[t*M_+s]=(float)std::min(l,24.0); } }
  float ext[N*5]={},L[N*5]; for(int it=0;it<4;it++){ float app[N]; // bits: positive means 0
    for(int t=0;t<N;t++){ float A[32]; for(int s=0;s<M_;s++){ float a=lm[t*M_+s]; for(int b=0;b<B_;b++) a+=(s>>b&1)?-ext[t*B_+b]/2:ext[t*B_+b]/2; A[s]=a; } for(int b=0;b<B_;b++){ float z=-1e9,o=-1e9,mz=0,mo=0; for(int s=0;s<M_;s++) if(s>>b&1) o=std::max(o,A[s]); else z=std::max(z,A[s]); for(int s=0;s<M_;s++) if(s>>b&1) mo+=expf(A[s]-o); else mz+=expf(A[s]-z); L[t*B_+b]=z+logf(mz)-o-logf(mo)-ext[t*B_+b]; } }
    for(int k=0;k<B_;k++){ float v[N],w[N]; for(int t=0;t<N;t++){ float x=std::max(-8.f,std::min(8.f,L[t*B_+(k+t)%B_])); app[t]=scr(k,t)?-x:x; v[t]=app[t]; } walsh(v); int b=0; for(int i=0;i<N;i++) if(fabsf(v[i])>fabsf(v[b])) b=i; c[k]=(uint8_t)(b|((v[b]<0)!=((__builtin_popcount(b)&1)!=0)?64:0)); float top=fabsf(v[b]),zs=0; for(int i=0;i<N;i++){ float d=(fabsf(v[i])-top)/2; w[i]=d<-20?0:expf(d); zs+=w[i]; if(v[i]<0) w[i]=-w[i]; } for(int i=0;i<N;i++) w[i]/=zs; walsh(w); for(int t=0;t<N;t++){ float e=std::max(-0.995f,std::min(0.995f,w[t])),x=std::max(-5.f,std::min(5.f,logf((1+e)/(1-e))-app[t])); ext[t*B_+(k+t)%B_]=scr(k,t)?-x:x; } } }
  std::string o; for(int k=0;k<B_;k++) if(c[k]=='\n'||c[k]=='\r'||c[k]==8||(c[k]>=32&&c[k]<127)) o+=c[k]=='\r'?'\n':(char)c[k]; return o; }
void OliviaRx::step(std::string& out){ const int n=W_*FD/2; static thread_local std::vector<kiss_fft_cpx> a,b; a.assign(n,{0,0}); b.resize(n); for(int i=0;i<W_;i++){ auto z=buf_[(have_+i)%W_]*win_[i]; a[i].r=z.real(); a[i].i=z.imag(); } kiss_fft(plan(n),a.data(),b.data());
  const long long now=hop_++; const size_t row=(size_t)(now%rows_); float* p=&pow_[row*nf_]; for(int i=0;i<nf_;i++){ int k=i-(nf_-1)/2; auto&z=b[(k+n)%n]; p[i]=z.r*z.r+z.i*z.i; }
  { float q[160]; int m=0,st=nf_/150+1; for(int i=0;i<nf_;i+=st) q[m++]=p[i]; std::nth_element(q,q+m*2/5,q+m); double md=q[m*2/5]/0.51; noise_=noise_<=0?md:noise_+(md-noise_)/(TP*16.0); } // noise per step, from the weaker part of the band
  { const float nz=(float)std::max(noise_,1e-20); for(int f=0;f<NC;f++){ float a0[5]={},a1[5]={},all=0; const float* q=p+f; for(int k=0;k<M_;k++){ float e=q[(rev_?M_-1-k:k)*FD]; all+=e; int g=k; g^=g>>4; g^=g>>2; g^=g>>1; for(int j=0;j<B_;j++){ float& z=(g>>j&1)?a1[j]:a0[j]; if(e>z) z=e; } } const float w=1/std::max(nz,all/M_*0.5f); /* one crash of static must not count more than the signal */ float* L=&soft_[(row*NC+f)*B_]; for(int j=0;j<B_;j++) L[j]=sqrtf(a0[j]*w)-sqrtf(a1[j]*w); } }
  if(now<(N-1)*TP) return; const int BL=N*TP,bp=(int)(now%BL); const int lo=afc?0:F-1,hi=afc?NC-1:F+1;
  for(int f=lo;f<=hi;f++){ float m=metric(now,f); met_[row*NC+f]=m; float& ac=acc_[(size_t)f*BL+bp]; ac=ac<=0?m*0.4f+1.6f:ac*0.6f+m*0.4f; }
  auto met=[&](long long e,int f)->float{ return e<0||e<=now-rows_||e<(N-1)*TP?0:met_[(size_t)(e%rows_)*NC+f]; };
  auto print=[&](long long e,int f){ float m=met(e,f); if(m>=M_KEEP) out+=decode(e,f); q_+=0.5*(std::max(0.0,std::min(1.0,(m-3.0)/3.5))-q_); return m; };
  // a signal we already follow: its next block ends about here
  if(lock_&&now==end_+BL+TP/2){ long long be=end_+BL; int bf=lf_; float bs=-1; for(int d=-TP/2;d<=TP/2;d++) for(int f=std::max(lo,lf_-2);f<=std::min(hi,lf_+2);f++){ long long e=end_+BL+d; float s=met(e,f)+acc_[(size_t)f*BL+(size_t)(e%BL)]-0.04f*abs(d)-0.05f*abs(f-lf_); if(s>bs){ bs=s; be=e; bf=f; } }
    float m=print(be,bf); if(m>=M_KEEP){ miss_=0; end_=be; lf_=bf; float l=bf>lo?met(be,bf-1):0,r=bf<hi?met(be,bf+1):0,d=l+r-2*m; double fine=l>0&&r>0&&d<-1e-3?std::max(-0.5,std::min(0.5,0.5*(l-r)/d)):0; off_+=0.4*((bf-F+fine)*sp_/FD-off_); } else { end_+=BL; if(++miss_>=2) lock_=false; } return; }
  // a new one: wait one symbol to see whether a neighbouring step fits still better
  for(int f=lo;f<=hi;f++){ float m=met(now,f),ac=acc_[(size_t)f*BL+bp]; if(!(m>M_LOCK||(ac>M_ACC&&m>M_KEEP))) continue; if(lock_&&(now-end_<=TP||llabs(now-end_-BL)<=TP||m<met(end_,lf_)+0.7f)) continue; /* one symbol further the code does not fit any more, so a better fit there is another signal: the start tones can look like one */ float s=m+ac; if(cand_<0||s>candM_){ cand_=now; candM_=s; candF_=f; } }
  if(cand_>=0&&now-cand_>=TP){ long long e=cand_; int f=candF_; cand_=-1; long long first=e; if(!lock_) for(int k=1;k<BLOCKS-1;k++){ long long g=e-(long long)k*BL; if(g<=end_+BL/2||met(g,f)<M_KEEP) break; first=g; } lock_=true; miss_=0; lf_=f; end_=e; off_=(f-F)*sp_/FD; for(long long g=first;g<=e;g+=BL) print(g,f); } }
std::string OliviaRx::process(const float* x,int n){ std::string out; const int fl=(int)fir_.size(); for(int i=0;i<n;i++){ lp_[fp_]=std::complex<float>((float)cos(ph_),-(float)sin(ph_))*x[i]; if(++fp_==fl) fp_=0; ph_+=2*M_PI*f0_/FS; if(ph_>2*M_PI) ph_-=2*M_PI; if(++dp_<dec_) continue; dp_=0; std::complex<float> z=0; int q=fp_; for(int k=0;k<fl;k++){ z+=lp_[q]*fir_[k]; if(++q==fl) q=0; }
    buf_[have_]=z; if(++have_==W_) have_=0; if(++cnt_>=H_){ cnt_=0; step(out); } } return out; }
}
