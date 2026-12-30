// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Automatic FT8/FT4/FT2 operator: calls CQ and works everybody who answers, or answers the strongest CQ, one contact after the other.
#pragma once
#include "ftx.h"
#include <deque>
#include <functional>
#include <map>
namespace deca {
class FtxAuto { public:
  enum Kind { OFF, CQ, HUNT }; Kind kind=OFF; double slot=15;                     // slot length in seconds
  std::function<bool(const std::string&)> worked;                                  // already worked on this band and mode
  std::function<double(const std::string&)> km;                                    // distance of a locator, <0 unknown
  std::function<void(const FtxQso&)> finished; std::function<void(const std::string&)> note;
  int maxFirst=4,maxNext=6;                                                        // transmissions without an answer before giving up
  void start(Kind k,FtxQso& q,double now);                                         // a contact in progress is finished first
  void stop(){ kind=OFF; queue_.clear(); tries_=0; }
  // Each call may change q, the transmit parity and (when >0) the audio frequency.
  void batch(const std::vector<FtxDecode>& d,int parity,double now,FtxQso& q,int& txParity,float& freq);
  void sent(double now,FtxQso& q,int& txParity,float& freq);
  size_t waiting() const { return queue_.size(); }
private:
  struct Call { std::string call,line; int snr,parity; double t; }; std::deque<Call> queue_; std::map<std::string,double> skip_; int tries_=0; std::vector<FtxDecode> last_; int lastPar_=0; double lastT_=-1e9;
  void next(double now,FtxQso& q,int& par,float& freq); void done(FtxQso& q); void say(const std::string& s){ if(note) note(s); } };
}
