// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Morse code: keyed-tone encoder and an adaptive decoder that follows pitch, speed and fading. 12 kHz audio.
#pragma once
#include <complex>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>
namespace deca {
// wpm: PARIS words per minute. Prosigns: <AR> <SK> <BT> <KN> <AS> <SN>, sent as one character.
std::vector<float> cwEncode(const std::string& text,double pitch,double wpm,std::vector<size_t>* at=nullptr); // at: for every character of the text the sample where it begins, and one more for the end; the characters of a prosign share one
bool cwKnown(char c);
class CwRx { public: CwRx(){ setFreq(700); } void setFreq(double f); double freq() const { return f_; }
  double wpm() const { return locked_?1200/u_:0; } double quality() const { return q_; } bool on() const { return key_; } bool afc=true; // quality 0..1; on: a sign is being received
  std::string process(const float* x,int n);
private:
  struct Run{ bool on; double ms,lev; };
  double f_=700,f0_=700,ph_=0; std::complex<double> acc_; int dec_=0; std::vector<std::complex<float>> bb_; std::vector<float> win_; std::vector<std::complex<float>> spec_; std::vector<float> avg_; int fresh_=0;
  double S_=0,N_=0,q_=0,u_=60; bool key_=false,locked_=false,spaced_=true; double cur_=0,lev_=0; long long t_=0; std::vector<Run> runs_; std::deque<Run> hist_; std::string sym_; std::deque<float> env_,past_; int since_=0; int maxLeft_=0,navg_=0;
  void window(); void estimate(); void drain(std::string& out,bool charEnd); void flushSym(std::string& out); void afcStep(); };
}
