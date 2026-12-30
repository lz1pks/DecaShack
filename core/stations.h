// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Stations heard and worked since the program was started, and the world map they are shown on. No window code here, so it can be tested.
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>
namespace deca {
struct MapStation { std::string call,grid,country,mode; unsigned heard=0,worked=0; /* one bit per band of freqs.h, bit 31 = unknown band */ double last=0; std::map<int,double> at; /* last time per band bit */ unsigned since(double t) const { unsigned m=0; for(auto&a:at) if(a.second>=t) m|=1u<<a.first; return m; } bool located=false,exact=false; /* exact = from a locator, otherwise the middle of the country */ double lat=0,lon=0; };
std::string bandsText(unsigned bits); // "20m 40m"
class SessionMap { public: void add(const std::string& call,const std::string& grid,int band,const std::string& mode,double t,bool worked); const std::map<std::string,MapStation>& all() const { return s_; } unsigned version() const { return v_; } unsigned shownKey(double since) const; /* changes when a station or band becomes older than this, or is heard again */
private: std::map<std::string,MapStation> s_; unsigned v_=0; };
// Miller projection; the view wraps around at 180 degrees
struct MapView { double lon=0,y=0,scale=1; int w=1,h=1; // centre, pixels per degree of longitude, size
  static double fwd(double lat); static double inv(double y); double minScale() const { return w/360.0; } static double maxScale(){ return 120; }
  void clamp(); void world(double lon0); void toPix(double la,double lo,double& px,double& py) const; void toGeo(double px,double py,double& la,double& lo) const; void zoom(double px,double py,double f); void pan(double dx,double dy); void fit(const std::vector<std::pair<double,double>>& latlon); };
struct MapLabel { double x,y; int w; int prio; bool shown=false; int lx=0,ly=0; }; // point, text width; result: left top corner of the text
int placeLabels(std::vector<MapLabel>& v,int w,int h,int th);                       // higher prio first, never one over another. Returns how many had no room
struct GeoLine { std::vector<std::pair<int16_t,int16_t>> p; int16_t x0,y0,x1,y1; }; // 1/100 degree and the box around it
struct GeoMap { std::vector<std::vector<GeoLine>> land; std::vector<GeoLine> border; };
const GeoMap& geoMap(int level);                                                     // 0 coarse, 1 fine
}
