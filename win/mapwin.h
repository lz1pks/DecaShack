// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// World map window with the stations of this session. It only shows: nothing in it transmits or changes the log.
#pragma once
#include "../core/stations.h"
struct MapLook { HINSTANCE inst; int dpi; HFONT normal,bold; int* hideAfter; /* minutes, 0 = never; both belong to the settings */ bool* names; };
void mapOpen(HWND main,const MapLook& k,const deca::SessionMap* s);
void mapMe(const std::string& call,const std::string& grid); // own station
std::string mapTip(HWND under,POINT screen);                   // callsign and country at this place of the map
bool mapMessage(MSG& m);                                      // true: the message was for the map window and is done
