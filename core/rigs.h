// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// CAT protocols of the supported radios behind one interface. No I/O here, so it can be tested without a radio.
#pragma once
#include "kenwood.h"
#include <deque>
#include <string>
namespace deca {
enum class RigType { TS570=0, TS2000, FT857, IC706MK2G, IC7000, IC7300, TS480, IC746, IC746PRO, IC756PRO, IC756PRO2, IC756PRO3, ALT512,
  // the number is stored in the settings file: add new ones only at the end
  FT817, FT818, FT897, FT847, FT736R, FT100, FT600, FT747, FT757GX, FT757GX2, FT840, FT890, FT900, FT920, FT990, FT1000D, FT1000MP, FT1000MP5, FT1000MP5F, FT450, FT950, FT2000, FT891, FT991, FTDX9000, FTDX5000, FTDX1200, FTDX3000, FTDX101, FTDX10, FT710, FTX1,
  TS50, TS140, TS440, TS450, TS690, TS711, TS790, TS811, TS850, TS870, TS940, TS950, TS590S, TS590SG, TS890, TS990,
  IC703, IC705, IC706, IC706MK2, IC707, IC718, IC725, IC726, IC728, IC729, IC735, IC736, IC737, IC738, IC751, IC756, IC761, IC765, IC775, IC78, IC781, IC7100, IC7200, IC7300MK2, IC7410, IC7600, IC7610, IC7700, IC7760, IC7800, IC7851, IC905, IC910, IC9100, IC9700, IC970, IC271, IC275, IC471, IC475, IC575, COUNT };
enum class RigProto { KENWOOD, YAESU5, CIV, YAESU_OLD, YAESU_TEXT }; // YAESU5: FT-817 to FT-897 and FT-847; YAESU_OLD: status blocks (FT-747 to FT-1000MP, FT-100); YAESU_TEXT: FA...; (FT-450 and later)
enum class MeterKind { NONE, KENWOOD, KENWOOD_ALL, KENWOOD_RM2, YAESU_FLAG, YAESU_TEXT, CIV };
enum class Stop { ONE, SLOW, TWO }; // stop bits: SLOW = two at 4800 baud and below
enum class KwMode { MD, MD_DA, OM, SF }; // how a Kenwood takes its mode: MD2; / MD2;DA1; / OM02; / SF0<frequency>2;
typedef const double (*Scale)[2];
// How an old Yaesu reports itself: request "0 0 0 ask 10h", len bytes; the frequency at f (form BIN3 x10 Hz, BIN4 x num/den Hz, BCD x1 Hz high byte first, BCDL x10 Hz low byte first), the mode at m.
struct OldYaesu { enum Form { BIN3, BIN4, BCD, BCDL }; int ask,len,f; Form form; int num,den,m,mask; const char* rd; /* mode code of the radio 0,1,2... to Kenwood's */ const char* wr; /* codes to send for LSB USB CW FM AM FSK CW-R, x = none */ int data; /* code of the data mode or -1 */ int flag,flen,fbyte,fmask; }; // transmitting: request "0 0 0 flag FAh", flen bytes, bit fmask in byte fbyte; flag -1 = in the status block itself, -2 = not reported
struct RigInfo { const char* name; RigProto proto; int baud; int maxBaud; int addr; bool catPtt; bool rtsNeeded; bool dataMode; long long maxHz; const char* note;
  long long minHz=500000; Stop stop=Stop::ONE; MeterKind meter=MeterKind::NONE; Scale swr=0; int swrN=0; Scale pwr=0; int pwrN=0; bool canRead=true; int gapMs=20; bool ack=true; int digits=8; bool civ4=false; int dataSub=6; /* +256: one data byte instead of two */ KwMode kw=KwMode::MD; const OldYaesu* old=0; };
const RigInfo& rigInfo(RigType t); const char* kenwoodIdName(int id); // 0 = not known
const std::deque<int>& rigOrder(); // the radios sorted by maker and number, for the list in Settings
inline bool rigSetsMode(RigType t){ return t!=RigType::ALT512; } // the ALT-512 has a DIGI mode that the TS-2000 commands do not know: its mode is left as set on the radio
// What the radio reports while it transmits. Not every radio reports the same, see meterInfo().
struct RigMeters { double swr=0; int swrStep=-1; bool swrFlag=false,swrKnown=false; int power=-1; int shown=1; bool silent=false; }; // swr: 0 = no reading; swrStep: the radio's own scale 0-8 (TS-570); swrFlag: "high SWR" (FT-857); power: per cent of 100 W, about; shown: 2 = COMP, 3 = ALC is selected on the radio, so there is no SWR
inline MeterKind meterKind(RigType t){ return rigInfo(t).meter; }
double swrOfScale(double raw,const double (*t)[2],int n);
// Three readings above the limit within 2.5 seconds: a single wrong one stops nothing. A reading of 0 means no power at that moment (between CW signs) and does not count.
class SwrGuard { double limit_; int n_=0; unsigned first_=0; public: explicit SwrGuard(double limit=0):limit_(limit){} void start(){ n_=0; } bool add(double swr,unsigned ms){ if(limit_<=0||swr<=0) return false; if(swr<=limit_){ n_=0; return false; } if(!n_||ms-first_>2500){ n_=1; first_=ms; return false; } return ++n_>=3; } };
// The radio's own transmit power, as its CAT command counts it. Commands and ranges are those that Hamlib and flrig agree on; where they differ or know none, there is NONE.
enum class PowerKind { NONE, WATT /* PC050; */, WATT255 /* PC000-255 for 0-200 W */, HEAD /* PC1005; PC2050; the digit is the part that transmits */, PERCENT /* CI-V 14 0A, 0-255 */ };
struct RigPower { PowerKind kind=PowerKind::NONE; int lo=0,hi=0,top=0; }; // top: some radios have a stronger sister behind the same name. The range grows to it only when the radio itself reports more than hi
RigPower rigPower(RigType t);
struct RigCommand { std::string tx; int want=0; }; // want: reply bytes (Yaesu) or 1 = a reply frame is due (Icom), 0 = none
class RigCodec { public:
  explicit RigCodec(RigType t=RigType::TS570,int addr=0,bool data=false):t_(t),addr_(addr?addr:rigInfo(t).addr),digits_(rigInfo(t).digits),data_(data&&rigInfo(t).dataMode){}
  // mode numbers are Kenwood's (kenwood::Status). An empty command means "not possible on this radio".
  RigCommand setFreq(long long hz) const; std::deque<RigCommand> setMode(int mode) const; std::deque<RigCommand> set(long long hz,int mode) const; /* both, in the order the radio needs */ std::deque<RigCommand> wake() const; /* once after opening the port */ RigCommand ptt(bool on) const; std::deque<RigCommand> poll() const; RigCommand identify() const;
  std::deque<RigCommand> meterStart() const,meterPoll() const; RigMeters m; bool swrNew=false; int meterMiss=0; // for use while transmitting. swrNew: a fresh SWR reading; meterMiss: questions since the last answer
  RigCommand powerAsk() const,powerSet(int v) const; int rfPower=-1,rfMax=0,rfMiss=0; void powerReset(){ rfPower=-1; rfMax=0; rfMiss=0; rfHead_=0; } int powerLo() const,powerHi() const; // the power that is set on the radio: watts or per cent, -1 = not known. rfMiss: questions since the last answer
  void sent(const RigCommand& c){ if(c.want>0) due_.push_back({c.want,c.tx}); } bool waiting() const { return !due_.empty(); } int dueBytes() const { return due_.empty()?0:due_.front().n; } void reset(){ due_.clear(); buf_.clear(); sp_.clear(); }
  bool feed(const char* p,size_t n);   // true when something was understood
  kenwood::Status st; int id=0; bool refused=false; int acks=0; // acks counts accepted commands
private: int rfHead_=0; void gotPower(int v); bool textPower(const std::string& r); struct Due{ int n; std::string cmd; }; RigType t_; int addr_,digits_; bool data_; std::deque<Due> due_; std::string buf_; kenwood::Splitter sp_; std::string civ(const std::string& body) const; bool civFrame(const std::string& f); bool feedText(const std::string& r); };
}
