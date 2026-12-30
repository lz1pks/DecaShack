// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Kenwood TS-570D/S CAT protocol (ASCII, ';' terminated). Transport independent so it can be tested.
#pragma once
#include <string>
namespace deca { namespace kenwood {
struct Status { bool valid=false; long long freq=0; int mode=0; bool tx=false; }; // mode: 1 LSB 2 USB 3 CW 4 FM 5 AM 6 FSK 7 CW-R 9 FSK-R
std::string setFreq(long long hz);  // FA00014074000;
std::string setMode(int mode);      // MD2;
inline std::string ptt(bool on){ return on?"TX;":"RX;"; }
inline std::string query(){ return "IF;"; } inline std::string queryId(){ return "ID;"; }
bool parseIF(const std::string& r,Status& s); int parseId(const std::string& r); // 17 = TS-570D, 18 = TS-570S
const char* modeName(int m); bool parseFreq(const std::string& text,long long& hz); // "14.074" / "14074" / "14074000" / "14.074.000"
std::string formatFreq(long long hz);
class Splitter { std::string b_; public: void feed(const char* p,size_t n){ b_.append(p,n); if(b_.size()>4096) b_.erase(0,b_.size()-256); } bool next(std::string& cmd){ size_t k=b_.find(';'); if(k==std::string::npos) return false; cmd=b_.substr(0,k+1); b_.erase(0,k+1); while(!cmd.empty()&&(unsigned char)cmd[0]<33) cmd.erase(0,1); return true; } void clear(){ b_.clear(); } };
}}
