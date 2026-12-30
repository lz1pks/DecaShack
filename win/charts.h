// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Two windows of the contact data: speed against SNR, and the course of one contact. They only show.
#pragma once
#include "../core/chart.h"
struct ChartLook { HINSTANCE inst; int dpi; HFONT normal,bold; };
void chartLook(const ChartLook& k);
void chartOpen(HWND owner,const std::vector<deca::Contact>& c,const std::vector<int>& ix);  // the contacts shown in the list
void chartUpdate(const std::vector<deca::Contact>& c,const std::vector<int>& ix);           // the list changed; nothing happens if the window is closed
void courseOpen(HWND owner,const deca::Contact& c);
