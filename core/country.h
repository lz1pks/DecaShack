// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Country (DXCC entity) of a callsign, from the AD1C country file. It tells what the callsign says, not where the operator really is.
#pragma once
#include <string>
#include <vector>
namespace deca {
std::string countryOf(const std::string& call);                    // empty when unknown
std::string dxccOf(const std::string& call);                       // as counted for DXCC: empty at sea, in the air and when unknown; Shetland counts as Scotland
std::vector<std::string> dxccList();                                // all of them, sorted
bool countryPos(const std::string& call,double& lat,double& lon);  // the middle of that country; false when unknown, at sea or in the air
}
