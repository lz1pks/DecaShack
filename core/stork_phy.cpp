// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "stork_phy.h"
#include "../third_party/ft8_lib/fft/kiss_fft.h"
#include "../third_party/ft8_lib/fft/kiss_fftr.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <mutex>
namespace deca { namespace stork {
static const double PI=3.14159265358979323846;
// In order of speed. The last number is the code in the header: 14 and 15 came with protocol version 2.
const Level LEVELS[]={
  {0,288,1,240,"32-FSK 1/6",0,0,1,0},{0,144,2,240,"32-FSK 1/3",0,0,1,1},{0,144,2,480,"32-FSK 2/3",0,0,1,2},
  {2,72,4,512,"QPSK 1/16",-2,32,1,14},{2,36,8,512,"QPSK 1/8",-2,32,1,3},{2,36,8,1024,"QPSK 1/4",-1,32,1,4},{2,36,8,1680,"QPSK 2/5",0,24,1,5},{2,36,8,2560,"QPSK 5/8",1,16,1.2,6},
  {4,36,8,3120,"16QAM 3/8",3,16,1.2,15},{4,36,8,4160,"16QAM 1/2",3,16,1.2,7},{4,36,8,5760,"16QAM 7/10",4,16,1.2,8},
  {6,36,8,7480,"64QAM 3/5",5,16,1.2,9},{6,36,8,9360,"64QAM 3/4",5.8,16,1.2,10},{6,36,8,10600,"64QAM 17/20",6.5,16,1.2,11},
  {8,36,8,12640,"256QAM 3/4",8.2,16,1.2,12},{8,36,8,14144,"256QAM 17/20",9.3,16,1.2,13}};
// first row: this version; second: stations with program version 1.x, which clip less
const float LEVEL_POWER_DB[2][NLEVELS]={{0,0,0,-2.5f,-2.5f,-2.7f,-3.0f,-3.3f,-4.8f,-4.8f,-5.3f,-6.0f,-6.7f,-7.2f,-8.7f,-9.4f},{0,0,0,-4.9f,-4.9f,-5.0f,-5.4f,-5.6f,-6.6f,-6.6f,-7.4f,-8.2f,-8.7f,-9.2f,-9.4f,-9.9f}};
const float LEVEL_SDR_DB[2][NLEVELS]={{99,99,99,9.4f,9.4f,10.1f,11.1f,12.1f,15.3f,15.3f,17.6f,20.7f,23.9f,26.3f,38,45},{99,99,99,17.5f,17.5f,17.6f,18.7f,20.2f,23.8f,23.8f,28.2f,34.5f,37.3f,41.6f,47.5f,51}}; // signal to clipping distortion on one carrier
static const int CAPREF[NCAP]={4,7,9,11,13,14},CLS[NLEVELS]={0,0,0,0,0,0,0,1,2,2,2,3,3,4,5,5};
static const double NEED[NLEVELS]={0,0,0,0.8,0.85,1.02,1.01,1.04,1.06,1.07,1.06,1.10,1.05,1.03,1.06,1.04}; // capacity over content where most blocks decode, measured by simulation
// Stork FM: 69 carriers, guard interval 2 ms (wide: 1 ms), long blocks at the fast levels
static const Level LEVELS_FM[NLEVELS]={
  {0,288,1,240,"32-FSK 1/6",0,0,1,0},{0,144,2,240,"32-FSK 1/3",0,0,1,1},{0,144,2,480,"32-FSK 2/3",0,0,1,2},
  {2,72,8,3416,"QPSK 3/8",0,24,1,3},{2,72,8,4552,"QPSK 1/2",1,16,1.2,4},{4,72,8,6832,"16QAM 3/8",3,16,1.2,5},{4,72,8,9104,"16QAM 1/2",3,16,1.2,6},{4,72,8,12752,"16QAM 7/10",4,16,1.2,7},
  {6,72,8,16392,"64QAM 3/5",5,16,1.2,8},{6,72,8,20488,"64QAM 3/4",5.8,16,1.2,9},{6,72,8,23224,"64QAM 17/20",6.5,16,1.2,10},
  {8,72,8,27320,"256QAM 3/4",8.2,16,1.2,11},{8,72,8,30968,"256QAM 17/20",9,16,1.2,12},{8,72,8,32784,"256QAM 9/10",9,16,1.2,13},{10,72,8,37952,"1024QAM 5/6",10,16,1.2,14},{10,72,8,40984,"1024QAM 9/10",10,16,1.2,15}};
static const float POWER_FM[2][NLEVELS]={{0,0,0,-2.9f,-3.3f,-4.8f,-4.7f,-5.3f,-6.2f,-6.7f,-7.3f,-8.7f,-9.3f,-9.4f,-9.8f,-9.8f},{0,0,0,-2.9f,-3.3f,-4.8f,-4.7f,-5.3f,-6.2f,-6.7f,-7.3f,-8.7f,-9.3f,-9.4f,-9.8f,-9.8f}};
static const float SDR_FM[2][NLEVELS]={{99,99,99,11.2f,12.3f,15.5f,15.5f,17.9f,20.9f,23.9f,27.0f,37.6f,45,45,60,60},{99,99,99,11.2f,12.3f,15.5f,15.5f,17.9f,20.9f,23.9f,27.0f,37.6f,45,45,60,60}};
static const int CAPREF_FM[NCAPMAX]={4,6,9,10,12,13,15},CLS_FM[NLEVELS]={0,0,0,0,0,1,1,1,2,2,3,4,4,5,6,6};
static const double NEED_FM[NLEVELS]={0,0,0,0.95,1.01,1.07,1.06,1.07,1.095,1.06,1.02,1.045,1.01,0.985,1.025,0.98};
const Form HF={false,NCAR,NCP,12,LEVELS,NCAP,CAPREF,CLS,LEVEL_POWER_DB,LEVEL_SDR_DB,NEED,-1.03,2};
const Form FM={true,69,24,8,LEVELS_FM,NCAPMAX,CAPREF_FM,CLS_FM,POWER_FM,SDR_FM,NEED_FM,-0.64,4};
int levelOfWire(int w,const Form& F){ for(int l=0;l<NLEVELS;l++) if(F.lv[l].wire==w) return l; return 0; }
ClipTune clipTune;
static const int PCLASS[4]={1,7,4,10};
static inline bool isPilot(int c,int t){ return c%12==PCLASS[t&3]; }
int slotBits(int l,const Form& F){ const Level& L=F.lv[l]; if(!L.bits) return L.slotSyms*5; return (F.nc*L.slotSyms-F.nc/3*(L.slotSyms/4))*L.bits; }
int payloadSamples(int l,int n,const Form& F){ const Level& L=F.lv[l]; return L.bits?(L.slotSyms*n+NTRAIN)*F.sym():L.slotSyms*n*NSYM; }
double frameSeconds(int l,int n,const Form& F){ return (NLEAD*NSYM+payloadSamples(l,n,F))/(double)FS; }

uint16_t Header::pack(const Form& F) const {
  if(type==FT_DATA){ int ln=nslots>=8?3:nslots>=4?2:nslots>=2?1:0; return (uint16_t)((0<<13)|(F.lv[level].wire<<9)|(ln<<7)|(rv<<5)|(seq<<3)|((ctrl?1:0)<<2)|0x1); }
  if(type==FT_SHORT) return (uint16_t)((3<<13)|(code<<9)|0x0A5);
  return (uint16_t)((type<<13)|((bitmap&255)<<5)|(F.lv[level].wire<<1)|(seq&1));
}
bool Header::unpack(uint16_t w,Header& h,const Form& F){
  h=Header(); h.type=w>>13;
  if(h.type==FT_DATA){ h.level=levelOfWire((w>>9)&15,F); h.nslots=1<<((w>>7)&3); h.rv=(w>>5)&3; h.seq=(w>>3)&3; h.ctrl=(w>>2)&1; return (w&3)==1&&h.nslots<=F.lv[h.level].maxSlots; }
  if(h.type==FT_SHORT){ h.code=(w>>9)&15; return (w&511)==0x0A5; }
  h.bitmap=(w>>5)&255; h.level=levelOfWire((w>>1)&15,F); h.seq=w&1; return true;
}
// GF(32), x^5+x^2+1
struct GF{ int ex[62],lg[32]; GF(){ int x=1; for(int i=0;i<31;i++){ ex[i]=ex[i+31]=x; lg[x]=i; x<<=1; if(x&32)x^=0x25; } lg[0]=-1; } int mul(int a,int b)const{ return a&&b?ex[lg[a]+lg[b]]:0; } };
static const GF gf;
static const int PRE[NPRE]={4,19,11,28,0,22,7,31,14,25,2,17,9};
static void headerTones(uint16_t w,uint16_t mask,int* t){
  int a=w>>10,b=(w>>5)&31,c=w&31; Xorshift32 r(0x4B455354u^((uint32_t)mask*0x9E3779B1u));
  for(int i=0;i<NHDR;i++){ int x=gf.ex[i*2%31]; t[i]=(a^gf.mul(b,x)^gf.mul(c,gf.mul(x,x)))^((r.next()>>9)&31); }
}
static const std::vector<int>& bitPerm(int E){ static std::vector<std::vector<int>> cache(46000); static std::mutex* mu=new std::mutex; std::lock_guard<std::mutex> l(*mu);
  auto& p=cache[E]; if(p.empty()){ p.resize(E); for(int i=0;i<E;i++)p[i]=i; Xorshift32 r(0x1234567u+E); for(int i=E-1;i>0;i--) std::swap(p[i],p[r.next()%(uint32_t)(i+1)]); } return p; }
void prepare(const Form& F){ for(int l=0;l<NLEVELS;l++){ Turbo::get(F.lv[l].K); bitPerm(slotBits(l,F)); } }
static cf trainSym(int c,int nc){ double a=PI*c*c/nc; return cf((float)cos(a),(float)sin(a)); }
struct PilotPN{ std::vector<cf> v; PilotPN(uint32_t seed,int n){ Xorshift32 r(seed); v.resize(n); for(auto&x:v){ int q=(r.next()>>7)&3; x=cf(q&1?1.f:-1.f,q&2?1.f:-1.f); } } }; // |x|=sqrt2 : +3 dB boost
static const PilotPN pnHf(0x50494C54u,NCAR*300),pnFm(0x464D3639u,NCARMAX*580);
static const cf* pilots(const Form& F){ return F.fm?pnFm.v.data():pnHf.v.data(); }
static float pam(const uint8_t* b,int n){ // gray PAM, unit-spacing 2, b[0]=sign
  int v=0,p=0; for(int i=0;i<n;i++){ p^=b[i]; v=v*2+p; } return (float)(2*v-((1<<n)-1)); }
static float qnorm(int m){ return m==2?0.70710678f:m==4?0.31622777f:m==6?0.15430335f:m==8?0.07669650f:0.03828921f; }

std::vector<float> modulate(const Header& h,uint16_t mask,const std::vector<std::vector<uint8_t>>& slots,const std::vector<int>& slotRv,bool peakNorm,const Form& F){ const int nc=F.nc,cp=F.cp,ps=F.sym(); const cf* pv=pilots(F);
  std::vector<int> tones(PRE,PRE+NPRE); int ht[NHDR]; headerTones(h.pack(F),mask,ht); tones.insert(tones.end(),ht,ht+NHDR);
  std::vector<std::vector<uint8_t>> coded; const Level* L=nullptr; int E=0,n=0;
  if(h.hasPayload()){ L=&F.lv[h.level]; E=slotBits(h.level,F); n=h.nslots; const Turbo& tc=Turbo::get(L->K); const auto& pm=bitPerm(E);
    for(int s=0;s<n;s++){ std::vector<uint8_t> b(L->K),o,q(E); for(int i=0;i<L->K;i++) b[i]=(slots[s][i>>3]>>(7-(i&7)))&1; tc.encode(b,s<(int)slotRv.size()?slotRv[s]:0,E,o);
      Xorshift32 r(0xC0DEu+s); for(int i=0;i<E;i++) q[i]=o[pm[i]]^((r.next()>>11)&1); coded.push_back(q); }
    if(!L->bits){ Xorshift32 r(0x46534Bu); std::vector<int> pos(n,0);
      for(int k=0;k<L->slotSyms*n;k++){ int s=k%n,v=0; for(int i=0;i<5;i++) v=v*2+coded[s][pos[s]++]; tones.push_back((v^(v>>1))^((r.next()>>9)&31)); } } }
  // continuous-phase 32-FSK part, frequency transitions smoothed over 2 ms
  std::vector<float> out; double ph=0; const int SM=24; size_t nt=tones.size(); out.reserve((nt+300)*NSYM);
  for(size_t i=0;i<nt;i++){ double f=(CAR0+2*tones[i])*37.5,fp=i?(CAR0+2*tones[i-1])*37.5:f;
    for(int k=0;k<NSYM;k++){ double g=k<SM?0.5-0.5*cos(PI*(k+0.5)/SM):1; ph+=2*PI*(fp+(f-fp)*g)/FS; float env=1; 
      if(i==0&&k<48) env=(float)(0.5-0.5*cos(PI*k/48)); if(i==nt-1&&k>=NSYM-48) env=(float)(0.5-0.5*cos(PI*(NSYM-k)/48));
      out.push_back((float)sin(ph)*env); } }
  if(!L||!L->bits) { if(!peakNorm) for(auto&x:out) x*=1.41421356f; return out; }  // equal-mean-power: rms 1
  size_t o0=out.size(); int nd=L->slotSyms*n; out.resize(o0+(size_t)(nd+NTRAIN)*ps,0.f);
  kiss_fft_cfg inv=kiss_fft_alloc(NFFT,1,0,0),fwd=kiss_fft_alloc(NFFT,0,0,0); std::vector<int> pos(n,0); int re=0; const float qn=qnorm(L->bits); int hb=L->bits/2;
  float tilt[NCARMAX]; { double s=0; /* the noise of an FM receiver grows with the audio frequency: the upper carriers get more power */ for(int c=0;c<nc;c++){ double q=F.fm?sqrt((CAR0+c)/40.0):1; tilt[c]=(float)q; s+=q; } for(int c=0;c<nc;c++) tilt[c]=sqrtf((float)(tilt[c]*nc/s)); }
  std::vector<cf> prevTail(cp,cf(0,0)); const int TP=F.tp;
  for(int t=-NTRAIN;t<nd;t++){
    kiss_fft_cpx X[NFFT],x[NFFT]; memset(X,0,sizeof X);
    for(int c=0;c<nc;c++){ cf v; if(t<0) v=trainSym(c,nc); else if(isPilot(c,t)) v=pv[t*nc+c];
      else{ int s=re++%n; const uint8_t* b=&coded[s][pos[s]]; pos[s]+=L->bits; v=cf(pam(b,hb)*qn,pam(b+hb,hb)*qn); }
      if(F.fm) v*=tilt[c];
      X[CAR0+c].r=v.real(); X[CAR0+c].i=v.imag(); }
    double p0=0; for(int c=0;c<nc;c++){ p0+=X[CAR0+c].r*X[CAR0+c].r+X[CAR0+c].i*X[CAR0+c].i; }
    kiss_fft(inv,X,x);
    for(int it=0,ni=clipTune.it>0?clipTune.it:L->clipIt;it<ni;it++){ float A2=(float)(p0*pow(10,(clipTune.db>-90?clipTune.db:L->clipDb)/10)); bool c=false; const float mu=it+1<ni?(float)(clipTune.mu>0?clipTune.mu:L->clipMu):1.f;
      for(int k=0;k<NFFT;k++){ float m=x[k].r*x[k].r+x[k].i*x[k].i; if(m>A2){ float g=1-mu*(1-sqrtf(A2/m)); x[k].r*=g; x[k].i*=g; c=true; } }
      if(!c) break; kiss_fft(fwd,x,X); for(int k=0;k<NFFT;k++){ if(k<CAR0||k>=CAR0+nc) X[k].r=X[k].i=0; else{ X[k].r/=NFFT; X[k].i/=NFFT; } } kiss_fft(inv,X,x); }
    float* d=&out[o0+(size_t)(t+NTRAIN)*ps]; const float g=1.f/sqrtf((float)nc);     // envelope rms 1 before clipping
    for(int k=0;k<ps;k++){ int j=(k-cp+NFFT)%NFFT; float w=k<TP?(float)(0.5-0.5*cos(PI*(k+0.5)/TP)):1.f; float v=x[j].r*g*w; if(k<TP) v+=prevTail[k].real()*g*(1-w); d[k]+=v; }
    for(int k=0;k<TP;k++) prevTail[k]=cf(x[k].r,x[k].i);
  }
  kiss_fft_free(inv); kiss_fft_free(fwd);
  if(peakNorm){ float pk=0; for(size_t i=o0;i<out.size();i++) pk=std::max(pk,fabsf(out[i])); for(size_t i=o0;i<out.size();i++) out[i]/=pk; }
  else{ double e=0; for(size_t i=o0;i<out.size();i++) e+=out[i]*out[i]; float s=(float)sqrt((out.size()-o0)/e); for(size_t i=o0;i<out.size();i++) out[i]*=s; for(size_t i=0;i<o0;i++) out[i]*=1.41421356f; }
  return out;
}

struct Plans{ kiss_fftr_cfg r640; kiss_fft_cfg c320,i320; Plans(){ r640=kiss_fftr_alloc(640,0,0,0); c320=kiss_fft_alloc(320,0,0,0); i320=kiss_fft_alloc(320,1,0,0);} };
static Plans& plans(){ static thread_local Plans p; return p; }
static const int HB0=2*CAR0-6, HBN=4*NTONE+12; // half-bin range kept: tones at 2*CAR0+4*i +-5
Receiver::Receiver(){ spec_.assign(8*NPRE+1,std::vector<float>(HBN)); win_.resize(NFFT); for(int i=0;i<NFFT;i++) win_[i]=1; reset(); }
void Receiver::reset(){ st_=SEARCH; base_=total_; nextHop_=total_; buf_.clear(); hopCount_=0; best_=0; since_=0; }
void Receiver::process(const float* x,int n){
  buf_.insert(buf_.end(),x,x+n); total_+=n;
  for(;;){
    if(st_==SEARCH){ if(nextHop_+NFFT>total_) break; searchHop(); }
    else if(st_==HEADER){ if(start_+(long long)NLEAD*NSYM+NSYM>total_+NSYM-8) break;
      if(!header()){ st_=SEARCH; nextHop_=start_+4*NSYM; if(nextHop_<base_)nextHop_=base_; hopCount_=0; best_=0; since_=0; continue; }
      if(onHeader) onHeader(h_,hm_);
      if(h_.hasPayload()) st_=PAYLOAD;
      else{ Frame f; f.h=h_; f.mask=hm_; f.freqOff=(float)f0_; f.snrDb=hSnr_; nextHop_=start_+NLEAD*NSYM; st_=SEARCH; hopCount_=0; best_=0; since_=0; if(onFrame) onFrame(f); } }
    else{ long long end=start_+(long long)NLEAD*NSYM+payloadSamples(h_.level,h_.nslots,*form); if(end+4>total_) break; payload(); nextHop_=end; st_=SEARCH; hopCount_=0; best_=0; since_=0; }
  }
  trim();
}
void Receiver::trim(){ long long keep=st_==SEARCH?nextHop_-(long long)(2*NPRE+3)*NSYM:start_-2*NSYM; if(keep-base_>(long long)FS){ size_t d=(size_t)std::min<long long>(keep-base_,buf_.size()); buf_.erase(buf_.begin(),buf_.begin()+d); base_+=d; } }
void Receiver::searchHop(){
  float in[640]; memset(in,0,sizeof in); const float* s=&buf_[(size_t)(nextHop_-base_)]; for(int i=0;i<NFFT;i++) in[i]=s[i];
  kiss_fft_cpx X[321]; kiss_fftr(plans().r640,in,X);
  int R=(int)spec_.size(); auto& row=spec_[(size_t)(hopCount_%R)]; double mean=0;
  for(int i=0;i<HBN;i++){ int b=HB0+i; row[i]=X[b].r*X[b].r+X[b].i*X[b].i; mean+=row[i]; }
  mean=mean/HBN+1e-20; for(auto&v:row) v=(float)std::min(8.0,v/mean);
  // candidate whose LAST preamble symbol started at this hop
  if(hopCount_>=8*(NPRE-1)){ double b=0; int bf=0; const float* rows[NPRE]; for(int k=0;k<NPRE;k++) rows[k]=spec_[(size_t)((hopCount_-8*(NPRE-1-k))%R)].data();
    for(int f=-5;f<=5;f++){ double m=0; for(int k=0;k<NPRE;k++) m+=rows[k][2*CAR0+4*PRE[k]+f-HB0]; if(m>b){b=m;bf=f;} }
    if(b>39&&b>best_){ best_=b; bestF_=bf; bestPos_=nextHop_-(long long)(NPRE-1)*NSYM; since_=0; } else if(best_>0) since_++; }
  hopCount_++; nextHop_+=HOP;
  if(best_>0&&since_>=8*(NPRE-1)) fine();
}
cf Receiver::tone(long long pos,double hz) const { // |DFT| over one FFT window
  long long o=pos-base_; double c=2*PI*hz/FS; cf w((float)cos(c),(float)-sin(c)),p(1,0),a(0,0);
  for(int i=0;i<NFFT;i++){ long long j=o+i; if(j>=0&&j<(long long)buf_.size()) a+=buf_[(size_t)j]*p; p*=w; } return a; }
void Receiver::fine(){
  // bestPos_ = window start; useful window centre of the tone gives symbol start = pos - NCP/2
  double f=bestF_*18.75; long long p=bestPos_;
  auto met=[&](long long pp,double ff){ double m=0; for(int k=0;k<NPRE;k++) m+=std::norm(tone(pp+(long long)k*NSYM,(CAR0+2*PRE[k])*37.5+ff)); return m; };
  double b=-1,bf=f; for(int i=-3;i<=3;i++){ double m=met(p,f+i*6.25); if(m>b){b=m;bf=f+i*6.25;} } f=bf;
  // the correlation is flat over the guard interval: use the centroid of its top part
  for(int pass=0;pass<6;pass++){ double m[17],mx=0; int st=pass<4?12:8; for(int d=-8;d<=8;d++){ m[d+8]=met(p+d*st,f); mx=std::max(mx,m[d+8]); }
    double cw=0,cs=0; for(int d=-8;d<=8;d++){ double w=std::max(0.0,m[d+8]-0.72*mx); cw+=w; cs+=w*d*st; } int mv=(int)std::lrint(cs/cw); p+=mv; if(pass<4&&abs(mv)<6) pass=3; }
  b=-1; bf=f; for(int i=-4;i<=4;i++){ double m=met(p,f+i*1.5); if(m>b){b=m;bf=f+i*1.5;} } f=bf;
  f0_=f; start_=p-NCP/2; if(start_<base_) start_=base_; st_=HEADER;
}
void Receiver::bins(long long pos,double foff,cf* X) const { // windowed FFT at pos with frequency correction; X[0..NCAR)
  kiss_fft_cpx a[NFFT],A[NFFT]; long long o=pos-base_; double c=2*PI*foff/FS; double th=-c*(double)((pos-start_)%((long long)FS*1000)); std::complex<double> p(cos(th),sin(th)),w(cos(c),-sin(c));
  for(int i=0;i<NFFT;i++){ long long j=o+i; float v=(j>=0&&j<(long long)buf_.size())?buf_[(size_t)j]:0.f; a[i].r=v*(float)p.real(); a[i].i=v*(float)p.imag(); p*=w; }
  kiss_fft(plans().c320,a,A); for(int k=0;k<form->nc;k++) X[k]=cf(A[CAR0+k].r,A[CAR0+k].i);
}
static double lnI0(double x){ return x<3?log(1+x*x/4+x*x*x*x/64+x*x*x*x*x*x/2304):x-0.5*log(2*PI*x)+0.125/x; }
bool Receiver::header(){
  float e[NLEAD][NTONE]; double sig=0,tot=0;
  for(int k=0;k<NLEAD;k++){ cf X[NCARMAX]; bins(start_+(long long)k*NSYM+NCP/2,f0_,X); for(int t=0;t<NTONE;t++) e[k][t]=std::norm(X[2*t]); }
  for(int k=0;k<NPRE;k++){ sig+=e[k][PRE[k]]; for(int t=0;t<NTONE;t++) if(t!=PRE[k]) tot+=e[k][t]; }
  double n0=tot/(NPRE*(NTONE-1))+1e-20, es=std::max(sig/NPRE-n0,0.3*n0); hSnr_=(float)(10*log10(es/n0)-19.03);
  float m[NHDR][NTONE]; double g=es/n0; for(int k=0;k<NHDR;k++){ for(int t=0;t<NTONE;t++) m[k][t]=(float)(std::min(e[NPRE+k][t]/n0,40.0+4*g)*g/(1+g)); }
  double best=-1,second=-1; uint16_t bw=0,bm=0; int nm=mA_==mB_?1:2;
  for(int q=0;q<nm;q++){ uint16_t mk=q?mB_:mA_; static thread_local std::vector<float> s1; s1.assign(1024,0.f); int scr[NHDR]; { int z[NHDR]; headerTones(0,mk,z); for(int i=0;i<NHDR;i++) scr[i]=z[i]; }
    for(int w=0;w<32768;w++){ int a=w>>10,b=(w>>5)&31,c=w&31; double s=0; static thread_local int bx[NHDR][32],cx[NHDR][32]; static thread_local bool in=false; if(!in){ for(int i=0;i<NHDR;i++){ int x=gf.ex[i*2%31]; for(int v=0;v<32;v++){ bx[i][v]=gf.mul(v,x); cx[i][v]=gf.mul(v,gf.mul(x,x)); } } in=true; }
      for(int i=0;i<NHDR;i++) s+=m[i][a^bx[i][b]^cx[i][c]^scr[i]];
      if(s>best){ second=best; best=s; bw=(uint16_t)w; bm=mk; } else if(s>second) second=s; } }
  // reject noise: the winner must stand clear of the runner-up and match a real frame word
  double gap=(best-second)/(g/(1+g)); if(gap<7.0) return false;
  Header h; if(!Header::unpack(bw,h,*form)) return false; h_=h; hm_=bm; return true;
}
static void cholSolve(std::vector<double>& A,int n,std::vector<double>& B,int nr){ // in place; B is n x nr row-major
  for(int j=0;j<n;j++){ double d=A[j*n+j]; for(int k=0;k<j;k++) d-=A[j*n+k]*A[j*n+k]; d=sqrt(std::max(d,1e-12)); A[j*n+j]=d; for(int i=j+1;i<n;i++){ double s=A[i*n+j]; for(int k=0;k<j;k++) s-=A[i*n+k]*A[j*n+k]; A[i*n+j]=s/d; } }
  for(int r=0;r<nr;r++){ for(int i=0;i<n;i++){ double s=B[i*nr+r]; for(int k=0;k<i;k++) s-=A[i*n+k]*B[k*nr+r]; B[i*nr+r]=s/A[i*n+i]; } for(int i=n-1;i>=0;i--){ double s=B[i*nr+r]; for(int k=i+1;k<n;k++) s-=A[k*n+i]*B[k*nr+r]; B[i*nr+r]=s/A[i*n+i]; } } }
static float log2p(float x){ return logf(1+x)*1.442695f; }
void Receiver::payload(){
  const Form& F=*form; const Level& L=F.lv[h_.level]; int n=h_.nslots,E=slotBits(h_.level,F); Frame f; f.h=h_; f.mask=hm_; f.snrDb=hSnr_; std::vector<std::vector<float>> q(n,std::vector<float>(E));
  long long p0=start_+(long long)NLEAD*NSYM; std::vector<int> pos(n,0);
  if(!L.bits){ int ns=L.slotSyms*n; std::vector<float> e((size_t)ns*NTONE); double mx=0,all=0; std::vector<double> col(NTONE,0);
    for(int k=0;k<ns;k++){ cf X[NCARMAX]; bins(p0+(long long)k*NSYM+NCP/2,f0_,X); float m=0; for(int t=0;t<NTONE;t++){ float v=std::norm(X[2*t]); e[k*NTONE+t]=v; all+=v; m=std::max(m,v); } mx+=m; }
    double n0=(all-mx)/(ns*(NTONE-1))*1.03+1e-20; // small bias correction (max removed)
    double es=std::max((all/ns-NTONE*n0),0.5*n0); double g=es/n0; f.snrDb=(float)(10*log10(g)-19.03);
    Xorshift32 r(0x46534Bu);
    for(int k=0;k<ns;k++){ int scr=(r.next()>>9)&31,s=k%n; double l[32];
      // mixture metric: noncoherent (I0) with amplitude taken from the running average, softened for fading
      for(int v=0;v<32;v++){ double x=e[k*NTONE+((v^(v>>1))^scr)]/n0; double a=lnI0(2*sqrt(std::min(x,400.0)*g))-g, b2=x*g/(1+g)-log(1+g); l[v]=0.5*(a+b2); }
      for(int b=0;b<5;b++){ double m1=-1e9,m0=-1e9; for(int v=0;v<32;v++){ double&m=((v>>(4-b))&1)?m1:m0; double hi=std::max(m,l[v]),lo=std::min(m,l[v]); m=hi+(hi-lo<20?log1p(exp(lo-hi)):0); } q[s][pos[s]++]=(float)std::max(-20.0,std::min(20.0,m1-m0)); } }
    f.freqOff=(float)f0_;
  } else {
    int nd=L.slotSyms*n; const int nc=F.nc,ng=nc/3,cp=F.cp,ps=F.sym(); const cf* pv=pilots(F); cf T1[NCARMAX],T2[NCARMAX];
    // timing: impulse response from the training symbols, put its energy inside the guard interval
    long long w0=p0+cp-(F.fm?8:14);
    for(int it=0;it<3;it++){ bins(w0,f0_,T1); bins(w0+ps,f0_,T2); // interference excision: carriers far above the median are limited before they can steer timing or frequency
      float md[NCARMAX],sc[NCARMAX]; for(int c=0;c<nc;c++) md[c]=std::norm(T1[c])+std::norm(T2[c]);
      std::nth_element(md,md+nc/2,md+nc); for(int c=0;c<nc;c++){ float e=std::norm(T1[c])+std::norm(T2[c]); sc[c]=e>8*md[nc/2]?md[nc/2]/e:1.f; }
      cf z(0,0); for(int c=0;c<nc;c++) z+=T2[c]*std::conj(T1[c])*sc[c]; f0_+=std::arg(z)/(2*PI*ps/(double)FS);
    kiss_fft_cpx H[NFFT],c[NFFT]; memset(H,0,sizeof H); for(int k=0;k<nc;k++){ float w=(float)(0.54-0.46*cos(2*PI*(k+0.5)/nc)); cf v=(T1[k]+T2[k])*std::conj(trainSym(k,nc))*w*sc[k]; H[k].r=v.real(); H[k].i=v.imag(); }
      kiss_fft(plans().i320,H,c); double pw[NFFT]; double mxp=0,av=0; for(int i=0;i<NFFT;i++){ pw[i]=c[i].r*c[i].r+c[i].i*c[i].i; mxp=std::max(mxp,pw[i]); av+=pw[i]/NFFT; }
      for(int i=0;i<NFFT;i++) pw[i]=std::max(0.0,pw[i]-std::max(3*av*0.5,0.05*mxp)); // ignore the noise floor
      double cs=0,cw=0; for(int d=-70;d<=130;d++){ double v=pw[(d+NFFT)%NFFT]; cs+=v*d; cw+=v; }
      double ctr=cw>0?cs/cw:14; // energy centroid relative to the window start (positive = path arrives later)
      int sh=(int)std::lrint(ctr-cp*0.42); sh=std::max(-60,std::min(90,sh)); w0+=sh; if(it&&abs(sh)<3) break; }
    bins(w0,f0_,T1); bins(w0+ps,f0_,T2);
    std::vector<cf> Y((size_t)nd*nc); double slip=0; auto grab=[&]{ for(int t=0;t<nd;t++){ const double d=slip*(t+NTRAIN); const int sh=(int)std::lrint(d); cf* y=&Y[(size_t)t*nc]; bins(w0+(long long)(t+NTRAIN)*ps+sh,f0_,y); if(slip!=0) for(int c=0;c<nc;c++){ double a=2*PI*(CAR0+c)*(d-sh)/NFFT; y[c]*=cf((float)cos(a),(float)sin(a)); } } }; grab();
    cf ht[NCARMAX]; float dn[NCARMAX],pt[NCARMAX]; double ns=0,md0=0;
    auto train=[&]{ ns=0; for(int c=0;c<nc;c++){ ht[c]=(T1[c]+T2[c])*0.5f*std::conj(trainSym(c,nc)); dn[c]=std::norm(T1[c]-T2[c])*0.5f; pt[c]=std::norm(ht[c]); }
      std::nth_element(pt,pt+nc/2,pt+nc); md0=pt[nc/2]; int k=0; for(int c=0;c<nc;c++) if(std::norm(ht[c])<12*md0){ ns+=dn[c]; k++; } ns/=std::max(1,k); }; train();
    auto pil=[&](int c,int t){ return Y[(size_t)t*nc+c]*std::conj(pv[t*nc+c])*0.5f; };
    enum { NG=NCARMAX/3 }; double gn[NG]; bool badg[NG]; { double pm=0; std::vector<double> v(ng); for(int g=0;g<ng;g++){ int c=1+3*g; double s=0,q=0; int k=0,m=0; for(int t=0;t<nd;t++) if(isPilot(c,t)){ q+=std::norm(pil(c,t)); m++; if(t+8<nd){ s+=std::norm(pil(c,t)-2.f*pil(c,t+4)+pil(c,t+8))/6; k++; } } gn[g]=v[g]=2*s/std::max(1,k); pm+=q/std::max(1,m)/ng; }
      std::nth_element(v.begin(),v.begin()+ng/2,v.end()); for(int g=0;g<ng;g++) badg[g]=gn[g]>6*v[ng/2]&&gn[g]>0.3*std::min(md0,pm); }
    auto bad=[&](int c){ return badg[(c-1)/3]; };
    auto cfo=[&]{ for(int pass=0;pass<2;pass++){ cf z(0,0); int lag=pass?8:4; for(int t=0;t+lag<nd;t++) for(int c=PCLASS[t&3];c<nc;c+=12) if(!bad(c)) z+=pil(c,t+lag)*std::conj(pil(c,t)); double df=std::arg(z)/(2*PI*lag*ps/(double)FS); f0_+=df;
      for(int t=-NTRAIN;t<nd;t++){ double a=-2*PI*df*((double)(w0-start_)+(double)(t+NTRAIN)*ps)/FS; cf r((float)cos(a),(float)sin(a)); if(t<0){ cf* T=t==-2?T1:T2; for(int c=0;c<nc;c++)T[c]*=r; } else for(int c=0;c<nc;c++) Y[(size_t)t*nc+c]*=r; } } train(); }; cfo();
    // Stork FM has long frames and a short guard interval: follow the difference of the two sound card clocks, in samples per symbol, or the window runs out of the guard interval
    if(F.fm&&nd>=72) for(int pass=0;pass<3;pass++){ const int lag=pass==0?8:pass==1?32:std::min(96,nd/3)/4*4; double sw=0,sx=0,sy=0,sxx=0,sxy=0; cf all(0,0); std::vector<cf> z(ng,cf(0,0)); for(int t=0;t+lag<nd;t++) for(int c=PCLASS[t&3];c<nc;c+=12) if(!bad(c)) z[(c-1)/3]+=pil(c,t+lag)*std::conj(pil(c,t));
      for(cf q:z) all+=q; for(int g=0;g<ng;g++){ double w=std::abs(z[g]),x=3*g,y=std::arg(z[g]*std::conj(all)); sw+=w; sx+=w*x; sy+=w*y; sxx+=w*x*x; sxy+=w*x*y; }
      double den=sw*sxx-sx*sx; if(den<=0) break; double ds=-(sw*sxy-sx*sy)/den*NFFT/(2*PI*lag); if(pass==0&&fabs(ds)>0.2) break; slip+=ds; grab(); cfo(); }
    // Delay profile over the whole frame, relative to the window start. A path that was faded during the training still counts, so the window ends up right for all of them.
    const int DL=-48; enum { DN=101 }; double prof[DN]; double dctr=cp*0.42,dhalf=cp*0.45;
    { static std::vector<cf> phs[2]; static std::once_flag of[2]; std::vector<cf>& ph=phs[F.fm]; std::call_once(of[F.fm],[&]{ ph.resize(DN*ng); for(int d=0;d<DN;d++) for(int g=0;g<ng;g++){ double a=2*PI*(1+3*g+CAR0)*(d+DL)/NFFT,w=0.54-0.46*cos(2*PI*(g+0.5)/ng); ph[d*ng+g]=cf((float)(w*cos(a)),(float)(w*sin(a))); } });
      // The pilots cannot tell offsets 1/(4 symbols) = 8.15 Hz apart, but with a wrong one the profile is smeared. Weak signals only: the training is exact otherwise.
      if(L.bits==2){ double bm=0; int bk=0; for(int k:{0,-1,1,-2,2}){ double pr[DN]={0}; const cf st[4]={cf(1,0),cf(0,-1),cf(-1,0),cf(0,1)}; for(int t=0;t+3<nd;t+=4){ cf q[NG]; for(int j=0;j<4;j++) for(int c=PCLASS[j];c<nc;c+=12) q[(c-1)/3]=bad(c)?cf(0,0):pil(c,t+j)*st[(k*j)&3]; for(int d=0;d<DN;d+=2){ cf z(0,0); for(int g=0;g<ng;g++) z+=q[g]*ph[d*ng+g]; pr[d]+=std::norm(z); } } double q2=0,q1=0; for(int d=0;d<DN;d+=2){ q2+=pr[d]*pr[d]; q1+=pr[d]; } q2/=q1*q1; if(q2>bm*(k?1.05:1)){ bm=q2; bk=k; } }
        if(bk){ double df=bk*FS/(4.0*ps); f0_+=df; bins(w0,f0_,T1); bins(w0+ps,f0_,T2); grab(); cfo(); } }
      memset(prof,0,sizeof prof); int m=0; for(int t=0;t+3<nd;t+=4,m++){ cf q[NG]; for(int k=0;k<4;k++) for(int c=PCLASS[k];c<nc;c+=12) q[(c-1)/3]=bad(c)?cf(0,0):pil(c,t+k); for(int d=0;d<DN;d++){ cf z(0,0); for(int g=0;g<ng;g++) z+=q[g]*ph[d*ng+g]; prof[d]+=std::norm(z); } }
      double srt[DN]; std::copy(prof,prof+DN,srt); std::nth_element(srt,srt+DN/5,srt+DN); double mx=*std::max_element(prof,prof+DN),fl=srt[DN/5]*(1+3.5/sqrt((double)m)),cw=0; for(double&v:prof){ v=std::max(0.0,v-std::max(fl,0.02*mx)); cw+=v; }
      if(cw>0){ int bs=0; double bc=1e300; for(int sh=-40;sh<=60;sh++){ double c=0; for(int d=0;d<DN;d++) if(prof[d]>0){ double x=d+DL-sh-(F.fm?8.0:18.0),o=std::max(0.0,fabs(x)-(F.fm?6:15)); c+=prof[d]*(o*o+0.004*x*x); } if(c<bc){ bc=c; bs=sh; } }
        if(abs(bs)>2){ w0+=bs; bins(w0,f0_,T1); bins(w0+ps,f0_,T2); grab(); cfo(); } else bs=0;
        // the width of the profile tells how freely the channel may change from carrier to carrier
        double lo=1e9,hi=-1e9; for(int d=0;d<DN;d++) if(prof[d]>0){ double x=d+DL-bs; if(x<-6||x>cp+2) continue; lo=std::min(lo,x); hi=std::max(hi,x); } if(hi>=lo){ dctr=(lo+hi)/2; dhalf=std::max(6.0,std::min(24.0,(hi-lo)/2+0.5)); } } }
    double P=0; int np=0; for(int t=0;t<nd;t++) for(int c=PCLASS[t&3];c<nc;c+=12) if(!bad(c)){ P+=std::norm(pil(c,t)); np++; } P/=std::max(1,np);
    double N0=ns; { // noise from second differences of same-carrier pilots (robust to slow fading), blended with training estimate
      double s=0; int k=0; for(int t=0;t+8<nd;t++) for(int c=PCLASS[t&3];c<nc;c+=12) if(!bad(c)){ s+=std::norm(pil(c,t)-2.f*pil(c,t+4)+pil(c,t+8))/6; k++; } if(k) N0=std::min(2*s/k,(ns*nc+2*s/k*8)/(nc+8)); if(k&&ns<2*s/k) N0=0.5*(ns+std::min(2*s/k,3*ns)); }
    N0=std::max(N0,1e-5*P); double S=std::max(P-N0*0.5,0.05*N0);
    // Doppler spread: the value whose time filter best predicts each pilot from its neighbours
    double sigD=0.1; auto pickDoppler=[&]{ static const double CAND[]={0.03,0.08,0.16,0.3,0.55,0.9,1.4}; const int NB=4; double be=1e300;
      for(double sg:CAND){ double W1[2*NB+1][2*NB+1]; int n1=std::min(2*NB+1,nd/4); std::vector<double> A(n1*n1); auto r1=[&](int d){ double x=2*PI*sg*4*d*ps/(double)FS; return exp(-0.5*x*x); };
        for(int m=0;m<n1;m++){ for(int a=0;a<n1;a++) for(int b=0;b<n1;b++) A[a*n1+b]=a==m||b==m?(a==b?1.0:0.0):S*r1(a-b)+(a==b?N0*0.5:0); std::vector<double> B(n1); for(int a=0;a<n1;a++) B[a]=a==m?0:S*r1(a-m); cholSolve(A,n1,B,1); for(int a=0;a<n1;a++) W1[m][a]=B[a]; }
        double e=0; for(int cl=0;cl<4;cl++){ int c12=1+3*cl,ph=0; for(int k=0;k<4;k++) if(PCLASS[k]==c12) ph=k; int cnt=(nd-1-ph)/4+1; for(int c=c12;c<nc;c+=12) if(!bad(c)) for(int i=0;i<cnt;i++){ int lo=std::max(0,std::min(i-NB,cnt-n1)); cf z=pil(c,ph+4*i); for(int a=0;a<n1;a++) if(lo+a!=i) z-=(float)W1[i-lo][a]*pil(c,ph+4*(lo+a)); e+=std::norm(z); } }
        if(e<be*(be>1e299?1:0.999)){ be=e; sigD=sg; } } };
    std::vector<double> nCh(nc),kd(nc); std::vector<cf> Hp((size_t)nd*ng),H((size_t)nd*nc); std::vector<double> n2(nc); std::vector<cf> rot(nc); for(int c=0;c<nc;c++){ double a=-2*PI*(CAR0+c)*dctr/NFFT; rot[c]=cf((float)cos(a),(float)sin(a)); }
    auto R=[&](double dt){ return exp(-2*PI*PI*sigD*sigD*dt*dt*(ps/(double)FS)*(ps/(double)FS)); }; auto RF=[&](double dc){ double a=2*PI*dc*dhalf/NFFT; return a==0?1.0:sin(a)/a; };
    const int SP=L.bits==2?8:4; // pilots used on each side in time
    for(int pass=0;pass<2;pass++){ pickDoppler(); std::vector<double> mse((size_t)nd,0),selfw((size_t)nd*4,0); // the second pass uses the noise found by the first
      for(int cl=0;cl<4;cl++){ // cl = index into carrier groups c = 1+3*g ; group class by c%12
        int c12=1+3*cl; int ph=0; for(int k=0;k<4;k++) if(PCLASS[k]==c12) ph=k; double Wk[24]; double ek=0;
        for(int t=0;t<nd;t++){ int obsT[24]; int no=0; double nv[24]; int i0=(t-ph)>=0?(t-ph)/4:0,last=(nd-1-ph)/4; int lo=std::max(0,i0-SP),hi=std::min(last,i0+SP+1); bool edge=lo<=1; if(edge){ obsT[no]=-1000; nv[no++]=N0*0.5; }
          for(int i=lo;i<=hi;i++){ obsT[no]=ph+4*i; nv[no++]=N0*0.5; }
          bool mid=!edge&&i0-SP>=0&&i0+SP+1<=last; int key=mid?(t-ph)&3:-1; static thread_local double cW[4][24],cE[4]; static thread_local bool cH[4]; if(t==0) for(bool&b:cH) b=false;
          if(mid&&cH[key]){ std::copy(cW[key],cW[key]+no,Wk); ek=cE[key]; }
          else{ std::vector<double> A(no*no),B(no); auto tm=[&](int k){ return obsT[k]==-1000?-1.5:(double)obsT[k]; };
            for(int a=0;a<no;a++){ for(int b=0;b<no;b++) A[a*no+b]=S*R(tm(a)-tm(b))+(a==b?nv[a]:0); B[a]=S*R(tm(a)-t); } std::vector<double> W=B; cholSolve(A,no,W,1); ek=S; for(int a=0;a<no;a++){ ek-=W[a]*B[a]; Wk[a]=W[a]; }
            if(mid){ std::copy(Wk,Wk+no,cW[key]); cE[key]=ek; cH[key]=true; } }
          mse[t]+=ek/4; for(int a=0;a<no;a++) if(obsT[a]==t) selfw[t*4+cl]=Wk[a];
          for(int c=c12;c<nc;c+=12){ cf h(0,0); for(int a=0;a<no;a++) h+=(float)Wk[a]*(obsT[a]==-1000?ht[c]:pil(c,obsT[a])); Hp[(size_t)t*ng+(c-1)/3]=h; } } }
      // frequency interpolation (21 -> 63)
      double em=0; for(double m:mse) em+=m/nd; std::vector<double> A(ng*ng),B(ng*nc);
      for(int a=0;a<ng;a++){ for(int b=0;b<ng;b++) A[a*ng+b]=S*RF(3*(a-b))+(a==b?(badg[a]?100*S+gn[a]:em):0); for(int c=0;c<nc;c++) B[a*nc+c]=S*RF(1+3*a-c); } std::vector<double> W=B; cholSolve(A,ng,W,nc);
      for(int t=0;t<nd;t++){ cf tmp[NG]; for(int a=0;a<ng;a++) tmp[a]=Hp[(size_t)t*ng+a]*std::conj(rot[1+3*a]); for(int c=0;c<nc;c++){ cf h(0,0); for(int a=0;a<ng;a++) h+=(float)W[a*nc+c]*tmp[a]; H[(size_t)t*nc+c]=h*rot[c]; } }
      double ef=0; for(int c=0;c<nc;c++){ double e=S; for(int a=0;a<ng;a++) e-=W[a*nc+c]*B[a*nc+c]; ef+=std::max(e,0.0)/nc; }
      // residual noise per pilot carrier (captures QRM), smoothed
      std::vector<double> ncg(ng,0); std::vector<int> cnt(ng,0); double na=0; int nn=0;
      for(int t=0;t<nd;t++) for(int c=PCLASS[t&3];c<nc;c+=12){ int g=(c-1)/3; double w=selfw[t*4+(g&3)]*W[g*nc+c]; double r=std::norm(Y[(size_t)t*nc+c]-H[(size_t)t*nc+c]*pv[t*nc+c])/std::max(0.25,1-w); ncg[g]+=r; cnt[g]++; if(!badg[g]){ na+=r; nn++; } }
      na/=std::max(1,nn); for(int c=0;c<nc;c++){ int g=std::min(ng-1,std::max(0,(int)std::lrint((c-1)/3.0))); double s=0; int k=0; for(int j=std::max(0,g-1);j<=std::min(ng-1,g+1);j++){ s+=ncg[j]; k+=cnt[j]; } double prior=30; for(int j=std::max(0,g-1);j<=std::min(ng-1,g+1);j++) if(badg[j]) prior=0; n2[c]=(s+na*prior)/(k+prior)+ef*0.5; }
      if(pass||(na>0.8*N0&&na<1.25*N0)) break; N0=std::max(na,1e-5*P); S=std::max(P-N0*0.5,0.05*N0); }
    // part of the noise is the sender's own peak clipping: it follows the signal through the fades and is different at every level
    for(int c=0;c<nc;c++){ nCh[c]=std::max(n2[c]-S*pow(10,-F.sdr[v1Peer][h_.level]/10),0.1*n2[c]); kd[c]=(n2[c]-nCh[c])/S; }
    double nq=0; long nc3=0; for(int t=0;t<nd;t+=3) for(int c=0;c<nc;c++){ nq+=nCh[c]; nc3++; } f.snrDb=(float)(10*log10(S*nc3/nq)+F.snrOff);
    int re=0,hb=L.bits/2,M=1<<hb; float qn=qnorm(L.bits); double cap[NCAPMAX]={0}; float pj[NCAPMAX],dj[NCAPMAX]; for(int m=0;m<F.ncap;m++) pj[m]=peakMode?(float)pow(10,(F.pw[v1Peer][F.capref[m]]-F.pw[v1Peer][h_.level])/10):1.f,dj[m]=(float)pow(10,-F.sdr[v1Peer][F.capref[m]]/10); long nre=0; std::vector<float> lev(M); std::vector<int> gray(M); for(int v=0;v<M;v++){ lev[v]=(2*v-(M-1))*qn; gray[v]=v^(v>>1); }
    for(int t=0;t<nd;t++) for(int c=0;c<nc;c++){ if(isPilot(c,t)) continue; cf h=H[(size_t)t*nc+c]; float hh=std::norm(h)+1e-20f; cf z=Y[(size_t)t*nc+c]*std::conj(h)/hh; float gc=(float)(hh/nCh[c]),g=(float)(hh/(nCh[c]+kd[c]*hh));
      if((t*7+c)%5==0){ nre++; for(int m=0;m<F.ncap;m++){ // capped-capacity approximation per constellation
          float C=log2p(0.80f/(1/(gc*pj[m])+dj[m])),mx=(float)F.lv[F.capref[m]].bits; cap[m]+=1/std::pow(std::pow(1/std::max(C,1e-3f),6.f)+std::pow(1/mx,6.f),1/6.f); } if(f.constel.size()<1500) f.constel.push_back(z); }
      int s=re++%n; for(int ax=0;ax<2;ax++){ float y=ax?z.imag():z.real(); float d[32]; for(int v=0;v<M;v++){ float e=y-lev[v]; d[v]=-e*e*g; } for(int b=0;b<hb;b++){ float m1=-1e9f,m0=-1e9f; for(int v=0;v<M;v++) if((gray[v]>>(hb-1-b))&1) m1=std::max(m1,d[v]); else m0=std::max(m0,d[v]); q[s][pos[s]++]=std::max(-25.f,std::min(25.f,m1-m0)); } } }
    for(int m=0;m<F.ncap;m++) f.capacity[m]=(float)(cap[m]/std::max(1L,nre)); f.freqOff=(float)f0_;
  }
  const auto& pm=bitPerm(E); for(int s=0;s<n;s++){ std::vector<float> l(E); Xorshift32 r(0xC0DEu+s); for(int i=0;i<E;i++) l[pm[i]]=((r.next()>>11)&1)?-q[s][i]:q[s][i]; f.llr.push_back(std::move(l)); }
  if(onFrame) onFrame(f);
}
}}
