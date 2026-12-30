// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Numbers behind the charts of the contact data: speed against SNR, and the scale of an axis.
#pragma once
#include "contacts.h"
namespace deca {
enum ChartSpeed { CS_STEPS=0,CS_HIGH,CS_AVG,CS_LOW,CS_COUNT }; extern const char* const SPEED_NAME[CS_COUNT]; // CS_STEPS: every piece of what the other station sent, with the SNR of that piece
struct ChartPoint { double snr,bps; int contact; double at; std::string type; }; // at: seconds from the start of the contact, -1 = the whole contact
std::vector<ChartPoint> chartPoints(const std::vector<Contact>& c,const std::vector<int>& ix,const std::string& mode,int speed);
struct ChartMean { double snr,bps; int n; }; std::vector<ChartMean> chartMeans(const std::vector<ChartPoint>& p,const std::string& type); // for each 5 dB with at least 3 points; type "" = all
struct Axis { double lo=0,hi=1; bool log=false; std::vector<double> ticks; double place(double v) const; }; // place: 0 at lo, 1 at hi
Axis axisFor(double lo,double hi,int ticks,bool zero,bool mayLog);
}
