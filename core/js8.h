// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// JS8: keyboard text over 8-FSK time slots, compatible with JS8Call 2.x. Message packing, tables and word list derive from JS8Call (GPLv3).
#pragma once
#include <deque>
#include <string>
#include <vector>
namespace deca {
struct Js8Speed { const char* name; int sps; int period; double start; };       // symbols of sps samples at 12 kHz
static const int JS8_SPEEDS=4; const Js8Speed& js8Speed(int s);                // 0 normal, 1 fast, 2 turbo, 3 slow
struct Js8Frame { std::string data; int bits=0; };                             // 12 characters; bits: 1 first, 2 last, 4 plain data
std::vector<Js8Frame> js8Build(const std::string& my,const std::string& grid,const std::string& to,const std::string& text,int speed); // text is UTF-8, "to" may be empty
struct Js8Text { std::string text,from,to,cmd,num,grid; int type=-1; };         // type: 0 CQ/heartbeat 1 sender 2 directed (long call) 3 directed 4 text -1 not understood
Js8Text js8Unpack(const Js8Frame& f);
std::vector<float> js8Wave(const Js8Frame& f,int speed,double freq);
struct Js8Decode { Js8Frame f; float freq=0,dt=0,snr=0; int speed=0; };
static const double JS8_PRE=1.0;                                               // js8Decode wants audio from this long before the slot start
std::vector<Js8Decode> js8Decode(int speed,const std::vector<float>& audio);
bool js8Checksum(const std::string& cmd,std::string& body);                    // removes a valid 16-bit checksum from the end of a message body
// Puts the frames of each station together. One entry per message.
struct Js8Msg { int id=0,speed=0; float freq=0,snr=0; double first=0,last=0; std::string from,to,cmd,num,grid,text; bool done=false,lost=false; };
class Js8Assembler { public: std::vector<int> add(const Js8Decode& d,double slotStart); std::vector<int> expire(double now); const Js8Msg* get(int id) const; void clear(){ m_.clear(); }
private: std::deque<Js8Msg> m_; int next_=1; };
}
