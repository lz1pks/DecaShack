// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// The mark on the character being sent: another character at place i must change the signal from the time given for place i on, not before and not later than the next one.
#include "../core/cw.h"
#include "../core/olivia.h"
#include "../core/psk31.h"
#include "../core/rtty.h"
#include <cmath>
#include <cstdio>
#include <functional>
using namespace deca; typedef std::string S; typedef std::vector<size_t> V;
static int bad=0; static void ck(bool ok,const S& n){ if(!ok){ bad++; printf("FAIL %s\n",n.c_str()); } }
int main(){
  struct M{ const char* n; std::function<std::vector<float>(const S&,V*)> f; size_t early,late; double tol; bool block; }; std::vector<M> ms={ // early, late: allowed difference in samples
    {"PSK31",[](const S& t,V* a){ return psk31Encode(t,1500,a); },2,384*10,1e-4,false},
    {"RTTY",[](const S& t,V* a){ return rttyEncode(t,1500,true,a); },2,2000*3,1e-4,false},
    {"CW",[](const S& t,V* a){ return cwEncode(t,700,20,a); },2,720*22,1e-4,false}};
  for(int k=0;k<OLIVIA_KINDS;k++) ms.push_back({"Olivia",[k](const S& t,V* a){ return oliviaEncode(t,1500,k,false,a); },0,0,0.1,true});
  const S t="CQ DE LZ1AAA 599 TU 73 K"; int kind=0;
  for(auto& m:ms){ V a; auto w=m.f(t,&a); S n=m.n; ck(a.size()==t.size()+1,n+" size"); if(a.size()!=t.size()+1) continue; ck(a[0]>0||n=="CW",n+" begins after the lead"); ck(a.back()<=w.size(),n+" end"); for(size_t i=0;i<t.size();i++) ck(m.block?a[i]<=a[i+1]:a[i]<a[i+1],n+" order");
    size_t e=m.early,l=m.late; if(m.block){ auto& o=oliviaKind(kind++); e=l=(size_t)(12000*o.tones/o.width); l*=8; }
    for(size_t i=0;i<t.size();i++){ if(t[i]==' ') continue; S u=t; u[i]=t[i]=='E'?'T':'E'; auto x=m.f(u,nullptr); size_t d=0; while(d<w.size()&&d<x.size()&&fabs(w[d]-x[d])<=m.tol) d++; ck(d+e>=a[i]&&d<=a[i]+l,n+" place "+std::to_string(i)+": differs at "+std::to_string(d)+", expected "+std::to_string(a[i])); }
    auto z=m.f(t,nullptr); ck(z==w,n+" same signal"); }
  { V a; cwEncode("A <AR> B",700,20,&a); ck(a.size()==9&&a[2]==a[5]&&a[6]>a[5]&&a[1]>a[0]&&a[2]>a[1]&&a[7]>a[6],"prosign goes out as one"); cwEncode("<XX>A\n~",700,20,&a); ck(a.size()==8&&a[4]==0&&a[7]>=a[5],"left out characters"); cwEncode(" A",700,20,&a); ck(a.size()==3&&a[0]==0,"leading space"); cwEncode("",700,20,&a); ck(a.size()==1,"empty"); }
  puts(bad?"FAILED":"send: all ok"); return bad!=0; }
