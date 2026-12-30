// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Frame-level simulation: phy_sim <channel 0-3> <level> <snr in 3 kHz> <frames> [nslots, 0 = most] [seed]
#include "../core/channel.h"
#include "../core/stork_phy.h"
#include <cstdio>
#include <cstdlib>
using namespace deca; using namespace deca::stork;
static bool chk(const std::vector<uint8_t>& b,void* c){ return b==*(std::vector<uint8_t>*)c; }
int main(int c,char**v){ int ch=atoi(v[1]),lv=atoi(v[2]); double snr=atof(v[3]); int N=atoi(v[4]); int ns=c>5&&atoi(v[5])?atoi(v[5]):LEVELS[lv].maxSlots; std::mt19937 g(7+lv*100+ch+(c>6?atoi(v[6])*10007:0)); int det=0,hdr=0,ok=0,fa=0; double sn=0,capm=0,itm=0; int nit=0;
 const Turbo& tc=Turbo::get(LEVELS[lv].K);
 for(int f=0;f<N;f++){ Header h; h.level=lv; h.nslots=ns; h.seq=f&3; std::vector<std::vector<uint8_t>> s(ns,std::vector<uint8_t>(slotBytes(lv))); for(auto&a:s)for(auto&b:a)b=(uint8_t)g();
  auto x=modulate(h,0x1234,s,{},false); std::vector<float> in(5000+g()%3000,0.f); in.insert(in.end(),x.begin(),x.end()); in.resize(in.size()+3000,0.f); std::vector<float> out(in.size());
  ChannelCfg cc=channelProfile(ch,snr); cc.freqOff=(double)(g()%100)-50+0.37; Channel C(cc,g()); C.process(in.data(),out.data(),(int)in.size());
  Receiver r; r.peakMode=false; r.setMasks(0x1234,0); r.onHeader=[&](const Header&x,uint16_t m){ det++; if(m==0x1234&&x.pack()==h.pack()) hdr++; else fa++; };
  r.onFrame=[&](Frame& F){ if(F.h.pack()!=h.pack()) return; sn+=F.snrDb; capm+=F.capacity[capClass(lv)]; for(int i=0;i<ns;i++){ std::vector<uint8_t> b(LEVELS[lv].K),d; for(int k=0;k<LEVELS[lv].K;k++) b[k]=(s[i][k>>3]>>(7-(k&7)))&1; std::vector<float> so; tc.accumulate(so,F.llr[i],0); int u; if(tc.decode(so,d,10,chk,&b,&u)) ok++; itm+=u; nit++; } };
  for(size_t i=0;i<out.size();i+=240) r.process(&out[i],(int)std::min<size_t>(240,out.size()-i)); }
 printf("ch%d L%-2d snr%6.1f hdr %3d/%d bad %d slots %4d/%d (%.2f) estSNR %.1f cap %.2f it %.1f gross %.0f bps\n",ch,lv,snr,hdr,N,fa,ok,N*ns,(double)ok/(N*ns),sn/std::max(1,hdr),capm/std::max(1,hdr),itm/std::max(1,nit),LEVELS[lv].K/(LEVELS[lv].slotSyms*(double)NSYM/FS)); }
