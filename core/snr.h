// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Signal to noise ratio of PSK31, RTTY, Olivia and CW: power of the signal against the noise beside it, converted to 2500 Hz as in FT8. 12 kHz audio.
#pragma once
#include <deque>
#include <vector>
namespace deca {
struct Snr { bool ok=false,sure=false; double db=-99; }; // sure = false: a filter edge or another signal is close, so the value is only a rough one
class SnrMeter { public:
  enum Kind { PSK, RTTY, OLIVIA, CW }; void set(Kind k,double width=0); // width: Olivia only, Hz
  void reset(); void add(const float* x,int n,double centre,bool key=true); // key: CW only, the sign is on. The mean power is divided by the part of the time it is on
  Snr get() const { return r_; }
private:
  static const int N=2048,HOP=1024,ROWS=36; Kind k_=PSK; double w_=0,f_=0; std::vector<float> b_; std::deque<std::vector<float>> p_; std::deque<float> d_; int on_=0,all_=0; Snr r_; void work(); };
inline double snr2500(double db3000){ return db3000+0.7918; } // Stork counts the noise in 3000 Hz
}
