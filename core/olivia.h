// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Olivia: MFSK with a 64-chip Walsh code, for chatting by keyboard when signals are weak or fading. 12 kHz audio. Same signal as fldigi and the original by SP9VRC.
#pragma once
#include <complex>
#include <cstdint>
#include <string>
#include <vector>
namespace deca {
struct OliviaKind { const char* name; int tones,width; }; static const int OLIVIA_KINDS=7; // the ones ADIF knows
const OliviaKind& oliviaKind(int k); double oliviaCps(int k); // characters per second
bool oliviaKnown(char c); // 7-bit ASCII only
std::vector<float> oliviaEncode(const std::string& text,double centre,int kind,bool reverse=false,std::vector<size_t>* at=nullptr); // reverse: for a radio in LSB; at: see cw.h, the characters of one block go out together and share one
class OliviaRx { public: OliviaRx(){ set(2,1500); } void set(int kind,double centre,bool reverse=false); void setFreq(double f){ set(kind_,f,rev_); } int kind() const { return kind_; }
  double freq() const { return f0_+off_; } double quality() const { return q_; } bool afc=true; // quality 0..1; afc off: only within a quarter of the tone distance
  std::string process(const float* x,int n);
private:
  enum { TP=8, FD=4, F=8, NC=2*F+1 }; // steps per symbol in time, per tone distance in frequency; search range +-F, so two tone distances
  int kind_=2; bool rev_=false; double f0_=1500,off_=0,q_=0,ph_=0,sp_=31.25; int M_=8,B_=3,T_=24,W_=48,H_=3,nf_=0; std::vector<float> win_,fir_; std::vector<std::complex<float>> buf_,lp_; int have_=0,fp_=0,dec_=1,dp_=0,cnt_=0;
  std::vector<float> pow_,soft_,met_,acc_; int rows_=0; long long hop_=0; double noise_=0; // rings over the time steps: power per frequency step, bits, fit
  bool lock_=false; int lf_=0,miss_=0; long long end_=-1,cand_=-1; float candM_=0; int candF_=0; // the signal being followed; one that may be new
  void step(std::string& out); float metric(long long end,int f) const; std::string decode(long long end,int f) const; };
}
