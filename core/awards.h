// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Countries (DXCC entities) and locators worked per band, what is missing, and whether a station heard now is a new country. The country comes from the callsign.
#pragma once
#include "adif.h"
#include "freqs.h"
#include <map>
#include <set>
namespace deca {
int bandIndex(const std::string& adifBand); // "20m" -> index in BANDS, -1 when it is another band
struct AwardRow { std::string name; unsigned w=0,c=0; };                  // bit per band: worked, confirmed
struct Awards { std::vector<AwardRow> countries,grids; int cw[NBANDS+1]={},cc[NBANDS+1]={},gw[NBANDS+1]={},gc[NBANDS+1]={}; }; // countries: all of them, also those not worked; grids: worked ones. Last column: any band
bool confirmed(const Adif& r); // by a card or LoTW
Awards awardsOf(const std::string& adif);
enum class Need { NO=0, BAND=1, COUNTRY=2 };                             // nothing new; new on this band; never worked at all
class Worked { std::map<std::string,unsigned> c_; public: void clear(){ c_.clear(); } void add(const std::string& call,int band); void load(const std::string& adif); Need need(const std::string& call,int band) const; int countries() const { return (int)c_.size(); } };
}
