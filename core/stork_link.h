// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Stork link layer: connections, adaptive selective-repeat ARQ with soft combining, messages and files.
#pragma once
#include <map>
#include <string>
#include "stork_phy.h"
namespace deca { namespace stork {
struct LinkStats { int txLevel=0,rxLevel=0; float snrDb=-99,snr25=-99 /* of the peak power, noise in 2500 Hz: does not change with the speed level */,freqOff=0; double txBps=0,rxBps=0; uint64_t bytesAcked=0,bytesRcvd=0; int framesTx=0,framesRx=0,slotsOk=0,slotsBad=0,timeouts=0,blkTx=0,blkRep=0,blkRx=0,blkBad=0; }; // blk: blocks with data sent, of these sent before; received, of these not readable
class Link {
public:
  enum State { IDLE, CONNECTING, ISS, IRS, DISCONNECTING };
  Link(const std::string& myCall,uint32_t seed);
  // --- user side
  void setCall(const std::string& c){ my_=c; }
  bool connect(const std::string& to);
  void disconnect();          // after the queue is flushed
  void abort();               // immediately
  bool sendText(const std::string& utf8);
  bool sendFile(const std::string& name,const std::vector<uint8_t>& data);
  void sendRaw(const std::vector<uint8_t>& d){ q_.insert(q_.end(),d.begin(),d.end()); kick(); } // simulator use
  bool broadcast(const std::string& text);   // unconnected, no acknowledgement
  State state() const { return st_; } std::string peer() const { return peer_; }
  size_t queued() const; bool idleTx() const { return !txing_&&txAt_<0; } bool receiving() const { return rx_.busy(); }
  LinkStats stats; double turnDelay=0.15; double ackExtra=1.3; // seconds; ackExtra covers sound-card latency
  double clock=1; /* Stork FM wide runs the whole signal at twice the speed: 24 000 samples a second, and every time in here, also turnDelay and ackExtra, counts half a second as one */ int maxLevel=NLEVELS-1; const Form& form() const { return *F_; } void setForm(const Form& F){ F_=&F; rx_.form=&F; rx_.reset(); } /* only while not connected */ bool peakNorm=true; bool acceptCalls=true;
  std::function<void(const std::string&)> onLog; std::function<void(State)> onState;
  std::function<void(const std::string& from,const std::string& text,bool broadcast)> onText;
  std::function<void(const std::string& name,const std::vector<uint8_t>& data)> onFile;
  std::function<void(const std::string& what,size_t done,size_t total)> onRxProgress;
  std::function<void(bool tx,double seconds,size_t bytes)> onFlow; // new data that arrived safely, and how long ago its first transmission began (repeats included)
  std::function<void(const uint8_t*,size_t)> onRaw;  // if set, bypasses message/file framing
  std::function<void(const std::vector<cf>&)> onConstellation;
  // --- audio side. Call rx() for every received block (also while transmitting, with transmitting=true, to keep time).
  void rx(const float* x,int n,bool transmitting);
  bool pollTx(std::vector<float>& wave);      // true: key the transmitter and play wave, then call txDone()
  void txDone();
  void cancelTx(){ if(!txing_) txAt_=-1; }
private:
  struct Slot { uint32_t off; std::vector<uint8_t> data; int sent=0; };
  const Form* F_=&HF; std::string my_,peer_; State st_=IDLE; Receiver rx_; Xorshift32 rng_; double now_=0,txAt_=-1,deadline_=-1,lastHeard_=0,idleGap_=2; bool txing_=false;
  std::vector<float> wave_; std::function<void()> afterTx_;
  std::vector<uint8_t> q_; size_t qh_=0; uint32_t sndOff_=0,sentTo_=0; std::vector<Slot> out_; int lvl_=4,seq_=0,rep_=0,tries_=0,n_=1; bool fresh_=true; enum Await{NONE,ACK_DATA,ACK_IDLE,TURNED,CONACK,DISCACK} aw_=NONE;
  uint16_t sid_=0,nonce_=0,oldSid_=0; double oldSidT_=-1e9; bool wantDisc_=false; int conTries_=0; int recForPeer_=4; bool peer2_=false; double marg_[NLEVELS]={}; int usable(int l) const { while(l>0&&!peer2_&&F_->lv[l].wire>=WIRE_V1) l--; return l; } // a 1.x partner does not know the newer levels
  struct CapRec { float cap[NCAPMAX],fsk; bool tone; }; double toneAdj_=1; std::vector<CapRec> hist_; int good_=0; bool hold_=false;
  std::vector<uint8_t> conReply_;
  int rSeq_=-1,rLvl_=-1,rN_=0; struct RS{ std::vector<float> soft; bool ok=false; int cnt=0; }; std::vector<RS> rs_;
  uint32_t rcvNext_=0; std::map<uint32_t,std::vector<uint8_t>> ooo_; std::vector<uint8_t> in_;
  std::vector<std::pair<double,size_t>> txHist_,rxHist_; double txFrom_=-1,rxFrom_=-1; std::map<std::string,std::map<int,std::string>> bc_;
  void log(const std::string& s){ if(onLog) onLog(s); } void setState(State s); void kick();
  void send(const Header& h,uint16_t mask,const std::vector<std::vector<uint8_t>>& s,const std::vector<int>& rv,double delay,std::function<void()> after);
  void sendShort(int code,uint16_t mask,double delay,std::function<void()> after); void sendAck(int bitmap,int seq);
  void issNext(double delay); void issFrame(double delay,bool repeat); void timeout(); void onHdr(const Header& h,uint16_t m); void onFrm(Frame& f); void dataFrame(Frame& f); void ctrl(const std::vector<uint8_t>& p,Frame& f); void onAck(const Header& h);
  void deliver(const uint8_t* d,size_t n); void records(); void updateRec(const Frame& f,int first,int firstOk); void startSession(State s); void endSession(const std::string& why); void sendCon(); double ackWait() const; void requeue(); double rate(std::vector<std::pair<double,size_t>>& h);
  std::vector<uint8_t> seal(uint32_t off,const std::vector<uint8_t>& d,int cap,uint16_t mask) const;
};
std::vector<uint8_t> packCall(const std::string& c); std::string unpackCall(const uint8_t* p);
std::string safeFileName(const std::string& n);
}}
