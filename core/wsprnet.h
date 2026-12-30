// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Reports of received WSPR stations for wsprnet.org: what is sent and what the answer means. Same fields and order as WSJT-X. No network here.
#pragma once
#include <string>
namespace deca {
struct NetSpot { std::string call,grid; int snr=0,dbm=0; double dt=0,drift=0,mhz=0; long long slot=0; }; // slot: start of the two minutes, UTC seconds; grid may be empty
std::string wsprnetForm(const NetSpot& s,const std::string& myCall,const std::string& myGrid,double dialMhz,const std::string& version); // version: the site takes at most 10 characters
enum class SpotAnswer { ADDED, REFUSED, RETRY };
SpotAnswer wsprnetAnswer(int httpStatus,const std::string& body);
}
