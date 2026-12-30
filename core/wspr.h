// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// WSPR: a beacon of 110.6 s that tells callsign, locator and power, for seeing how far a weak signal gets. Same signal as WSJT-X. 12 kHz audio.
#pragma once
#include <complex>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
namespace deca {
static const double WSPR_START=1.0,WSPR_LEN=162*8192/12000.0,WSPR_PERIOD=120; static const int WSPR_LO=1400,WSPR_HI=1600; // audio range of the WSPR band, Hz
int wsprPower(int dbm); // nearest allowed one: 0 3 7 10 13 ... 60 dBm
// The messages to send for this station: one, or two that take turns when callsign or locator do not fit in one ("LZ1AAA/P 37" and "<LZ1AAA/P> KN22AB 37"). Empty: not possible, why says it.
std::vector<std::string> wsprMessages(const std::string& call,const std::string& grid,int dbm,std::string* why=nullptr);
bool wsprPack(const std::string& msg,uint8_t bits[50]); std::vector<uint8_t> wsprSymbols(const std::string& msg); // 162 tones 0..3, empty if the message does not fit
std::vector<float> wsprWave(const std::string& msg,double centre); // 110.6 s, without the first second of silence
struct WsprSpot { double freq=0,snr=0,dt=0,drift=0; std::string call,grid,text; int dbm=0; }; // freq: audio Hz; snr in 2500 Hz; drift in Hz per minute
class WsprHash { public: void add(const std::string& call); std::string find(int h) const; static int of(const std::string& call); private: std::map<int,std::string> m_; }; // callsigns heard in full, for the messages that carry only a short form
bool wsprUnpack(const uint8_t bits[50],WsprSpot& s,WsprHash& h);
// Which slots the beacon uses: about pct per cent of them, by chance, so that two stations do not always send at the same time and miss each other. Never two slots in a row.
struct WsprBeacon { bool on=false,once=false; int pct=20; bool last=false; bool decide(double r){ if(once){ once=false; return last=true; } double s=pct/100.0; return last=on&&!last&&r<s/(1-s); } };
// Collects the received sound at a low rate: 2 minutes need only 360 kB
class WsprBuffer { public: WsprBuffer(); void add(const float* x,int n); std::vector<std::complex<float>> last(double seconds) const; static const int RATE=375;
private: std::vector<float> fir_,osc_; std::vector<std::complex<float>> lp_,ring_; int fp_=0,dp_=0; size_t rp_=0; int op_=0; };
// x: 375 complex samples per second, 1500 Hz = 0, beginning at the start of the even minute
std::vector<WsprSpot> wsprDecode(std::vector<std::complex<float>> x,WsprHash& h);
}
