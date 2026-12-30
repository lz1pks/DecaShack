// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// How far the clock of this PC is off: from an internet time server (NTP), or from the FT8 signals themselves. No I/O here, so it can be tested.
#pragma once
#include <cstdint>
#include <deque>
#include <set>
#include <string>
#include <vector>
namespace deca {
std::string ntpRequest(uint64_t nonce);  // 48 bytes. The server returns the nonce, so an answer to somebody else is not taken for ours
struct NtpSample { double offset=0,delay=0; }; // seconds to add to the PC clock; time on the way
bool ntpAnswer(const std::string& packet,uint64_t nonce,double sent,double got,NtpSample& s,std::string& why); // sent, got: PC clock, seconds since 1970
bool ntpBest(const std::vector<NtpSample>& v,NtpSample& best);                 // at least two answers that agree; the quickest is the most exact
// Without a server: stations on FT8 keep time to a few tenths of a second, so their median shows our own error.
class SignalClock { struct Batch { std::vector<float> dt; std::vector<std::string> calls; }; std::deque<Batch> b_; public:
  void clear(){ b_.clear(); }
  bool add(const std::vector<float>& dt,const std::vector<std::string>& calls,double& correction); }; // one time slot. True: add the correction to the clock. Needs two slots and four stations
}
