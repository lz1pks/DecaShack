// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// The messages WSJT-X exchanges with other programs over UDP (its NetworkMessage format, schema 2). Only bytes here, no network.
#pragma once
#include <cstdint>
#include <string>
namespace deca { namespace wsjtx {
enum Type { HEARTBEAT=0,STATUS=1,DECODE=2,CLEAR=3,REPLY=4,LOGGED=5,CLOSE=6,REPLAY=7,HALT=8,ADIF=12 };
struct Status { long long dial=0; std::string mode,dxCall,report,myCall,myGrid,dxGrid,txMessage; bool txEnabled=false,transmitting=false,decoding=false; uint32_t rxDf=0,txDf=0,period=0; bool operator==(const Status& o) const { return dial==o.dial&&mode==o.mode&&dxCall==o.dxCall&&report==o.report&&myCall==o.myCall&&myGrid==o.myGrid&&dxGrid==o.dxGrid&&txMessage==o.txMessage&&txEnabled==o.txEnabled&&transmitting==o.transmitting&&decoding==o.decoding&&rxDf==o.rxDf&&txDf==o.txDf&&period==o.period; } };
struct Decode { uint32_t ms=0; int snr=0; double dt=0; uint32_t df=0; std::string mode,text; bool low=false; };   // ms: since midnight UTC
struct Qso { double on=0,off=0; std::string call,grid,mode,sent,rcvd,myCall,myGrid; long long hz=0; };            // on, off: seconds since 1970
std::string heartbeat(const std::string& id,const std::string& version);
std::string status(const std::string& id,const Status& s);
std::string decode(const std::string& id,const Decode& d,bool isNew=true);
std::string clear(const std::string& id);
std::string logged(const std::string& id,const Qso& q);
std::string loggedAdif(const std::string& id,const std::string& record);  // record: without <EOR>
std::string close(const std::string& id);
struct In { int type=-1; std::string id; bool autoOnly=false; Decode d; }; // autoOnly for HALT, d for REPLY
bool parse(const std::string& packet,In& m);                                 // false: not such a message, or damaged
} }
