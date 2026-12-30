// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "ftx.h"
extern "C" {
#include "../third_party/ft8_lib/ft8/decode.h"
#include "../third_party/ft8_lib/ft8/encode.h"
#include "../third_party/ft8_lib/ft8/message.h"
#include "../third_party/ft8_lib/fft/kiss_fftr.h"
extern int ftx_max_time_offset;
}
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
namespace deca {
static std::mutex hm; static std::map<uint32_t,std::string> hashes;
static void saveHash(const char* c,uint32_t n22){ std::lock_guard<std::mutex> l(hm); if(hashes.size()>5000) hashes.clear(); hashes[n22]=c; }
static bool lookHash(ftx_callsign_hash_type_t t,uint32_t h,char* c){ std::lock_guard<std::mutex> l(hm); int sh=t==FTX_CALLSIGN_HASH_10_BITS?12:t==FTX_CALLSIGN_HASH_12_BITS?10:0; for(auto&x:hashes) if((x.first>>sh)==h){ strncpy(c,x.second.c_str(),11); c[11]=0; return true; } c[0]=0; return false; }
static ftx_callsign_hash_interface_t hif={lookHash,saveHash};
static int spsOf(FtxMode m){ return m==FtxMode::FT8?1920:m==FtxMode::FT4?576:288; }
double ftxSlot(FtxMode m){ return m==FtxMode::FT8?15.0:m==FtxMode::FT4?7.5:3.75; }
double ftxDecodeAt(FtxMode m){ return m==FtxMode::FT8?13.9:m==FtxMode::FT4?6.6:3.45; }
double ftxDuration(FtxMode m){ return m==FtxMode::FT8?12.64:105*spsOf(m)/12000.0; }
double ftxLate(FtxMode m){ return m==FtxMode::FT8?2.5:m==FtxMode::FT4?1.0:0.45; }
double ftxTxStart(){ return 0.5; }
static std::vector<double> gfskPhase(FtxMode m,const uint8_t* t,int n,int sps,double f0){
  const float bt=m==FtxMode::FT8?2.f:1.f,K=5.336446f; std::vector<float> pulse(3*sps); for(int i=0;i<3*sps;i++){ float x=i/(float)sps-1.5f; pulse[i]=(erff(K*bt*(x+0.5f))-erff(K*bt*(x-0.5f)))/2; }
  std::vector<double> d((n+2)*sps,2*M_PI*f0/12000.0); double pk=2*M_PI/sps;
  for(int i=0;i<n;i++) for(int j=0;j<3*sps;j++) d[j+i*sps]+=pk*t[i]*pulse[j];
  for(int j=0;j<2*sps;j++){ d[j]+=pk*pulse[j+sps]*t[0]; d[j+n*sps]+=pk*pulse[j]*t[n-1]; }
  std::vector<double> p(n*sps); double ph=0; for(int k=0;k<n*sps;k++){ p[k]=ph; ph=fmod(ph+d[k+sps],2*M_PI); } return p; }
// Remove a decoded signal from the audio: refine time/frequency, track its complex amplitude, subtract.
static void subtract(FtxMode m,std::vector<float>& a,const uint8_t* payload,double f,double t0){
  uint8_t t[128]; int n,sps; if(m==FtxMode::FT8){ ft8_encode(payload,t); n=FT8_NN; sps=1920; } else { ft4_encode(payload,t); n=FT4_NN; sps=spsOf(m); } auto ph=gfskPhase(m,t,n,sps,f); int N=(int)ph.size(); std::vector<std::complex<float>> r(N); for(int i=0;i<N;i++) r[i]=std::complex<float>((float)cos(ph[i]),(float)-sin(ph[i]));
  long s0=lrint(t0*12000); int seg=sps*2,sub=m==FtxMode::FT8?4:2; auto score=[&](long st,double df){ double sum=0; for(int k=0;k+seg<=N;k+=seg){ std::complex<double> c=0,w=std::polar(1.0,-2*M_PI*df*sub/12000),q=1; for(int i=0;i<seg;i+=sub){ long j=st+k+i; if(j>=0&&j<(long)a.size()) c+=q*std::complex<double>(r[k+i]*a[j]); q*=w; } sum+=std::norm(c); } return sum; };
  double tone=12000.0/sps,bd=0,b=-1; for(int i=-4;i<=4;i++){ double v=score(s0,i*tone/14); if(v>b){b=v;bd=i*tone/14;} } long bs=s0; b=-1; for(int i=-4;i<=4;i++){ long x=s0+i*sps/12; double v=score(x,bd); if(v>b){b=v;bs=x;} } double c0=bd; b=-1; for(int i=-3;i<=3;i++){ double v=score(bs,c0+i*tone/45); if(v>b){b=v;bd=c0+i*tone/45;} } long b1=bs; b=-1; for(int i=-3;i<=3;i++){ long x=b1+i*sps/40; double v=score(x,bd); if(v>b){b=v;bs=x;} }
  std::vector<std::complex<double>> cs(N+1); std::complex<double> acc=0,q=1,w=std::polar(1.0,-2*M_PI*bd/12000); std::vector<std::complex<float>> rr(N); for(int i=0;i<N;i++){ rr[i]=r[i]*std::complex<float>(q); q*=w; long j=bs+i; cs[i]=acc; if(j>=0&&j<(long)a.size()) acc+=std::complex<double>(rr[i]*a[j]); } cs[N]=acc;
  int H=sps*3/2; for(int i=0;i<N;i++){ long j=bs+i; if(j<0||j>=(long)a.size()) continue; int lo=std::max(0,i-H),hi=std::min(N,i+H); std::complex<double> c=(cs[hi]-cs[lo])*(2.0/(hi-lo)); a[j]-=(float)(c*std::conj(std::complex<double>(rr[i]))).real(); } }
bool ftxEncode(FtxMode m,const std::string& text,float f0,std::vector<float>& w,std::string* sent){
  ftx_message_t msg; ftx_message_init(&msg); if(text.empty()||text.size()>FTX_MAX_MESSAGE_LENGTH-1) return false;
  if(ftx_message_encode(&msg,&hif,text.c_str())!=FTX_MESSAGE_RC_OK) return false;
  if(text.find('<')==std::string::npos&&text.size()<=13){ // two ordinary words would be sent as two hashed "callsigns": use free text instead
    char b[FTX_MAX_MESSAGE_LENGTH+8]={0}; ftx_message_offsets_t o; if(ftx_message_decode(&msg,&hif,b,&o)==FTX_MESSAGE_RC_OK&&std::count(b,b+strlen(b),'<')>1){ ftx_message_init(&msg); if(ftx_message_encode_free(&msg,text.c_str())!=FTX_MESSAGE_RC_OK) return false; } }
  if(sent){ char b[FTX_MAX_MESSAGE_LENGTH+8]={0}; ftx_message_offsets_t o; if(ftx_message_decode(&msg,&hif,b,&o)==FTX_MESSAGE_RC_OK) *sent=b; }
  uint8_t t[128]; int n,sps; if(m==FtxMode::FT8){ ft8_encode(msg.payload,t); n=FT8_NN; sps=1920; } else { ft4_encode(msg.payload,t); n=FT4_NN; sps=spsOf(m); }
  auto ph=gfskPhase(m,t,n,sps,f0); w.resize(ph.size()); for(size_t k=0;k<ph.size();k++) w[k]=(float)sin(ph[k]);
  int r=m==FtxMode::FT8?sps/8:sps; for(int i=0;i<r;i++){ float e=(float)((1-cos(M_PI*i/r))/2); w[i]*=e; w[w.size()-1-i]*=e; }
  return true; }
static void ftxPass(FtxMode m,const std::vector<float>& a,std::vector<FtxDecode>& out,std::set<std::string>& seen,std::vector<std::array<uint8_t,10>>& pay){
  const int sps=spsOf(m), OT=m==FtxMode::FT8?2:4, OF=2; const float df=12000.f/sps; int nfft=sps*OF; int b0=(int)(200/df),b1=(int)(2900/df)+1,nb=b1-b0;
  int blocks=(int)(a.size()/sps); if(blocks<40) return; std::vector<uint8_t> mag((size_t)blocks*OT*OF*nb); std::vector<float> win(nfft),in(nfft); for(int i=0;i<nfft;i++){ float x=sinf((float)M_PI*i/nfft); win[i]=x*x*2.f/nfft; }
  kiss_fftr_cfg cfg=kiss_fftr_alloc(nfft,0,0,0); std::vector<kiss_fft_cpx> X(nfft/2+1); size_t o=0; long hop=sps/OT;
  for(int b=0;b<blocks;b++) for(int ts=0;ts<OT;ts++){ long end=(long)b*sps+(ts+1)*hop+sps/2-0; // frame is centred on the symbol that starts at b*sps+ts*hop
      long st=(long)b*sps+ts*hop+sps/2-nfft/2; (void)end; for(int i=0;i<nfft;i++){ long j=st+i; in[i]=(j>=0&&j<(long)a.size())?a[j]*win[i]:0.f; } kiss_fftr(cfg,in.data(),X.data());
      for(int fs=0;fs<OF;fs++) for(int k=b0;k<b1;k++){ auto&z=X[k*OF+fs]; float db=10*log10f(1e-12f+z.r*z.r+z.i*z.i); int s=(int)(2*db+240); mag[o++]=(uint8_t)std::max(0,std::min(255,s)); } }
  kiss_fftr_free(cfg);
  ftx_waterfall_t wf; wf.max_blocks=wf.num_blocks=blocks; wf.num_bins=nb; wf.time_osr=OT; wf.freq_osr=OF; wf.mag=mag.data(); wf.block_stride=OT*OF*nb; wf.protocol=m==FtxMode::FT8?FTX_PROTOCOL_FT8:FTX_PROTOCOL_FT4;
  static std::mutex dm; std::lock_guard<std::mutex> l(dm); ftx_max_time_offset=m==FtxMode::FT8?20:m==FtxMode::FT4?31:62; const int NC=m==FtxMode::FT8?200:160; std::vector<ftx_candidate_t> c(NC); int n=ftx_find_candidates(&wf,NC,c.data(),m==FtxMode::FT8?10:8);
  for(int i=0;i<n;i++){ ftx_message_t msg; ftx_decode_status_t st; if(!ftx_decode_candidate(&wf,&c[i],25,&msg,&st)) continue; char t[FTX_MAX_MESSAGE_LENGTH+8]={0}; ftx_message_offsets_t of; if(ftx_message_decode(&msg,&hif,t,&of)!=FTX_MESSAGE_RC_OK) continue; std::string s=t; while(!s.empty()&&s.back()==' ') s.pop_back(); if(s.empty()||!seen.insert(s).second) continue;
    // SNR in 2500 Hz: mean power of the strongest tone against the median of the surrounding bins
    int T=m==FtxMode::FT8?8:4,N=m==FtxMode::FT8?79:105; double sg=0; int k=0; std::vector<uint8_t> nz; for(int sy=0;sy<N;sy++){ int b=c[i].time_offset+sy; if(b<0||b>=blocks) continue; const uint8_t* p=&mag[(((size_t)b*OT+c[i].time_sub)*OF+c[i].freq_sub)*nb+c[i].freq_offset]; int mx=0; for(int q=0;q<T;q++) mx=std::max(mx,(int)p[q]); sg+=pow(10,(mx*0.5-120)/10); k++; }
    for(int b=0;b<blocks;b+=3){ const uint8_t* p=&mag[(((size_t)b*OT)*OF)*nb]; for(int q=std::max(0,(int)c[i].freq_offset-40);q<std::min(nb,(int)c[i].freq_offset+40);q++) nz.push_back(p[q]); } std::nth_element(nz.begin(),nz.begin()+nz.size()/2,nz.end()); double n0=pow(10,(nz[nz.size()/2]*0.5-120)/10)/0.69; sg/=std::max(1,k); double r=std::max(sg/n0-(m==FtxMode::FT8?1.7:1.5),0.05); float snr=(float)(10*log10(r)+10*log10(df*1.5/2500));
    FtxDecode d; d.text=s; d.freq=(b0+c[i].freq_offset+c[i].freq_sub/(float)OF)*df; d.dt=(c[i].time_offset+c[i].time_sub/(float)OT)*sps/12000.f-0.5f; d.snr=std::max(-28.f,std::min(40.f,snr)); out.push_back(d); std::array<uint8_t,10> pp; std::copy(msg.payload,msg.payload+10,pp.begin()); pay.push_back(pp); } }
std::vector<FtxDecode> ftxDecode(FtxMode m,const std::vector<float>& in){
  std::vector<FtxDecode> out; std::set<std::string> seen; std::vector<std::array<uint8_t,10>> pay; std::vector<float> a=in; size_t done=0; auto t0=std::chrono::steady_clock::now(); const double budget=m==FtxMode::FT8?1.0:m==FtxMode::FT4?0.5:0.3; // slow CPUs: stop refining in time to answer
  auto late=[&]{ return std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()>budget; };
  for(int p=0;p<3;p++){ ftxPass(m,a,out,seen,pay); if(out.size()==done||p==2||late()) break; for(;done<out.size()&&!late();done++) subtract(m,a,pay[done].data(),out[done].freq,out[done].dt+0.5); }
  std::sort(out.begin(),out.end(),[](const FtxDecode&x,const FtxDecode&y){return x.freq<y.freq;}); return out; }
// ------------------------------------------------------------------ sequencer
static std::vector<std::string> split(const std::string& s){ std::istringstream i(s); std::vector<std::string> v; std::string w; while(i>>w) v.push_back(w); return v; }
static bool isGrid(const std::string& g){ return g.size()==4&&g[0]>='A'&&g[0]<='R'&&g[1]>='A'&&g[1]<='R'&&isdigit((unsigned char)g[2])&&isdigit((unsigned char)g[3])&&g!="RR73"; }
static bool isRpt(const std::string& r){ return r.size()==3&&(r[0]=='+'||r[0]=='-')&&isdigit((unsigned char)r[1])&&isdigit((unsigned char)r[2]); }
static std::string bare(std::string c){ if(c.size()>2&&c[0]=='<') c=c.substr(1,c.size()-2); return c; }
bool ftxIsCq(const std::string& l,std::string* call,std::string* grid){ auto w=split(l); if(w.size()<2||w[0]!="CQ") return false; size_t i=1; if(w.size()>=4||(w.size()==3&&!isGrid(w[2]))) i=w.size()==3?2:w.size()-2; if(i>=w.size()) return false; if(call)*call=bare(w[i]); if(grid)*grid=i+1<w.size()&&isGrid(w[i+1])?w[i+1]:""; return true; }
std::string FtxQso::message(int n) const { char r[8]; snprintf(r,sizeof r,"%+03d",std::max(-30,std::min(49,rptSent))); std::string p=dx+" "+my+" ";
  switch(n){ case 1:return p+grid4; case 2:return p+r; case 3:return p+"R"+r; case 4:return p+"RR73"; case 5:return p+"73"; case 6:return "CQ "+my+" "+grid4; } return ""; }
void FtxQso::answer(const std::string& l,int snr){ std::string c,g; done=false; rptRcvd.clear(); rptSent=snr; cqWait=false; if(ftxIsCq(l,&c,&g)){ dx=c; dxGrid=g; step=1; return; } auto w=split(l); if(w.size()<2) return; dx=bare(w[1]); dxGrid=""; std::string x=w.size()>2?w[2]:""; if(bare(w[0])!=my){ step=1; return; }
  if(isGrid(x)){ dxGrid=x; step=2; } else if(isRpt(x)){ rptRcvd=x; step=3; } else if(x.size()==4&&x[0]=='R'&&isRpt(x.substr(1))){ rptRcvd=x.substr(1); step=4; } else if(x=="RR73"||x=="RRR"){ step=5; } else if(x=="73"){ step=5; } else step=2; }
bool FtxQso::onDecode(const std::string& l,int snr){ if(!step) return false; auto w=split(l); if(w.size()<2||bare(w[0])!=my) return false; std::string from=bare(w[1]);
  if(cqWait){ if(w.size()>2&&w[2]=="73") return false; answer(l,snr); return true; } if(from!=dx) return false; int old=step; int keep=rptSent; std::string rr=rptRcvd,gg=dxGrid; std::string x=w.size()>2?w[2]:""; if(x=="73"){ step=0; done=true; return true; }
  answer(l,keep); rptSent=keep; if(rptRcvd.empty()) rptRcvd=rr; if(dxGrid.empty()) dxGrid=gg; if(step<old&&old<=5){ step=old; } return step!=old; }
void FtxQso::onSent(){ if(step==5){ step=0; done=true; } else if(step==4){ done=true; step=0; } }
}
