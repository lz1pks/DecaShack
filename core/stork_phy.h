// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Stork HF waveform (physical layer). 12 kHz real audio, 318..2682 Hz occupied.
// Everything on the air is specified in docs/STORK_SPEC.md
#pragma once
#include <complex>
#include <cstdint>
#include <deque>
#include <functional>
#include <vector>
#include "turbo.h"
namespace deca { namespace stork {
typedef std::complex<float> cf;
enum { FS=12000, NFFT=320, NCP=48, NSYM=NFFT+NCP, NCAR=63, CAR0=9, NTONE=32, NPRE=13, NHDR=15, NLEAD=NPRE+NHDR, NTRAIN=2 };
struct Level { int bits; int slotSyms; int maxSlots; int K; const char* name; double clipDb; int clipIt; double clipMu; int wire; }; int levelOfWire(int w);
struct ClipTune { double db=-99,mu=0; int it=0; }; extern ClipTune clipTune; // for measuring only
extern const Level LEVELS[]; enum { NLEVELS=16, NCAP=6, WIRE_V1=14 }; // header codes from WIRE_V1 on need a version 2 partner
extern const int CAPREF[NCAP]; inline int capClass(int l){ return l<7?0:l==7?1:LEVELS[l].bits==4?2:l<13&&LEVELS[l].bits==6?3:l==13?4:5; } // level whose power stands for the class
int slotBits(int level);                    // coded bits per slot (E)
inline int slotBytes(int level){ return LEVELS[level].K/8; }
int payloadSyms(int level,int nslots);      // symbols after the header (training included)
double frameSeconds(int level,int nslots);  // full frame incl. preamble+header
enum FrameType { FT_DATA=0, FT_ACK=1, FT_ACKBRK=2, FT_SHORT=3 };
struct Header { int type=0; int level=0,nslots=1,rv=0,seq=0; bool ctrl=false; int bitmap=0; int code=0;
  uint16_t pack() const; static bool unpack(uint16_t w,Header& h); bool hasPayload() const {return type==FT_DATA;} };
struct Frame { Header h; uint16_t mask=0; float freqOff=0; float snrDb=-99; // SNR in 3 kHz
  float capacity[NCAP]={0};  // mean achievable bits/RE per capClass (OFDM frames)
  std::vector<std::vector<float>> llr; std::vector<cf> constel; };
// slots: each vector has slotBytes(level) bytes. peakNorm: scale every part to equal peak envelope 1.0;
// otherwise every part has equal mean power (used for like-for-like simulation).
std::vector<float> modulate(const Header& h,uint16_t mask,const std::vector<std::vector<uint8_t>>& slots,const std::vector<int>& slotRv,bool peakNorm);
// Mean power of each level relative to a constant-envelope tone at the same peak, dB (measured)
extern const float LEVEL_POWER_DB[2][NLEVELS],LEVEL_SDR_DB[2][NLEVELS]; // [sender is program version 1.x]
class Receiver {
public:
  Receiver();
  std::function<void(const Header&,uint16_t mask)> onHeader;  // header accepted (payload follows for data)
  std::function<void(Frame&)> onFrame;
  void setMasks(uint16_t a,uint16_t b){ mA_=a; mB_=b; }       // accepted header masks (b may equal a)
  void process(const float* x,int n);
  void reset();                   // drop everything, restart the search (after own TX)
  bool peakMode=true;             // sender normalises to equal peak (real radios); affects capacity[] projection
  bool v1Peer=false;              // the sender is a program version 1.x: other peaks and distortion
  bool busy() const { return st_!=SEARCH; }
private:
  enum St { SEARCH, HEADER, PAYLOAD } st_=SEARCH;
  std::vector<float> buf_; long long base_=0, total_=0, nextHop_=0; // absolute sample indexes
  static const int HOP=46, NHB=5*2+1;
  std::vector<std::vector<float>> spec_; long long hopCount_=0;     // ring of half-bin powers
  double best_=0; long long bestPos_=0; int bestF_=0; int since_=0;
  uint16_t mA_=0,mB_=0; double f0_=0; long long start_=0; Header h_; uint16_t hm_=0; float hSnr_=0;
  std::vector<float> win_;
  void searchHop(); void fine(); bool header(); void payload();
  void bins(long long pos,double foff,cf* X) const;
  cf tone(long long pos,double hz) const;
  void trim();
};
}}
