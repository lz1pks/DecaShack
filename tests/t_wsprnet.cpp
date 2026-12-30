// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Reports to WSPRnet: the fields as WSJT-X sends them, and the reading of the answers.
#include "../core/wsprnet.h"
#include <cstdio>
using namespace deca; typedef std::string S; static int bad=0,n=0; static void eq(const S& a,const S& b){ n++; if(a!=b){ bad++; printf("FAIL\n  %s\n  %s\n",a.c_str(),b.c_str()); } }
int main(){ NetSpot s; s.call="LZ2BBB"; s.grid="KN12"; s.snr=-21; s.dt=-0.34; s.drift=0; s.mhz=14.09709; s.dbm=37; s.slot=1362091380-1362091380%120; // 28 Feb 2013 22:42 UTC
  eq(wsprnetForm(s,"LZ1AAA","KN22AB",14.0956,"OmniSh 2.7"),"function=wspr&date=130228&time=2242&sig=-21&dt=-0.3&drift=0&tqrg=14.097090&tcall=LZ2BBB&tgrid=KN12&dbm=37&version=OmniSh%202.7&rcall=LZ1AAA&rgrid=KN22AB&rqrg=14.097100&mode=2");
  s.call="LZ2BBB/P"; s.grid=""; s.snr=5; s.dt=-0.04; s.drift=-0.6; s.dbm=0; s.slot=1798502400; // midnight, no locator
  eq(wsprnetForm(s,"LZ1AAA/M","KN22",0.1360,"a much too long name"),"function=wspr&date=261229&time=0000&sig=5&dt=0.0&drift=-1&tqrg=14.097090&tcall=LZ2BBB%2FP&tgrid=&dbm=0&version=a%20much%20too&rcall=LZ1AAA%2FM&rgrid=KN22&rqrg=0.137500&mode=2");
  auto a=[&](int st,const S& b,SpotAnswer w){ eq(std::to_string((int)wsprnetAnswer(st,b)),std::to_string((int)w)); }; a(200,"1 spot(s) added",SpotAnswer::ADDED); a(200,"<html>\n1 out of 1 spot(s) added</html>",SpotAnswer::ADDED); a(200,"Invalid data",SpotAnswer::REFUSED); a(200,"",SpotAnswer::REFUSED); a(503,"1 spot(s) added",SpotAnswer::RETRY); a(301,"",SpotAnswer::RETRY); a(0,"",SpotAnswer::RETRY);
  printf("wsprnet: %d checks, %d failed\n",n,bad); return bad!=0; }
