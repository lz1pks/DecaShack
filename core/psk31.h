// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// BPSK31 (31.25 baud, varicode) modulator and demodulator, 12 kHz.
#pragma once
#include <complex>
#include <cstdint>
#include <string>
#include <vector>
namespace deca {
std::vector<float> psk31Encode(const std::string& text,double freq,std::vector<size_t>* at=nullptr); // complete over with idle preamble and carrier tail; at: see cw.h
class Psk31Rx { public: Psk31Rx(){ setFreq(1000); } void setFreq(double f); double freq() const { return f_; } double quality() const { return q_; } double squelch=0.45; bool afc=true;
  std::string process(const float* x,int n);
private: double f_=1000,f0_=1000,ph_=0,q_=0; std::vector<std::complex<float>> bb_; std::complex<double> cic_; int dec_=0; double e_[16]; int k_=0; std::vector<std::complex<float>> h_; std::complex<float> prev_; int next_=16,syms_=0; uint32_t sr_=0; std::complex<double> q2_; double qa_=0; };
}
