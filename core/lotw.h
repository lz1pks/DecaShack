// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// LoTW through ARRL's own TQSL program: the file to sign, the command line, and what the answer means. Checked against the source of TQSL.
#pragma once
#include "adif.h"
namespace deca {
std::string lotwFile(const std::vector<std::string>& records);                        // ADIF for TQSL
std::vector<std::string> tqslArgs(const std::string& location,const std::string& file);
struct LotwResult { enum V { DONE, RETRY, PAUSE } v=RETRY; std::string text; enum C { SENT, HAVE, REFUSED }; std::vector<C> each; std::vector<std::string> why; }; // DONE: every contact is dealt with, see each and why
LotwResult lotwResult(int exitCode,const std::string& output,const std::vector<std::string>& records);
std::vector<std::string> tqslLocations(const std::string& stationDataXml);
}
