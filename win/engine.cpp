// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "app.h"
#include "../third_party/ft8_lib/fft/kiss_fftr.h"
#include <algorithm>
#include <cmath>
#include <cstring>
using namespace deca;
static const int BLK=960, NBUF=100; // 20 ms at 48 kHz, 2 s of slack for slow decodes
void Engine::kBlocks(){ const auto& s=link->stats; kBlk[0]=s.blkTx; kBlk[1]=s.blkRep; kBlk[2]=s.blkRx; kBlk[3]=s.blkBad; }
Engine::Engine(HWND w,Rig& r):hwnd_(w),rig_(r){ link.reset(new stork::Link("",GetTickCount()^GetCurrentProcessId())); link->onFlow=[this](bool tx,double ago,size_t bytes){ PostMessageW(hwnd_,WMU_FLOW,0,(LPARAM)new Flow{tx,ago,bytes*8.0,-99,tx?link->stats.txLevel:link->stats.rxLevel}); };
  fir_.resize(97); double s=0; for(int i=0;i<97;i++){ double m=i-48,wd=0.42-0.5*cos(2*M_PI*i/96)+0.08*cos(4*M_PI*i/96),v=(m==0?1:sin(M_PI*m*0.2)/(M_PI*m*0.2))*wd; fir_[i]=(float)v; s+=v; } for(auto&f:fir_) f=(float)(f/s); // 4.8 kHz low-pass
  firW_.resize(97); s=0; for(int i=0;i<97;i++){ double m=i-48,wd=0.42-0.5*cos(2*M_PI*i/96)+0.08*cos(4*M_PI*i/96),v=(m==0?1:sin(M_PI*m/3)/(M_PI*m/3))*wd; firW_[i]=(float)v; s+=v; } for(auto&f:firW_) f=(float)(f/s); // 8 kHz low-pass, Stork FM wide
  ring_.assign(12000*40,0.f); wbuf_.reset(new WsprBuffer);
  auto L=link.get(); storkClock();
  L->onLog=[this](const std::string& m){ PostMessageW(hwnd_,WMU_LOG,0,(LPARAM)new std::string(m)); };
  L->onState=[this](stork::Link::State s){ kBlocks(); PostMessageW(hwnd_,WMU_KSTATE,s,(LPARAM)new std::string(link->peer())); };
  L->onText=[this](const std::string& f,const std::string& t,bool b){ PostMessageW(hwnd_,WMU_KTEXT,b,(LPARAM)new std::pair<std::string,std::string>(f,t)); };
  L->onFile=[this](const std::string& n,const std::vector<uint8_t>& d){ PostMessageW(hwnd_,WMU_KFILE,0,(LPARAM)new std::pair<std::string,std::vector<uint8_t>>(n,d)); };
  L->onRxProgress=[this](const std::string& w,size_t d,size_t t){ if(w=="file") PostMessageW(hwnd_,WMU_KPROG,(WPARAM)d,(LPARAM)t); };
  L->onConstellation=[this](const std::vector<stork::cf>& c){ PostMessageW(hwnd_,WMU_CONST,0,(LPARAM)new std::vector<stork::cf>(c)); }; }
// Stork FM wide is the signal of Stork at twice the speed: 24 000 samples a second, all times of the link count double
void Engine::storkClock(){ const double k=wideNow()?2:1; const bool fm=mode_==Mode::STORKFM; const stork::Form& F=fm?stork::FM:stork::HF; if(&link->form()!=&F) link->setForm(F); link->maxLevel=fm?stork::NLEVELS-1:c_.storkMaxLevel; link->clock=k; link->turnDelay=0.12*k; link->ackExtra=(fm?2.0:1.6)*k;
  // the tables of the fast levels take seconds on an old PC: make them before they are needed
  static bool made[2]={false,false}; if(stork()&&!made[fm]){ made[fm]=true; std::thread([&F]{ SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL); stork::prepare(F); }).detach(); } }
Engine::~Engine(){ stop(); }
bool Engine::start(const Config& c,std::string& err){ stop(); inId=outId=(unsigned)-2; c_=c; txLevel_=c.txLevel; cwWpm_=c.cwWpm; wide_=c.fmWide; storkClock(); link->setCall(c.call);
  auto idx=[](const std::vector<std::wstring>& v,const std::wstring& n)->UINT{ for(size_t i=0;i<v.size();i++) if(v[i]==n) return (UINT)i; return n.empty()?WAVE_MAPPER:(UINT)-2; };
  UINT i=idx(audioInputs(),c.inDev),o=idx(audioOutputs(),c.outDev); if(i==(UINT)-2){ err="Sound input \""+U(c.inDev)+"\" is not present."; return false; } if(o==(UINT)-2){ err="Sound output \""+U(c.outDev)+"\" is not present."; return false; } inId=i; outId=o;
  WAVEFORMATEX f={}; f.wFormatTag=WAVE_FORMAT_PCM; f.nChannels=1; f.nSamplesPerSec=48000; f.wBitsPerSample=16; f.nBlockAlign=2; f.nAvgBytesPerSec=96000; ev_=CreateEventW(0,0,0,0);
  MMRESULT m=waveInOpen(&in_,i,&f,(DWORD_PTR)ev_,0,CALLBACK_EVENT); if(m){ in_=0; err="Cannot open the sound input (code "+std::to_string(m)+")."; stop(); return false; }
  m=waveOutOpen(&out_,o,&f,0,0,CALLBACK_NULL); if(m){ out_=0; err="Cannot open the sound output (code "+std::to_string(m)+")."; stop(); return false; }
  for(int k=0;k<TXQ;k++){ txd_[k].assign(TXN,0); txh_[k]=WAVEHDR{}; txh_[k].lpData=(LPSTR)txd_[k].data(); txh_[k].dwBufferLength=TXN*2; waveOutPrepareHeader(out_,&txh_[k],sizeof(WAVEHDR)); txw_[k]=false; }
  ih_.assign(NBUF,WAVEHDR{}); ib_.assign(NBUF,std::vector<int16_t>(BLK)); for(int k=0;k<NBUF;k++){ ih_[k].lpData=(LPSTR)ib_[k].data(); ih_[k].dwBufferLength=BLK*2; waveInPrepareHeader(in_,&ih_[k],sizeof(WAVEHDR)); waveInAddBuffer(in_,&ih_[k],sizeof(WAVEHDR)); }
  fst_.assign(fir_.size(),0.f); inPos_=0; run_=true; oKind_=c.oliviaKind; olivia_.set(oKind_,af_,!markHigh_); wFrom_=utcSeconds(); wDec_=wPlan_=wTx_=-1; for(auto&d:jDec_) d=-1; jev_=CreateEventW(0,0,0,0);
  jth_=std::thread([this]{ while(run_){ JobS j; bool have=false; { std::lock_guard<std::mutex> l(jm_); if(!jobs_.empty()){ j=std::move(jobs_.front()); jobs_.pop_front(); have=true; } } if(!have){ WaitForSingleObject(jev_,500); continue; } auto* b=new Js8Batch{j.speed,j.slot,js8Decode(j.speed,j.a)}; if(!PostMessageW(hwnd_,WMU_JS8,0,(LPARAM)b)) delete b; } });
  th_=std::thread([this]{ SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_ABOVE_NORMAL); loop(); }); waveInStart(in_); return true; }
void Engine::stop(){ run_=false; if(ev_) SetEvent(ev_); if(th_.joinable()) th_.join(); if(dec_.joinable()) dec_.join(); if(in_){ waveInReset(in_); for(auto&h:ih_) waveInUnprepareHeader(in_,&h,sizeof h); waveInClose(in_); in_=0; } if(out_){ waveOutReset(out_); for(auto&h:txh_) if(h.dwFlags&WHDR_PREPARED) waveOutUnprepareHeader(out_,&h,sizeof h); waveOutClose(out_); out_=0; } for(int k=0;k<TXQ;k++){ txh_[k]=WAVEHDR{}; txw_[k]=false; } txActive_=false; tuning=false; txEnd_=nullptr; if(transmitting){ transmitting=false; PostMessageW(hwnd_,WMU_TX,0,0); } rig_.ptt(false); if(ev_){ CloseHandle(ev_); ev_=0; } if(jth_.joinable()){ SetEvent(jev_); jth_.join(); } if(jev_){ CloseHandle(jev_); jev_=0; } wBeacon_=WsprBeacon(); wsprNext=-1; { std::lock_guard<std::mutex> l(jm_); jobs_.clear(); } js8Clear(); }
void Engine::post(std::function<void()> f){ if(!run_) return; { std::lock_guard<std::mutex> l(pm_); pq_.push_back(std::move(f)); } SetEvent(ev_); }
void Engine::setMode(Mode m){ post([this,m]{ if(mode_==m) return; if(stork()) link->abort(); else txEnd_=nullptr; if(txActive_) finishTx(); link->cancelTx(); js8Clear(); wBeacon_=WsprBeacon(); wsprNext=-1; wPlan_=-1; pre_=std::vector<int16_t>(); if(m==Mode::WSPR){ wbuf_.reset(new WsprBuffer); wFrom_=utcSeconds(); } mode_=m; storkClock(); spec_.clear(); olivia_.set(oKind_,af_,!markHigh_); psk_.setFreq(af_); cw_.setFreq(af_); rtty_.setFreq(af_); rxFreq=af_; rxQ=0; cwSpeed=0; snrMode(); }); }
void Engine::snrMode(){ snr=-99; snr_.set(mode_==Mode::RTTY?SnrMeter::RTTY:mode_==Mode::OLIVIA?SnrMeter::OLIVIA:mode_==Mode::CW?SnrMeter::CW:SnrMeter::PSK,oliviaKind(oKind_).width); }
void Engine::snrAdd(const float* x,int n,double f,bool key){ snr_.add(x,n,f,key); Snr s=snr_.get(); snrSure=s.sure; snr=s.ok?(float)s.db:-99.f; }
void Engine::setAudioFreq(int hz){ post([this,hz]{ af_=hz; olivia_.setFreq(hz); psk_.setFreq(hz); cw_.setFreq(hz); rtty_.setFreq(hz); rxFreq=hz; }); }
void Engine::haltTx(){ ftxSet("",0); post([this]{ js8Clear(); wBeacon_.on=wBeacon_.once=false; if(wsprNext==1) wsprNext=0; if(stork()) link->abort(); else txEnd_=nullptr; if(txActive_) finishTx(); }); }
void Engine::tune(bool on){ post([this,on]{ if(!on){ if(txActive_) finishTx(); return; } if(txActive_||(stork()&&link->state()!=stork::Link::IDLE)) return; std::vector<float> w(12000*10); for(size_t i=0;i<w.size();i++) w[i]=(float)sin(2*M_PI*af_*i/12000.0); tuning=true; startTx(w,nullptr); if(!txActive_) tuning=false; }); }
void Engine::textSend(const std::string& t){ post([this,t]{ if(txActive_) return; std::vector<size_t> at; auto w=mode_==Mode::CW?cwEncode(t,cw_.freq(),cwWpm_,&at):mode_==Mode::RTTY?rttyEncode(t,rtty_.freq(),markHigh_,&at):mode_==Mode::OLIVIA?oliviaEncode(t,olivia_.freq(),oKind_,!markHigh_,&at):psk31Encode(t,psk_.freq(),&at); if(w.empty()) return; if(w.size()<12000u*300){ startTx(w,nullptr); if(txActive_) PostMessageW(hwnd_,WMU_TXTEXT,0,(LPARAM)new TxText{t,at}); } else PostMessageW(hwnd_,WMU_LOG,1,(LPARAM)new std::string("Not sent: this text would take more than 5 minutes. Send it in parts.")); }); }
void Engine::setAfc(bool on){ post([this,on]{ psk_.afc=cw_.afc=rtty_.afc=olivia_.afc=on; }); }
// The transmission goes out in pieces of 50 ms, up to 0.5 s ahead: far enough that a busy PC leaves no gap, near enough that the TX level slider acts at once.
bool Engine::feedTx(){ while(txPos_<txb_.size()){ WAVEHDR& h=txh_[txn_]; if(txw_[txn_]&&!(h.dwFlags&WHDR_DONE)) break;
    size_t n=std::min<size_t>(TXN,txb_.size()-txPos_); float to=txLevel_/100.f,from=txGain_; for(size_t i=0;i<n;i++) txd_[txn_][i]=(int16_t)lrintf(txb_[txPos_+i]*(from+(to-from)*(float)(i+1)/n)); txGain_=to; // ramp: no click
    h.dwBufferLength=(DWORD)(n*2); h.dwFlags&=~WHDR_DONE; if(waveOutWrite(out_,&h,sizeof h)) return false; txw_[txn_]=true; txPos_+=n; txn_=(txn_+1)%TXQ; } return true; }
void Engine::where(){ MMTIME m={}; m.wType=TIME_SAMPLES; double n=-1; if(waveOutGetPosition(out_,&m,sizeof m)==MMSYSERR_NOERROR){ if(m.wType==TIME_SAMPLES) n=m.u.sample; else if(m.wType==TIME_BYTES) n=m.u.cb/2; else if(m.wType==TIME_MS) n=m.u.ms*48.0; }
  if(n<0){ n=(double)txPos_; for(int i=0;i<TXQ;i++) if(txw_[i]&&!(txh_[i].dwFlags&WHDR_DONE)) n-=txh_[i].dwBufferLength/2; } n-=leadMs()*48.0; txAt=n<0?-1:(int)(n/4); }
bool Engine::txPlayed() const { return txPos_>=txb_.size()&&(txh_[(txn_+TXQ-1)%TXQ].dwFlags&WHDR_DONE); }
// 12 -> 48 kHz with the same FIR, lead-in silence
std::vector<int16_t> Engine::rise(const std::vector<float>& w,size_t skip) const { const int u=wideNow()&&!tuning?2:4; const std::vector<float>& h=u==2?firW_:fir_; size_t lead=(size_t)leadMs()*48,n=w.size()-std::min(skip,w.size()); std::vector<int16_t> o(lead+n*u+96,0); const float g=30000.f*u; int T=(int)h.size();
  for(size_t k=0;k<n*u+96;k++){ double a=0; for(int j=(int)(k%u);j<T;j+=u){ long long q=((long long)k-j)/u; if((long long)k>=j&&q<(long long)n) a+=h[j]*w[skip+(size_t)q]; } a*=g; o[lead+k]=(int16_t)std::max(-32000.0,std::min(32000.0,a)); } return o; }
// PTT on and go. An empty w: the sound prepared in pre_
void Engine::startTx(const std::vector<float>& w,std::function<void()> done,size_t skip){
  std::string why; if(txActive_||!out_){ if(done&&stork()) done(); return; }
  if(!rig_.pttReady(&why)||!rig_.ptt(true)){ PostMessageW(hwnd_,WMU_LOG,1,(LPARAM)new std::string("Not transmitting: "+(why.empty()?std::string("PTT failed"):why))); if(done&&stork()){ done(); link->abort(); link->cancelTx(); } ftxSet("",0); js8Clear(); return; }
  if(w.empty()&&!pre_.empty()){ txb_.swap(pre_); pre_=std::vector<int16_t>(); if(skip) txb_.erase(txb_.begin(),txb_.begin()+std::min(txb_.size(),skip*4)); } else txb_=rise(w,skip);
  for(bool&b:txw_) b=false; txn_=0; txPos_=0; txGain_=txLevel_/100.f;
  if(!feedTx()){ waveOutReset(out_); rig_.ptt(false); PostMessageW(hwnd_,WMU_LOG,1,(LPARAM)new std::string("Not transmitting: the sound output failed.")); if(done&&stork()) done(); return; }
  txEnd_=done; txAt=-1; txActive_=true; transmitting=true; txStart_=GetTickCount(); PostMessageW(hwnd_,WMU_TX,1,0); }
void Engine::finishTx(){ snr_.reset(); snr=-99; waveOutReset(out_); Sleep(20); rig_.ptt(false); txActive_=false; transmitting=false; tuning=false; auto d=txEnd_; txEnd_=nullptr; PostMessageW(hwnd_,WMU_TX,0,0); if(d) d(); }
void Engine::loop(){ timeBeginPeriod(1);
  while(run_){ WaitForSingleObject(ev_,10);
    for(;;){ std::function<void()> f; { std::lock_guard<std::mutex> l(pm_); if(pq_.empty()) break; f=std::move(pq_.front()); pq_.pop_front(); } f(); }
    for(int guard=0;guard<NBUF&&run_&&(ih_[inPos_].dwFlags&WHDR_DONE);guard++){ WAVEHDR& h=ih_[inPos_]; block((const int16_t*)h.lpData,(int)h.dwBytesRecorded/2); h.dwFlags&=~WHDR_DONE; waveInAddBuffer(in_,&h,sizeof h); inPos_=(inPos_+1)%NBUF; if(txActive_&&(!feedTx()||txPlayed())) break; }
    if(txActive_) where();
    if(txActive_&&!feedTx()){ PostMessageW(hwnd_,WMU_LOG,1,(LPARAM)new std::string("Transmission stopped: the sound output failed.")); if(stork()) link->abort(); ftxSet("",0); js8Clear(); finishTx(); }
    if(txActive_&&(txPlayed()||(GetTickCount()-txStart_)/1000.0>txb_.size()/48000.0+3)){ Sleep(40); finishTx(); } // the second test is a PTT watchdog
    if(!txActive_){ if(stork()){ std::vector<float> w; if(link->pollTx(w)) startTx(w,[this]{ link->txDone(); }); } }
    if(modeFtx((int)mode_)) pollFtx(); if(mode_==Mode::JS8) pollJs8(); if(mode_==Mode::WSPR) pollWspr(); }
  if(txActive_) finishTx(); timeEndPeriod(1); }
void Engine::block(const int16_t* d,int n){ float o[BLK/4+4]; int k=0; int T=(int)fir_.size(); static thread_local std::vector<float> t; t.assign(fst_.end()-(T-1),fst_.end()); for(int i=0;i<n;i++) t.push_back(d[i]/32768.f);
  for(int i=0;i+4<=n+3&&i<n;i+=4){ float a=0; const float* p=&t[(size_t)i]; for(int j=0;j<T;j++) a+=p[j]*fir_[j]; o[k++]=a; } fst_.assign(t.end()-T,t.end());
  double e=0; for(int i=0;i<k;i++){ e+=o[i]*o[i]; ring_[rp_]=o[i]; rp_=(rp_+1)%ring_.size(); } float db=(float)(10*log10(e/std::max(1,k)+1e-10)); rxLevelDb=rxLevelDb*0.8f+db*0.2f; static thread_local std::vector<float> ow; if(wideNow()){ ow.clear(); for(int i=0;i<n;i+=2){ float a=0; const float* p=&t[(size_t)i]; for(int j=0;j<T;j++) a+=p[j]*firW_[j]; ow.push_back(a); } spectrum(ow.data(),(int)ow.size()); } else spectrum(o,k);
  if(mode_==Mode::PSK31&&!txActive_){ std::string s=psk_.process(o,k); rxFreq=psk_.freq(); rxQ=psk_.quality(); snrAdd(o,k,rxFreq); if(!s.empty()) PostMessageW(hwnd_,WMU_PSKTEXT,0,(LPARAM)new std::string(s)); }
  if(mode_==Mode::RTTY&&!txActive_){ std::string s=rtty_.process(o,k); rxFreq=rtty_.freq(); rxQ=rtty_.quality(); snrAdd(o,k,rxFreq); if(!s.empty()) PostMessageW(hwnd_,WMU_PSKTEXT,0,(LPARAM)new std::string(s)); }
  if(mode_==Mode::OLIVIA&&!txActive_){ std::string s=olivia_.process(o,k); rxFreq=olivia_.freq(); rxQ=olivia_.quality(); snrAdd(o,k,rxFreq); if(!s.empty()) PostMessageW(hwnd_,WMU_PSKTEXT,0,(LPARAM)new std::string(s)); }
  if(mode_==Mode::WSPR){ if(txActive_) std::fill(o,o+k,0.f); wbuf_->add(o,k); }
  if(mode_==Mode::CW&&!txActive_){ std::string s=cw_.process(o,k); rxFreq=cw_.freq(); rxQ=cw_.quality(); cwSpeed=cw_.wpm(); snrAdd(o,k,rxFreq,cw_.on()); if(!s.empty()) PostMessageW(hwnd_,WMU_PSKTEXT,0,(LPARAM)new std::string(s)); }
  if(stork()){ if(wideNow()){ for(float&x:ow) x*=8; link->rx(ow.data(),(int)ow.size(),txActive_); } else { for(int i=0;i<k;i++) o[i]*=8; link->rx(o,k,txActive_); } ktx=(int)(link->stats.bytesAcked); krx=(int)link->stats.bytesRcvd; kBlocks(); kRxBusy=link->receiving(); auto& st=link->stats; if(st.framesRx!=kFrames_){ kFrames_=st.framesRx; if(st.snr25>-90) PostMessageW(hwnd_,WMU_FLOW,0,(LPARAM)new Flow{false,0,0,st.snr25,st.rxLevel}); } } }
void Engine::pollFtx(){ FtxMode m=ftxOf((int)mode_); double T=ftxSlot(m),t=utcSeconds(),day=fmod(t,86400.0); int slot=(int)(day/T); double in=day-slot*T;
  if(in>=ftxDecodeAt(m)&&decSlot_!=slot){ decSlot_=slot; size_t n=(size_t)(in*12000); bool own=transmitting||txSlot_==slot; if(!own&&!decBusy_&&n<=ring_.size()){ auto a=std::make_shared<std::vector<float>>(n); for(size_t i=0;i<n;i++) (*a)[i]=ring_[(rp_+ring_.size()-n+i)%ring_.size()]; if(dec_.joinable()) dec_.join(); decBusy_=true; int sec=(int)(slot*T); int md=(int)mode_; char u[16]; wsprintfA(u,"%02d%02d%02d",sec/3600,sec/60%60,sec%60); std::string us=u;
      dec_=std::thread([this,a,m,us,slot,md]{ DWORD t0=GetTickCount(); auto* b=new FtxBatch{md,slot,us,ftxDecode(m,*a)}; b->took=(int)(GetTickCount()-t0); decBusy_=false; PostMessageW(hwnd_,WMU_FTX,0,(LPARAM)b); }); } }
  if(txActive_||txSlot_==slot) return; double lead=ftxTxStart()-c_.txDelayMs/1000.0-0.03, late=ftxLate(m); if(in<lead||in>ftxTxStart()+late) return;
  std::string msg; int par; { std::lock_guard<std::mutex> l(fm_); msg=ftxMsg_; par=ftxPar_; } if(msg.empty()||(slot&1)!=par) return; std::vector<float> w; std::string sent; txSlot_=slot; if(!ftxEncode(m,msg,(float)af_,w,&sent)){ PostMessageW(hwnd_,WMU_LOG,1,(LPARAM)new std::string("This message cannot be sent in this mode: "+msg)); return; }
  size_t skip=in>ftxTxStart()?(size_t)((in-ftxTxStart())*12000):0; startTx(w,[this,sent]{ PostMessageW(hwnd_,WMU_QSO,0,(LPARAM)new std::string(sent)); },skip); }
void Engine::wsprSet(const std::vector<std::string>& m,int pct,bool on,bool once){ post([this,m,pct,on,once]{ if(wMsg_!=m){ wMsg_=m; wTurn_=0; } wBeacon_.pct=pct; wBeacon_.on=on&&!m.empty(); if(once&&!m.empty()) wBeacon_.once=true; if(!on&&!once) wBeacon_.once=false; if(!wBeacon_.on&&!wBeacon_.once&&wsprNext==1) wsprNext=0; if(wBeacon_.once) wPlan_=-1; }); }
// Slots of two minutes. The next one is planned 12 s before it begins, and the sound for it is made then: on an old PC that takes a moment, and the start must be exact.
void Engine::pollWspr(){ const double T=WSPR_PERIOD,t=utcSeconds(); const long long n=(long long)floor(t/T); const double in=t-n*T;
  if(in>=114&&wDec_!=n){ wDec_=n; if(wTx_!=n&&wFrom_<n*T+3&&!decBusy_){ if(dec_.joinable()) dec_.join(); decBusy_=true; auto a=std::make_shared<std::vector<std::complex<float>>>(wbuf_->last(in)); int sec=(int)((n%720)*120); char u[16]; wsprintfA(u,"%02d%02d",sec/3600,sec/60%60); std::string us=u; const double at=n*T; dec_=std::thread([this,a,us,at]{ DWORD t0=GetTickCount(); auto* b=new WsprBatch{at,us,wsprDecode(std::move(*a),wHash_)}; b->took=(int)(GetTickCount()-t0); decBusy_=false; if(!PostMessageW(hwnd_,WMU_WSPR,0,(LPARAM)b)) delete b; }); } }
  if(txActive_) return; auto make=[&]{ const std::string& m=wMsg_[wTurn_%wMsg_.size()]; if(pre_.empty()||preMsg_!=m||preAf_!=af_){ pre_=rise(wsprWave(m,af_),0); preMsg_=m; preAf_=af_; } };
  if(in>=T-12&&wPlan_!=n+1){ wPlan_=n+1; bool tx=wBeacon_.decide((GetTickCount()*2654435761u>>8)/16777216.0)&&!wMsg_.empty(); wsprNext=tx?1:0; if(tx) make(); return; }
  const double lead=WSPR_START-c_.txDelayMs/1000.0-0.03; if(in>=60&&in<T-12) wsprNext=-1; if(wsprNext!=1||wPlan_!=n||wTx_==n) return; if(in<lead) return; if(in>WSPR_START+2||wMsg_.empty()){ wsprNext=0; return; } make(); /* again only if the frequency was changed */ const double now=utcSeconds()-n*T; wTx_=n; wsprNext=-1; std::string m=preMsg_; wTurn_++; startTx({},[this,m]{ PostMessageW(hwnd_,WMU_WSPRTX,0,(LPARAM)new std::string(m)); },now>WSPR_START?(size_t)((now-WSPR_START)*12000):0); pre_=std::vector<int16_t>(); }
void Engine::js8Send(const std::vector<Js8Frame>& f,int sp){ js8Left=(int)f.size(); post([this,f,sp]{ jq_.assign(f.begin(),f.end()); jSpeed_=sp; js8Left=(int)jq_.size(); }); }
void Engine::pollJs8(){ double t=utcSeconds(); if(txActive_) jTxEnd_=t; for(int s=0;s<JS8_SPEEDS;s++){ const Js8Speed& k=js8Speed(s); long long n=(long long)floor(t/k.period); double t0=(double)n*k.period,in=t-t0; if(in<k.period-0.6||jDec_[s]==n) continue; jDec_[s]=n; if(txActive_||jTxEnd_>t0+k.start+1) continue; // we were transmitting ourselves
    size_t len=(size_t)((in+JS8_PRE)*12000); if(len>ring_.size()) continue; JobS j{s,t0,std::vector<float>(len)}; for(size_t i=0;i<len;i++) j.a[i]=ring_[(rp_+ring_.size()-len+i)%ring_.size()]; { std::lock_guard<std::mutex> l(jm_); if(jobs_.size()>=8) jobs_.pop_front(); jobs_.push_back(std::move(j)); } SetEvent(jev_); }
  if(txActive_||jq_.empty()) return; const Js8Speed& k=js8Speed(jSpeed_); double t0=floor(t/k.period)*k.period,in=t-t0; if(jSlot_==t0||in<k.start-c_.txDelayMs/1000.0-0.03||in>k.start+0.3) return; jSlot_=t0;
  auto w=js8Wave(jq_.front(),jSpeed_,af_); jq_.pop_front(); js8Left=(int)jq_.size(); size_t skip=in>k.start?(size_t)((in-k.start)*12000):0; startTx(w,[this]{ PostMessageW(hwnd_,WMU_JS8TX,0,0); },skip); }
void Engine::spectrum(const float* x,int n){ static thread_local kiss_fftr_cfg cfg=kiss_fftr_alloc(2048,0,0,0); spec_.insert(spec_.end(),x,x+n); while(spec_.size()>=2048){ float in[2048]; for(int i=0;i<2048;i++) in[i]=spec_[i]*(float)(0.5-0.5*cos(2*M_PI*i/2048)); kiss_fft_cpx X[1025]; kiss_fftr(cfg,in,X); auto* o=new std::vector<float>(513); for(int i=0;i<=512;i++) (*o)[i]=10*log10f(X[i].r*X[i].r+X[i].i*X[i].i+1e-9f); if(!PostMessageW(hwnd_,WMU_SPECTRUM,transmitting,(LPARAM)o)) delete o; spec_.erase(spec_.begin(),spec_.begin()+1024); } }
