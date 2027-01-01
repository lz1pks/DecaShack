// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <atomic>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "../core/contacts.h"
#include "../core/cw.h"
#include "../core/freqs.h"
#include "../core/ftx_auto.h"
#include "../core/js8.h"
#include "../core/ftx.h"
#include "../core/grid.h"
#include "../core/kenwood.h"
#include "../core/stork_link.h"
#include "../core/olivia.h"
#include "../core/psk31.h"
#include "../core/rigs.h"
#include "../core/rtty.h"
#include "../core/snr.h"
#include "../core/spots.h"
#include "../core/wsprnet.h"
#include "../core/wspr.h"
#include "version.h"
#define APP_NAME L"DecaShack"
std::wstring W(const std::string& s); std::string U(const std::wstring& s);

enum class Mode { FT8=0, FT2=1, PSK31=2, STORK=3, CW=4, FT4=5, JS8=6, RTTY=7, OLIVIA=8, WSPR=9, STORKFM=10 }; // numbers are stored in the settings file
static const int NMODE=11; extern const char* const MODE_NAME[NMODE]; inline bool modeStork(int m){ return m==3||m==10; }
inline bool modeFtx(int m){ return m==0||m==1||m==5; } inline deca::FtxMode ftxOf(int m){ return m==0?deca::FtxMode::FT8:m==5?deca::FtxMode::FT4:deca::FtxMode::FT2; }
enum class Ptt { RTS=0, DTR=1, CAT=2, VOX=3 };
struct Config {
  std::wstring file; std::string call,grid; std::wstring inDev,outDev,saveDir; std::wstring catPort,pttPort=L""; int rig=0,civAddr=0; bool rigData=false,linePower=false,autoFreq=true; int cwWpm=20,cwPitch=700; std::string macro[6][5]; int oliviaKind=2; int wsprDbm=30,wsprPct=20,wsprHours=2; /* 0 = until switched off */ bool wsprSeen=false; bool upQrz=false,upEqsl=false,upLotw=false,pskr=false,wsprnet=false; std::string lotwLoc; std::wstring tqsl; /* empty: where Windows says it is */ bool udp=false,udpReply=false; std::string udpHost="127.0.0.1"; int udpPort=2237; int alertNew=2; /* 0 off 1 new country 2 also new on this band */ bool alertSound=true; std::string qrzKey,eqslUser,eqslPass,eqslNick; int autoMinutes=15,mapHide=0; bool mapNames=true; bool autoSeen=false; int swrLimit=30; /* tenths, 0 = never stop */ bool clockFix=true; std::string timeServer; /* empty: the usual ones */ int js8Speed=0; int catBaud=9600; bool catFlow=false; Ptt ptt=Ptt::CAT; int txDelayMs=80; int txLevel=50; int mode=0; long long freq=14074000; int sideband=2; int audioFreq=1500; int storkMaxLevel=15; bool fmWide=false; int freqMode() const { return mode==10&&fmWide?11:mode; } /* the row of the frequency table */
  void load(const std::wstring& f); void save() const;
  long long bandFreq(int mode,int band) const; void storeBandFreq(int mode,int band,long long hz); void clearBandFreqs(); // the user's own choice, else the usual frequency
};
enum { // posted to the main window; lParam owns a heap object where noted
  WMU_SPECTRUM=WM_APP+1, WMU_FTX, WMU_PSKTEXT, WMU_KTEXT, WMU_KFILE, WMU_KPROG, WMU_KSTATE, WMU_LOG, WMU_RIG, WMU_TX, WMU_CONST, WMU_QSO, WMU_JS8, WMU_JS8TX, WMU_NET, WMU_METER, WMU_SWR, WMU_CLOCK, WMU_WSPR, WMU_WSPRTX, WMU_TXTEXT, WMU_FLOW };
struct Flow { bool tx; double ago; double bits; float snr; int level; }; // Stork: data that arrived safely, or (bits 0) the SNR of a received frame; -99 = none
struct TxText { std::string text; std::vector<size_t> at; }; // the text on the air and the sample (12 kHz) where each character begins, see core/cw.h
struct ClockReport { bool ok; double move,delay; std::string text; }; // move: what is to be added to the correction; text: the server, or what went wrong
struct Js8Batch { int speed; double slot; std::vector<deca::Js8Decode> d; };
struct WsprBatch { double slot; std::string utc; std::vector<deca::WsprSpot> d; int took=0; };
struct FtxBatch { int mode; int slotSec; std::string utc; std::vector<deca::FtxDecode> d; int took=0; };
extern const char* const MACRO_NAME[6][5]; extern const char* const MACRO_TEXT[6][5]; inline int macroSet(int mode){ return mode==4?0:mode==2?1:mode==6?3:mode==7?4:mode==8?5:2; }
struct RigStatus { bool open=false,answering=false; int id=0; deca::kenwood::Status st; std::string note; int pwr=-1,pwrLo=0,pwrHi=0; /* transmit power set on the radio, -1 = not known */ bool pwrWait=false,pwrNone=false; }; // pwrWait: a new power is still to be sent; pwrNone: the radio does not answer this question

class Rig { // CAT on its own thread; PTT is synchronous
public:
  explicit Rig(HWND w):hwnd_(w){} ~Rig(){ close(); }
  void open(const Config& c); void close();
  void setFreqMode(long long hz,int mode); void setPower(int v); /* sent when the radio does not transmit; the last one counts */ bool ptt(bool on); void emergencyRelease();
  bool pttReady(std::string* why) const;
  std::function<bool()> onSwr; // called in the radio thread when the SWR stays above the limit. True: the transmission was stopped. Set before open()
private:
  HWND hwnd_; Config c_; HANDLE cat_=INVALID_HANDLE_VALUE,pttH_=INVALID_HANDLE_VALUE; std::thread th_; std::atomic<bool> run_{false}; mutable std::mutex mu_; std::deque<deca::RigCommand> q_; std::string err_; std::atomic<bool> keyed_{false}; deca::RigCodec codec_; DWORD sentT_=0,relT_=0; int answerMs_=400; std::atomic<DWORD> keyT_{0}; deca::SwrGuard guard_; int relTries_=0,pwrWant_=-1; bool heard_=false;
  HANDLE openPort(const std::wstring& n,int baud,bool flow,std::string& err); bool write(const std::string& s); bool send(const deca::RigCommand& c); void pump(); bool pttCat(bool on); void loop(); };

class Engine {
public:
  Engine(HWND w,Rig& r); ~Engine(); unsigned inId=(unsigned)-2,outId=(unsigned)-2; // sound devices in use, -2 = none
  bool start(const Config& c,std::string& err); void stop();
  void post(std::function<void()> f);           // run on the audio thread
  void setMode(Mode m); void setAudioFreq(int hz); void setTxLevel(int pct){ txLevel_=pct; }
  void haltTx();                                 // stop transmitting now
  void tune(bool on); std::atomic<bool> tuning{false}; // the steady tone: somebody is at the controls, perhaps at the antenna tuner
  void textSend(const std::string& t);            // PSK31, CW, RTTY or Olivia
  void setFmWide(bool w){ post([this,w]{ if(wide_==w) return; if(mode_==Mode::STORKFM) link->abort(); if(txActive_) finishTx(); link->cancelTx(); wide_=w; storkClock(); }); } void setAfc(bool on); void setMarkHigh(bool h){ post([this,h]{ rtty_.setMarkHigh(h); markHigh_=h; olivia_.set(oKind_,olivia_.freq(),!h); }); } void setOlivia(int kind){ post([this,kind]{ oKind_=kind; olivia_.set(kind,af_,!markHigh_); snrMode(); }); } void setCw(int wpm){ cwWpm_=wpm; }
  // JS8: frames go out one per time slot. Received speeds are all four, whatever is sent.
  void js8Send(const std::vector<deca::Js8Frame>& f,int speed); std::atomic<int> js8Left{0};
  // WSPR beacon. msgs: one, or two that take turns; empty = off. once: also in the next slot. wsprNext: -1 not decided, 0 receiving, 1 transmitting in the next slot
  void wsprSet(const std::vector<std::string>& msgs,int pct,bool on,bool once); std::atomic<int> wsprNext{-1};
  // FT8/FT4/FT2: message to transmit in the given slot parity, empty = none. Asked at each slot start.
  void ftxSet(const std::string& msg,int parity){ std::lock_guard<std::mutex> l(fm_); ftxMsg_=msg; ftxPar_=parity; }
  std::unique_ptr<deca::stork::Link> link;       // use only through post()
  std::atomic<bool> transmitting{false}; std::atomic<float> rxLevelDb{-99}; std::atomic<double> rxFreq{0},rxQ{0},cwSpeed{0}; std::atomic<float> snr{-99}; std::atomic<bool> snrSure{false}; /* PSK31, RTTY, Olivia, CW: in 2500 Hz, -99 = no signal */ std::atomic<int> ktx{0},krx{0}; std::atomic<int> kBlk[4]={}; void kBlocks(); /* Stork blocks: sent, repeated, received, unreadable */ std::atomic<int> txAt{-1}; /* what is heard now: samples (12 kHz) since the begin of the transmission, -1 = not yet */ std::atomic<bool> kRxBusy{false};
private:
  HWND hwnd_; Rig& rig_; Config c_; HWAVEIN in_=0; HWAVEOUT out_=0; HANDLE ev_=0; std::vector<WAVEHDR> ih_; std::vector<std::vector<int16_t>> ib_; std::thread th_,dec_; std::atomic<bool> run_{false},decBusy_{false}; std::mutex pm_,fm_; std::deque<std::function<void()>> pq_;
  bool stork() const { return modeStork((int)mode_); } bool wide_=false,wideNow() const { return wide_&&mode_==Mode::STORKFM; } void storkClock(); int leadMs() const { return mode_==Mode::STORKFM?std::max(250,c_.txDelayMs):c_.txDelayMs; } /* an FM radio needs longer until its carrier stands */ std::vector<float> firW_; Mode mode_=Mode::FT8; int af_=1500; std::atomic<int> txLevel_{50}; std::string ftxMsg_; int ftxPar_=0; deca::Psk31Rx psk_; deca::CwRx cw_; deca::RttyRx rtty_; deca::OliviaRx olivia_; int oKind_=2; deca::SnrMeter snr_; void snrMode(); void snrAdd(const float* x,int n,double f,bool key=true); int kFrames_=0; std::unique_ptr<deca::WsprBuffer> wbuf_; double wFrom_=0; long long wDec_=-1,wPlan_=-1,wTx_=-1; deca::WsprBeacon wBeacon_; std::vector<std::string> wMsg_; size_t wTurn_=0; deca::WsprHash wHash_; std::vector<int16_t> pre_; std::string preMsg_; int preAf_=0; void pollWspr(); std::vector<int16_t> rise(const std::vector<float>& w,size_t skip) const; bool markHigh_=true; std::atomic<int> cwWpm_{20};
  std::vector<float> fir_,fst_; std::vector<float> ring_; size_t rp_=0; std::vector<float> spec_; int decSlot_=-1,txSlot_=-1; std::deque<deca::Js8Frame> jq_; int jSpeed_=0; double jSlot_=-1,jTxEnd_=0; long long jDec_[4]={-1,-1,-1,-1}; struct JobS{ int speed; double slot; std::vector<float> a; }; std::deque<JobS> jobs_; std::mutex jm_; std::thread jth_; HANDLE jev_=0; void pollJs8(); void js8Clear(){ jq_.clear(); js8Left=0; }
  std::vector<int16_t> txb_; /* whole transmission at full level */ enum { TXN=2400,TXQ=10 }; WAVEHDR txh_[TXQ]={}; std::vector<int16_t> txd_[TXQ]; bool txw_[TXQ]={}; int txn_=0; size_t txPos_=0; float txGain_=0; bool feedTx(); bool txPlayed() const; void where(); bool txActive_=false; std::function<void()> txEnd_; DWORD txStart_=0; size_t inPos_=0;
  void loop(); void block(const int16_t* d,int n); void startTx(const std::vector<float>& w12,std::function<void()> done,size_t skip=0); void finishTx(); void pollFtx(); void spectrum(const float* x,int n); };
double utcSeconds(); std::string utcString(bool secs=true); void utcNow(SYSTEMTIME* s); double clockOffset(); void setClockOffset(double s); void moveClock(double s); // the time of the program: the PC clock plus the correction
std::vector<std::wstring> audioInputs(),audioOutputs(),comPorts();
std::string protectSecret(const std::string& s),unprotectSecret(const std::string& h);
class Spotter { public: Spotter(); ~Spotter(); void set(bool on,const std::string& call,const std::string& grid); void add(const deca::Spot& s,const std::string& rig); std::string state(); // reception reports to PSK Reporter, in the background
private: struct Impl; std::shared_ptr<Impl> p_; };
class WsprNet { public: WsprNet(); ~WsprNet(); void set(bool on,const std::string& call,const std::string& grid); void add(const deca::NetSpot& s,double dialMhz); std::string state(); // received WSPR stations to wsprnet.org, in the background
private: struct Impl; std::shared_ptr<Impl> p_; };
class Online { public: explicit Online(HWND w); ~Online(); void set(const Config& c); void add(const std::string& adifRecord); int addAll(const std::string& log); std::string state(); std::string changed(const std::string& oldRecord,const std::string& newRecord); /* waiting uploads follow the change; returns the services that have the old contact already */ // uploads to QRZ.com, eQSL.cc and LoTW
private: struct Impl; std::shared_ptr<Impl> p_; bool started_=false; };
class ClockSync { public: explicit ClockSync(HWND w); ~ClockSync(); void set(bool on,const std::string& server); // reports with WMU_CLOCK
private: struct Impl; std::shared_ptr<Impl> p_; bool started_=false; };
std::wstring findTqsl(); std::vector<std::string> tqslStations(); // ARRL's program and the station locations defined in it
// The WSJT-X way of telling other programs on this PC or network what is received and logged. Used from the main thread only.
class Broadcast { public: ~Broadcast(); void set(bool on,const std::string& host,int port); bool on() const { return s_!=~(uintptr_t)0; } void send(const std::string& packet); bool receive(std::string& packet);
private: uintptr_t s_=~(uintptr_t)0; uint32_t to_=0; uint16_t port_=0; };
bool settingsDialog(HWND parent,Config& c);
