// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// RTTY (45.45 baud, 170 Hz shift, ITA2 with the US figures) as audio tones: modulator and demodulator, 12 kHz.
#pragma once
#include <complex>
#include <deque>
#include <string>
#include <vector>
namespace deca {
// centre: the middle of the two tones. markHigh: the mark tone is the higher one (right for a radio in USB; in LSB it must be the lower one).
std::vector<float> rttyEncode(const std::string& text,double centre,bool markHigh,std::vector<size_t>* at=nullptr); // lower case is sent as upper case, unknown characters are left out; at: see cw.h
bool rttyKnown(char c);
class RttyRx { public: RttyRx(){ setFreq(1500); } void setFreq(double f); void setMarkHigh(bool h){ if(h!=high_){ high_=h; setFreq(f0_); } } double freq() const { return f_; } double quality() const { return q_; } bool afc=true; double squelch=0.45; // quality 0..1
  std::string process(const float* x,int n);
private:
  double f_=1500,f0_=1500,ph_=0,q_=0; bool high_=true,figs_=false; std::complex<double> acc_; int dec_=0; std::vector<std::complex<float>> bb_; double pm_=0,ps_=0; // tone phases
  double em_=0,es_=0,nm_=0,ns_=0; std::deque<float> v_,lv_; std::deque<std::complex<float>> zm_,zs_; double next_=0; int since_=0; bool sync_=false; std::string pend_; char put(int code); };
}
