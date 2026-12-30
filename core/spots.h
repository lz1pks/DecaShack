// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Reception reports for PSK Reporter (IPFIX over UDP): which stations to report, and the packets. No network here.
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>
namespace deca {
struct Spot { std::string call,grid,mode; long long hz=0; int snr=0; uint32_t time=0; };
struct SpotReceiver { std::string call,grid,software,rig; };
bool spotFromFtx(const std::string& text,const std::string& me,Spot& s);                         // fills call and grid. Only a CQ or a message with the sender's locator counts, so a wrong decode is hardly ever reported
bool spotCall(const std::string& call,const std::string& me);                                    // a real callsign of a known country, and not my own
std::string callAt(const std::string& text,size_t pos);                                           // the callsign at this place of a text; empty when there is none
uint32_t spotTime(const std::string& hhmmss,uint32_t now);                                       // the last moment with this UTC time
std::vector<std::string> spotPackets(const SpotReceiver& r,const std::vector<Spot>& s,uint32_t& sequence,uint32_t id,uint32_t now); // at most 952 bytes each
class SpotQueue { public: bool add(const Spot& s); std::vector<Spot> take(uint32_t now); void back(const std::vector<Spot>& v){ q_.insert(q_.begin(),v.begin(),v.end()); } void clear(){ q_.clear(); last_.clear(); } size_t size() const { return q_.size(); } static const int REPEAT=1200,KEEP=3600,MOST=2000; // the same station, band and mode again only after 20 minutes
private: struct L{ uint32_t t; bool grid; }; std::vector<Spot> q_; std::map<std::string,L> last_; };
}
