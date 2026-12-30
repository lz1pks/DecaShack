// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "../core/grid.h"
#include <cstdio>
using namespace deca; static int bad=0; static void ck(bool c,const char* w){ if(!c){ bad++; printf("FAIL %s\n",w); } }
static void path(const char* a,const char* b,double km,double deg){ double k=-1,d=-1; bool ok=gridPath(a,b,k,d)&&fabs(k-km)<0.1&&fabs(d-deg)<0.05; if(!ok){ bad++; printf("FAIL %s-%s: %.3f km %.3f deg, expected %.3f %.3f\n",a,b,k,d,km,deg); } }
int main(){ for(const char* g:{"KN22","kn22","KN12PQ","AA00","RR99XX","RR72"}) ck(isGrid(g),g); for(const char* g:{"RR73","rr73","SA00","KN2","KN222","KN22A","KN22ZZ","2KNN","","+12","73","LZ1A"}) ck(!isGrid(g),g);
  double la,lo; ck(gridPos("KN22",la,lo)&&la==42.5&&lo==25,"KN22 middle"); ck(gridPos("JN58TD",la,lo)&&fabs(la-48.14583)<1e-4&&fabs(lo-11.625)<1e-4,"JN58TD middle");
#include "grid_ref.inc"
  puts(bad?"GRID FAIL":"GRID PASS"); return bad!=0; }
