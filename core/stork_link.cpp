// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "stork_link.h"
#include "snr.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <zlib.h>
namespace deca { namespace stork {
enum { SC_IDLE=1, SC_TURN=2, SC_DISC=3, SC_DISCACK=4 };
static const char* AL=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/-";
std::vector<uint8_t> packCall(const std::string& c){ uint64_t v=0; for(int i=0;i<10;i++){ char ch=i<(int)c.size()?(char)toupper((unsigned char)c[i]):' '; const char* p=strchr(AL,ch); v=v*64+(p&&ch?p-AL:0); } std::vector<uint8_t> o(8); for(int i=7;i>=0;i--){ o[i]=(uint8_t)v; v>>=8; } return o; }
std::string unpackCall(const uint8_t* p){ uint64_t v=0; for(int i=0;i<8;i++) v=v<<8|p[i]; char b[11]; b[10]=0; for(int i=9;i>=0;i--){ int k=v&63; b[i]=k<39?AL[k]:' '; v>>=6; } std::string s=b; while(!s.empty()&&s.back()==' ') s.pop_back(); return s; }
std::string safeFileName(const std::string& n){ size_t p=n.find_last_of("/\\:"); std::string s=p==std::string::npos?n:n.substr(p+1),o; for(unsigned char c:s) o+=(c<32||strchr("<>:\"/\\|?*",c))?'_':(char)c; while(!o.empty()&&(o.back()=='.'||o.back()==' ')) o.pop_back(); size_t f=o.find_first_not_of('.'); o=f==std::string::npos?"":o.substr(f); if(o.size()>120) o=o.substr(o.size()-120);
  std::string b=o.substr(0,o.find('.')); for(auto&c:b) c=(char)toupper((unsigned char)c); if(b=="CON"||b=="PRN"||b=="AUX"||b=="NUL"||(b.size()==4&&(b.substr(0,3)=="COM"||b.substr(0,3)=="LPT")&&isdigit((unsigned char)b[3]))) o="_"+o; return o.empty()?"received.bin":o; }
Link::Link(const std::string& c,uint32_t seed):my_(c),rng_(seed){ rx_.onHeader=[this](const Header& h,uint16_t m){ onHdr(h,m); }; rx_.onFrame=[this](Frame& f){ onFrm(f); }; rx_.setMasks(0,0); }
void Link::setState(State s){ if(s!=st_){ st_=s; if(onState) onState(s); } }
size_t Link::queued() const { size_t n=q_.size()-qh_; for(auto&s:out_) n+=s.data.size(); return n; }
double Link::ackWait() const { return NLEAD*NSYM/(double)FS+2*turnDelay+ackExtra; }
double Link::rate(std::vector<std::pair<double,size_t>>& h){ while(!h.empty()&&h.front().first<now_-60) h.erase(h.begin()); size_t s=0; for(auto&x:h)s+=x.second; double span=h.empty()?1:std::max(1.0,now_-h.front().first); return s*8/span*clock; }
// slot = offset(2) | length(2) | data | pad | crc24(3) ; crc is offset by the session id so foreign frames never pass
std::vector<uint8_t> Link::seal(uint32_t off,const std::vector<uint8_t>& d,int cap,uint16_t mask) const { std::vector<uint8_t> b(cap,0); b[0]=(uint8_t)(off>>8); b[1]=(uint8_t)off; b[2]=(uint8_t)(d.size()>>8|(F_->fm?(off>>16&7)<<5:0)); b[3]=(uint8_t)d.size(); std::copy(d.begin(),d.end(),b.begin()+4); Xorshift32 r(77); for(size_t i=4+d.size();i<b.size()-3;i++) b[i]=(uint8_t)(r.next()>>13); uint32_t c=crc24(b.data(),cap-3)^((uint32_t)mask*0x101u&0xFFFFFF); b[cap-3]=(uint8_t)(c>>16); b[cap-2]=(uint8_t)(c>>8); b[cap-1]=(uint8_t)c; return b; }
static bool unseal(const std::vector<uint8_t>& bits,void* ctx){ uint16_t mask=*(uint16_t*)ctx; int cap=(int)bits.size()/8; std::vector<uint8_t> b(cap); for(size_t i=0;i<bits.size();i++) b[i>>3]=(uint8_t)(b[i>>3]<<1|bits[i]); uint32_t c=crc24(b.data(),cap-3)^((uint32_t)mask*0x101u&0xFFFFFF); return b[cap-3]==(uint8_t)(c>>16)&&b[cap-2]==(uint8_t)(c>>8)&&b[cap-1]==(uint8_t)c&&(((b[2]&31)<<8|b[3])<=cap-7); }
static std::vector<uint8_t> toBytes(const std::vector<uint8_t>& bits){ std::vector<uint8_t> b(bits.size()/8); for(size_t i=0;i<bits.size();i++) b[i>>3]=(uint8_t)(b[i>>3]<<1|bits[i]); return b; }

void Link::rx(const float* x,int n,bool tx){ now_+=n/(double)FS; if(!tx){ rx_.peakMode=peakNorm; rx_.v1Peer=!peer2_; rx_.process(x,n); }
  if(txing_) return;
  if(deadline_>=0&&now_>=deadline_&&txAt_<0){ if(rx_.busy()&&now_<deadline_+1.2) return; deadline_=-1; timeout(); }
  if((st_==IRS)&&now_-lastHeard_>90) endSession("link timed out"); }
bool Link::pollTx(std::vector<float>& w){ if(txing_||txAt_<0||now_<txAt_) return false; txAt_=-1; w.swap(wave_); wave_.clear(); txing_=true; return true; }
void Link::txDone(){ txing_=false; rx_.reset(); auto f=afterTx_; afterTx_=nullptr; if(f) f(); }
void Link::send(const Header& h,uint16_t mask,const std::vector<std::vector<uint8_t>>& s,const std::vector<int>& rv,double d,std::function<void()> after){ wave_=modulate(h,mask,s,rv,peakNorm,*F_); txAt_=now_+d; deadline_=-1; afterTx_=after; if(h.type==FT_DATA) stats.framesTx++; }
void Link::sendShort(int code,uint16_t mask,double d,std::function<void()> after){ Header h; h.type=FT_SHORT; h.code=code; send(h,mask,{}, {},d,after); }
void Link::sendAck(int bitmap,int seq){ Header h; bool brk=queued()>0||wantDisc_; h.type=brk?FT_ACKBRK:FT_ACK; h.bitmap=bitmap; h.seq=seq&1; h.level=recForPeer_; send(h,sid_,{},{},turnDelay,nullptr); }

// ---------------------------------------------------------------- connection control
bool Link::connect(const std::string& to){ if(st_!=IDLE||my_.empty()||to.empty()) return false; peer_=to; for(auto&c:peer_) c=(char)toupper((unsigned char)c); nonce_=(uint16_t)(rng_.next()>>8); conTries_=0; wantDisc_=false; setState(CONNECTING); sendCon(); return true; }
static uint16_t mkSid(const std::string& a,const std::string& b,uint16_t n){ std::string s=a+">"+b+":"+std::to_string(n); uint16_t v=(uint16_t)crc32((const uint8_t*)s.data(),s.size()); return v?v:1; }
void Link::sendCon(){ std::vector<uint8_t> p={1,(uint8_t)F_->version}; auto a=packCall(my_),b=packCall(peer_); p.insert(p.end(),a.begin(),a.end()); p.insert(p.end(),b.begin(),b.end()); p.push_back((uint8_t)(nonce_>>8)); p.push_back((uint8_t)nonce_);
  Header h; h.type=FT_DATA; h.ctrl=true; h.level=conTries_<2?1:0; sid_=mkSid(unpackCall(a.data()),unpackCall(b.data()),nonce_); rx_.setMasks(sid_,0); conTries_++; log("Calling "+peer_+" ("+std::to_string(conTries_)+")");
  int lv=h.level; send(h,0,{seal(0,p,slotBytes(lv,*F_),0)},{},0.05,[this,lv]{ aw_=CONACK; deadline_=now_+frameSeconds(lv,1,*F_)+2*turnDelay+ackExtra+1.0; }); }
void Link::startSession(State s){ txFrom_=rxFrom_=-1; q_.clear(); qh_=0; out_.clear(); sndOff_=sentTo_=0; lvl_=4; seq_=0; fresh_=true; tries_=0; rSeq_=-1; rs_.clear(); rcvNext_=0; ooo_.clear(); in_.clear(); wantDisc_=false; aw_=NONE; deadline_=-1; for(double&m:marg_) m=0; hist_.clear(); good_=0; toneAdj_=1; recForPeer_=4; idleGap_=2; stats=LinkStats(); txHist_.clear(); rxHist_.clear(); lastHeard_=now_; rx_.setMasks(sid_,0); setState(s); log("Connected to "+peer_); }
void Link::endSession(const std::string& why){ log("Disconnected: "+why); oldSid_=sid_; oldSidT_=now_; sid_=0; aw_=NONE; deadline_=-1; out_.clear(); q_.clear(); qh_=0; wantDisc_=false; rx_.setMasks(0,oldSid_); setState(IDLE); }
void Link::disconnect(){ if(st_==CONNECTING){ abort(); return; } if(st_==ISS||st_==IRS){ wantDisc_=true; kick(); } }
void Link::abort(){ if(st_==IDLE) return; uint16_t s=sid_; bool was=st_!=CONNECTING; if(!txing_){ txAt_=-1; } endSession("aborted"); if(was&&!txing_) sendShort(SC_DISC,s,0.05,nullptr); }
void Link::kick(){ if(st_==ISS&&!txing_&&txAt_<0&&aw_==NONE) issNext(0.02); }
static std::vector<uint8_t> record(char type,const std::vector<uint8_t>& raw){ uLongf cl=compressBound((uLong)raw.size()); std::vector<uint8_t> z(cl); bool ok=compress2(z.data(),&cl,raw.data(),(uLong)raw.size(),9)==Z_OK&&cl<raw.size(); z.resize(cl); const auto& b=ok?z:raw; std::vector<uint8_t> o={0xA5,(uint8_t)type,(uint8_t)(ok?1:0)}; auto p4=[&](uint32_t v){ for(int i=3;i>=0;i--) o.push_back((uint8_t)(v>>(8*i))); }; p4((uint32_t)raw.size()); p4((uint32_t)b.size()); p4(crc32(raw.data(),raw.size())); o.insert(o.end(),b.begin(),b.end()); return o; }
bool Link::sendText(const std::string& t){ if((st_!=ISS&&st_!=IRS)||t.empty()) return false; auto r=record('T',std::vector<uint8_t>(t.begin(),t.end())); q_.insert(q_.end(),r.begin(),r.end()); kick(); return true; }
bool Link::sendFile(const std::string& n,const std::vector<uint8_t>& d){ if((st_!=ISS&&st_!=IRS)||d.size()>(16u<<20)) return false; std::string s=safeFileName(n); std::vector<uint8_t> b={(uint8_t)s.size()}; b.insert(b.end(),s.begin(),s.end()); b.insert(b.end(),d.begin(),d.end()); auto r=record('F',b); q_.insert(q_.end(),r.begin(),r.end()); kick(); return true; }
bool Link::broadcast(const std::string& t){ if(st_!=IDLE||txing_||txAt_>=0||my_.empty()) return false; const int L=2,CH=slotBytes(L,*F_)-7-10; std::vector<std::string> parts; for(size_t i=0;i<t.size()&&parts.size()<2;i+=CH) parts.push_back(t.substr(i,CH)); if(parts.empty()||t.size()>(size_t)2*CH) return false;
  std::vector<std::vector<uint8_t>> s; auto c=packCall(my_); for(size_t i=0;i<parts.size();i++){ std::vector<uint8_t> p={3}; p.insert(p.end(),c.begin(),c.end()); p.push_back((uint8_t)(i<<4|parts.size())); p.insert(p.end(),parts[i].begin(),parts[i].end()); s.push_back(seal(0,p,slotBytes(L,*F_),0)); }
  Header h; h.type=FT_DATA; h.ctrl=true; h.level=L; h.nslots=(int)s.size(); send(h,0,s,{},0.05,nullptr); return true; }

// ---------------------------------------------------------------- sending station
void Link::requeue(){ if(out_.empty()) return; std::sort(out_.begin(),out_.end(),[](const Slot&a,const Slot&b){return a.off<b.off;}); /* unacked data keeps its offsets; slots are re-cut in issFrame */ fresh_=true; }
void Link::issNext(double d){
  if(out_.empty()&&q_.size()==qh_){
    if(wantDisc_){ setState(DISCONNECTING); tries_=0; sendShort(SC_DISC,sid_,d,[this]{ aw_=DISCACK; deadline_=now_+ackWait(); }); return; }
    aw_=NONE; deadline_=now_+idleGap_; return; }
  issFrame(d,false); }
void Link::issFrame(double d,bool repeat){
  if(!repeat){ rep_=0; seq_=(seq_+1)&3; int cap=slotBytes(lvl_,*F_)-7,mx=F_->lv[lvl_].maxSlots;
    if(fresh_){ // re-cut outstanding data for this level
      std::vector<Slot> old; old.swap(out_); for(auto&s:old) for(size_t i=0;i<s.data.size();i+=cap){ Slot t; t.off=s.off+(uint32_t)i; t.data.assign(s.data.begin()+i,s.data.begin()+std::min(s.data.size(),i+cap)); out_.push_back(t); } }
    uint32_t base=out_.empty()?sndOff_:out_[0].off; for(auto&s:out_) base=std::min(base,s.off);
    while(!(hold_&&!out_.empty()&&!fresh_)&&(int)out_.size()<mx&&qh_<q_.size()&&sndOff_-base<(uint32_t)(F_->fm?120000:30000)-cap){ Slot t; t.off=sndOff_; size_t k=std::min<size_t>(cap,q_.size()-qh_); t.data.assign(q_.begin()+qh_,q_.begin()+qh_+k); qh_+=k; sndOff_+=(uint32_t)k; out_.push_back(t); }
    if(qh_>65536){ q_.erase(q_.begin(),q_.begin()+qh_); qh_=0; }
    n_=1; while(n_<(int)out_.size()&&n_<mx) n_*=2; }
  else rep_++;
  Header h; h.type=FT_DATA; h.level=lvl_; h.nslots=n_; h.seq=seq_; h.rv=fresh_&&!repeat?3:fresh_?2:repeat?1:0; // 3/2 = fresh soft buffers, all slots rv0
  static const int RV[4]={0,2,3,1}; std::vector<std::vector<uint8_t>> s; std::vector<int> rv;
  for(int i=0;i<n_;i++){ if(i<(int)out_.size()){ if(!repeat){ if(fresh_) out_[i].sent=0; out_[i].sent++; } s.push_back(seal(out_[i].off,out_[i].data,slotBytes(lvl_,*F_),sid_)); rv.push_back(RV[(out_[i].sent-1)&3]); } else { s.push_back(seal(sndOff_,{},slotBytes(lvl_,*F_),sid_)); rv.push_back(0); } }
  { uint32_t to=sentTo_; for(int i=0;i<n_&&i<(int)out_.size();i++){ stats.blkTx++; if((int32_t)(out_[i].off-sentTo_)<0) stats.blkRep++; uint32_t e=out_[i].off+(uint32_t)out_[i].data.size(); if((int32_t)(e-to)>0) to=e; } sentTo_=to; }
  stats.txLevel=lvl_; if(txFrom_<0||out_.empty()) txFrom_=now_+d; send(h,sid_,s,rv,d,[this]{ aw_=ACK_DATA; deadline_=now_+ackWait(); });
}
void Link::onAck(const Header& h){
  if(aw_==ACK_DATA){ if((h.seq&1)!=(seq_&1)) return; std::vector<Slot> keep; size_t acked=0; int bad=0; for(size_t i=0;i<out_.size();i++){ if((int)i<n_&&(h.bitmap>>i&1)) acked+=out_[i].data.size(); else{ keep.push_back(out_[i]); if((int)i<n_) bad++; } }
    out_.swap(keep); stats.bytesAcked+=acked; txHist_.push_back({now_-frameSeconds(lvl_,n_,*F_)-1.5,acked}); stats.txBps=rate(txHist_); if(acked){ if(onFlow&&txFrom_>=0) onFlow(true,(now_-txFrom_)/clock,acked); txFrom_=-1; } tries_=0; int rec=usable(std::min(h.level,maxLevel)); fresh_=false; idleGap_=2; hold_=rec<lvl_; // told to slow down: repeat what is outstanding, add nothing new at this speed

    if(bad==0||out_.empty()){ if(rec!=lvl_){ lvl_=rec; fresh_=true; } if(out_.empty()) fresh_=true; }
    else{ bool many=false; for(auto&s:out_) if(s.sent>=4) many=true; if(rec<lvl_-1||(acked==0&&rec<lvl_)||many){ lvl_=many&&rec>=lvl_?usable(std::max(0,lvl_-1)):rec; requeue(); } } }
  else if(aw_!=ACK_IDLE) return;
  else { lvl_=usable(std::min(h.level,maxLevel)); fresh_=true; idleGap_=std::min(8.0,idleGap_*1.5); tries_=0; }
  aw_=NONE; deadline_=-1;
  if(h.type==FT_ACKBRK&&out_.empty()){ tries_=0; setState(IRS); rSeq_=-1; sendShort(SC_TURN,sid_,turnDelay,[this]{ aw_=TURNED; deadline_=now_+ackWait()+0.4; }); return; }
  issNext(turnDelay); }
void Link::timeout(){
  double jit=0.02+(rng_.next()%300)/1000.0;
  if(st_==CONNECTING){ if(conTries_>=6) endSession("no answer from "+peer_); else sendCon(); return; }
  if(st_==DISCONNECTING){ if(++tries_>=4){ endSession("closed (no confirmation)"); return; } sendShort(SC_DISC,sid_,jit,[this]{ aw_=DISCACK; deadline_=now_+ackWait(); }); return; }
  if(st_==IRS&&aw_==TURNED){ if(++tries_>=10){ endSession("link lost"); return; } sendShort(SC_TURN,sid_,jit,[this]{ aw_=TURNED; deadline_=now_+ackWait()+0.4; }); return; }
  if(st_!=ISS) return;
  if(aw_==NONE){ if(out_.empty()&&q_.size()==qh_&&!wantDisc_) sendShort(SC_IDLE,sid_,0.02,[this]{ aw_=ACK_IDLE; deadline_=now_+ackWait(); }); else issNext(0.02); return; }
  stats.timeouts++; if(++tries_>=12){ endSession("link lost"); return; }
  if(aw_==ACK_IDLE){ sendShort(SC_IDLE,sid_,jit,[this]{ aw_=ACK_IDLE; deadline_=now_+ackWait(); }); return; }
  if(tries_%2==0&&lvl_>0){ lvl_=usable(std::max(0,lvl_-(tries_>=4?3:2))); requeue(); issFrame(jit,false); } else issFrame(jit,true); }

// ---------------------------------------------------------------- receiving station
void Link::onHdr(const Header& h,uint16_t m){ if(m!=sid_||!sid_) return; lastHeard_=now_; if(st_==IRS&&aw_==TURNED&&((h.type==FT_DATA)||(h.type==FT_SHORT&&h.code!=SC_TURN))){ aw_=NONE; deadline_=-1; tries_=0; } }
void Link::onFrm(Frame& f){
  stats.framesRx++; stats.snrDb=f.snrDb; stats.snr25=(float)snr2500(f.snrDb-(peakNorm&&f.h.hasPayload()?F_->pw[!peer2_][f.h.level]:0.f)+10*std::log10(clock)); stats.freqOff=f.freqOff; const Header& h=f.h;
  if(!f.constel.empty()&&onConstellation) onConstellation(f.constel);
  if(txAt_>=0&&h.type!=FT_DATA&&h.type!=FT_SHORT) return;
  if(h.type==FT_DATA&&h.ctrl){ uint16_t mk=f.mask; const Turbo& tc=Turbo::get(F_->lv[h.level].K); for(auto&l:f.llr){ std::vector<float> s; tc.accumulate(s,l,0); std::vector<uint8_t> b; if(tc.decode(s,b,10,unseal,&mk)){ auto y=toBytes(b); int n=(y[2]&31)<<8|y[3]; ctrl(std::vector<uint8_t>(y.begin()+4,y.begin()+4+n),f); } } return; }
  if(f.mask==oldSid_&&oldSid_&&f.mask!=sid_&&now_-oldSidT_<60){ if(st_==IDLE&&h.type==FT_SHORT&&h.code==SC_DISC) sendShort(SC_DISCACK,oldSid_,turnDelay,nullptr); else if(st_==IDLE&&h.type!=FT_ACK&&h.type!=FT_ACKBRK&&!(h.type==FT_SHORT&&h.code==SC_DISCACK)) sendShort(SC_DISC,oldSid_,turnDelay,nullptr); return; }
  if(!sid_||f.mask!=sid_) return;
  if(h.type==FT_ACK||h.type==FT_ACKBRK){ if(st_==ISS) onAck(h); return; }
  if(h.type==FT_SHORT){
    if(h.code==SC_DISC){ uint16_t s=sid_; endSession("by "+peer_); sendShort(SC_DISCACK,s,turnDelay,nullptr); }
    else if(h.code==SC_DISCACK&&st_==DISCONNECTING) endSession("link closed");
    else if(h.code==SC_IDLE&&st_==IRS) sendAck(0xFF,0);
    else if(h.code==SC_TURN){ if(st_==IRS){ setState(ISS); aw_=NONE; tries_=0; fresh_=true; lvl_=usable(std::min(lvl_,maxLevel)); issNext(turnDelay); if(txAt_<0) sendShort(SC_IDLE,sid_,turnDelay,[this]{ aw_=ACK_IDLE; deadline_=now_+ackWait(); }); }
      else if(st_==ISS&&!txing_&&txAt_<0){ if(aw_==ACK_DATA) issFrame(turnDelay,true); else sendShort(SC_IDLE,sid_,turnDelay,[this]{ aw_=ACK_IDLE; deadline_=now_+ackWait(); }); } }
    return; }
  if(st_==IRS) dataFrame(f); }
void Link::ctrl(const std::vector<uint8_t>& p,Frame& f){ if(p.empty()) return;
  if(p[0]==1&&p.size()>=20&&f.mask==0){ std::string a=unpackCall(&p[2]),b=unpackCall(&p[10]); uint16_t nn=(uint16_t)(p[18]<<8|p[19]); if(b!=unpackCall(packCall(my_).data())) { log(a+" is calling "+b); return; }
    if(p[1]<F_->version&&F_->fm){ log(a+" uses an older Stork FM: both stations need the same program version"); return; }
    uint16_t s=mkSid(a,b,nn); if(st_==IRS&&s==sid_){} else if(st_==IDLE&&acceptCalls){ peer_=a; sid_=s; startSession(IRS); peer2_=p[1]>=2; } else return;
    updateRec(f,0,0); Header h; h.type=FT_DATA; h.ctrl=true; h.level=f.h.level; std::vector<uint8_t> r={2,(uint8_t)F_->lv[recForPeer_].wire,(uint8_t)F_->version}; send(h,sid_,{seal(0,r,slotBytes(h.level,*F_),sid_)},{},turnDelay,nullptr); return; }
  if(p[0]==2&&p.size()>=2&&st_==CONNECTING&&f.mask==sid_){ if(F_->fm&&(p.size()<3||p[2]<F_->version)){ endSession(peer_+" uses an older Stork FM: both stations need the same program version"); return; } startSession(ISS); peer2_=p.size()>2&&p[2]>=2; lvl_=usable(std::min(levelOfWire(p[1]&15,*F_),maxLevel)); idleGap_=1; issNext(turnDelay); if(txAt_<0) sendShort(SC_IDLE,sid_,turnDelay,[this]{ aw_=ACK_IDLE; deadline_=now_+ackWait(); }); return; }
  if(p[0]==3&&p.size()>10&&f.mask==0){ std::string a=unpackCall(&p[1]); int i=p[9]>>4,n=p[9]&15; auto&m=bc_[a]; if(i==0) m.clear(); m[i]=std::string(p.begin()+10,p.end()); if((int)m.size()==n||i==n-1){ std::string t; for(auto&x:m) t+=x.second; m.clear(); if(onText) onText(a,t,true); } } }
void Link::updateRec(const Frame& f,int first,int firstOk){
  // A block decodes once the information collected for it, over one or more transmissions, exceeds what it carries. The capacity of
  // the last frames therefore tells how often each speed would have to repeat; the speed that delivers most is recommended.
  const int L=f.h.level; auto pw=[&](int l){ return peakNorm?F_->pw[!peer2_][l]:0.f; };
  // capacity that OFDM would have had at the strength of this frame; weak signals lose more, because the channel is harder to learn
  CapRec r; r.fsk=f.snrDb-pw(L); r.tone=!F_->lv[L].bits; auto guess=[&](int m){ double g=std::pow(10,(r.fsk-F_->snrOff-1.0+pw(F_->capref[m]))/10); g*=g/(g+0.12); double x=std::log2(1+0.8/(1/g+std::pow(10,-F_->sdr[!peer2_][F_->capref[m]]/10))),mx=F_->lv[F_->capref[m]].bits; return std::pow(std::pow(1/std::max(x,1e-3),6)+std::pow(1/mx,6),-1/6.0); };
  for(int m=0;m<F_->ncap;m++) r.cap[m]=r.tone?(float)guess(m):f.capacity[m];
  if(r.tone) toneAdj_+=0.03*(1-toneAdj_); else toneAdj_+=0.5*(std::min(1.3,r.cap[0]/guess(0))-toneAdj_); // how good such guesses were
  auto info=[&](int l){ return F_->lv[l].K*(double)F_->lv[l].bits/slotBits(l,*F_); }; auto need=[&](int l){ return info(l)*(F_->need[l]+marg_[l]); }; auto lgs=[](double x){ return 1/(1+std::exp(-x)); };
  static const double FT[3]={-13.5,-12.0,-8.5}; // 32-FSK: SNR for most blocks, between steady and fading
  if(first>0){ double p=L<3?lgs((r.fsk-FT[L]-3*marg_[L])/0.7):lgs((r.cap[capClass(L,*F_)]/need(L)-1)/(L<5?0.06:0.03)),e=p-firstOk/(double)first; // compare with what really happened and correct
    for(int l=0;l<NLEVELS;l++) if((l<3)==(L<3)){ int d=abs(l-L); marg_[l]=std::max(L<3?-0.8:-0.25,std::min(L<3?1.0:0.6,marg_[l]+(L<3?4:1)*e*(F_->fm?5:1)*(d==0?0.10:d==1?0.05:0.02))); } }
  if(firstOk<first) good_=firstOk*2<first?-5:0; else if(first>0) good_++;
  hist_.push_back(r); if(hist_.size()>14) hist_.erase(hist_.begin());
  double wt=0,mean[NCAPMAX]={0}; { double w=1; for(size_t i=hist_.size();i-->0;w*=0.85){ wt+=w; for(int m=0;m<F_->ncap;m++) mean[m]+=w*hist_[i].cap[m]*(hist_[i].tone?toneAdj_:1); } for(double&m:mean) m/=wt; }
  double bg=-1; int best=0; for(int l=0;l<NLEVELS;l++){ if(!peer2_&&F_->lv[l].wire>=WIRE_V1) continue; const int n=F_->lv[l].maxSlots; double net=n*(slotBytes(l,*F_)-7)*8/(frameSeconds(l,n,*F_)+NLEAD*NSYM/(double)FS+2*turnDelay+0.6),tau=0,pa=0,w=1;
    for(size_t i=hist_.size();i-->0;w*=0.85){ double p,more; if(l<3){ double d=hist_[i].fsk-FT[l]-3*marg_[l]; p=lgs(d/0.7); more=std::pow(10,std::max(0.0,-d)/6); } else { double c=hist_[i].cap[capClass(l,*F_)]*(hist_[i].tone?toneAdj_:1),nd=need(l); p=lgs((c/nd-1+(good_>=3&&l>recForPeer_&&c>0.96*nd?0.05:0))/(l<5?0.06:0.03)); /* three clean frames: worth trying a slightly faster one */  double x=(nd-c)/std::max(1e-3,0.85*mean[capClass(l,*F_)]); more=x<=1?1:x+0.5; } tau+=w*(1+(1-p)*more); pa+=w*p; }
    tau/=wt; double g=net/tau; if(tau>2.6) g*=2.6/tau; g*=0.88+0.12*pa/wt; if(l==recForPeer_&&good_<3) g*=1.05; // between equals the one that repeats less
     if(g>bg){ bg=g; best=l; } }
  recForPeer_=best; }
void Link::dataFrame(Frame& f){
  const Header& h=f.h; int n=h.nslots; static const int RV[4]={0,2,3,1};
  bool same=h.seq==rSeq_&&h.level==rLvl_&&n==rN_&&(h.rv==1||h.rv==2), next=h.rv==0&&rSeq_>=0&&h.seq==((rSeq_+1)&3)&&h.level==rLvl_;
  if(same){} else if(next){ std::vector<RS> c; for(auto&r:rs_) if(!r.ok) c.push_back(r); c.resize(n); for(auto&r:c) r.cnt++; rs_.swap(c); }
  else { rs_.assign(n,RS()); for(auto&r:rs_) r.cnt=1; }
  rSeq_=h.seq; rLvl_=h.level; rN_=n; stats.rxLevel=h.level; int bm=0,first=0,firstOk=0; const Turbo& tc=Turbo::get(F_->lv[h.level].K);
  for(int i=0;i<n;i++){ RS& r=rs_[i]; if(!r.ok){ int rv=RV[(std::max(1,r.cnt)-1)&3]; std::vector<float> solo; tc.accumulate(solo,f.llr[i],rv); if(r.soft.empty()) r.soft=solo; else for(size_t k=0;k<solo.size();k++) r.soft[k]+=solo[k]; std::vector<uint8_t> b; uint16_t m=sid_; bool ok=tc.decode(r.soft,b,10,unseal,&m); if(!ok&&r.cnt>1) ok=tc.decode(solo,b,8,unseal,&m);
      if(ok){ r.ok=true; stats.slotsOk++; auto y=toBytes(b); int len=(y[2]&31)<<8|y[3]; if(len){ stats.blkRx++; int32_t dlt=F_->fm?(int32_t)((((uint32_t)(y[2]>>5)<<16|(uint32_t)y[0]<<8|y[1])-rcvNext_)<<13)>>13:(int16_t)((y[0]<<8|y[1])-(rcvNext_&0xFFFF)); long long off=(long long)rcvNext_+dlt; if(off+len>(long long)rcvNext_&&off>=0) { auto& e=ooo_[(uint32_t)off]; if((int)e.size()<len) e.assign(y.begin()+4,y.begin()+4+len); } } } else { stats.slotsBad++; stats.blkRx++; stats.blkBad++; } if(r.cnt==1){ first++; firstOk+=r.ok; } }
    if(r.ok) bm|=1<<i; }
  size_t got=0; while(!ooo_.empty()&&ooo_.begin()->first<=rcvNext_){ auto it=ooo_.begin(); uint32_t skip=rcvNext_-it->first; if(skip<it->second.size()){ std::vector<uint8_t> d(it->second.begin()+skip,it->second.end()); rcvNext_+=(uint32_t)d.size(); got+=d.size(); ooo_.erase(it); deliver(d.data(),d.size()); } else ooo_.erase(it); }
  stats.bytesRcvd+=got; rxHist_.push_back({now_-frameSeconds(h.level,n,*F_)-1.5,got}); stats.rxBps=rate(rxHist_); { double b=now_-frameSeconds(h.level,n,*F_); if(rxFrom_<0||now_-rxFrom_>60) rxFrom_=b; if(got){ if(onFlow) onFlow(false,(now_-rxFrom_)/clock,got); rxFrom_=-1; } } updateRec(f,first,firstOk);
  if(st_==IRS) sendAck(bm,h.seq); }
void Link::deliver(const uint8_t* d,size_t n){ if(onRaw){ onRaw(d,n); return; } in_.insert(in_.end(),d,d+n); records(); }
void Link::records(){ auto g4=[&](size_t o){ return (uint32_t)in_[o]<<24|(uint32_t)in_[o+1]<<16|(uint32_t)in_[o+2]<<8|in_[o+3]; };
  while(in_.size()>=15){ uint32_t raw=g4(3),enc=g4(7),crc=g4(11); if(in_[0]!=0xA5||(in_[1]!='T'&&in_[1]!='F')||raw>(17u<<20)||enc>raw||in_[2]>1){ log("Corrupt data from peer - link closed"); in_.clear(); wantDisc_=true; return; }
    if(in_.size()<15+(size_t)enc){ if(onRxProgress) onRxProgress(in_[1]=='F'?"file":"message",in_.size()-15,enc); return; }
    std::vector<uint8_t> b; bool ok=true; if(in_[2]){ b.resize(raw); uLongf l=raw; ok=uncompress(b.data(),&l,&in_[15],enc)==Z_OK&&l==raw; } else b.assign(in_.begin()+15,in_.begin()+15+enc); ok=ok&&b.size()==raw&&crc32(b.data(),b.size())==crc; char ty=(char)in_[1]; in_.erase(in_.begin(),in_.begin()+15+enc);
    if(!ok){ log("Checksum error in received item - discarded"); continue; }
    if(ty=='T'){ if(onText) onText(peer_,std::string(b.begin(),b.end()),false); } else if(!b.empty()&&b.size()>(size_t)b[0]){ std::string nm(b.begin()+1,b.begin()+1+b[0]); if(onRxProgress) onRxProgress("file",enc,enc); if(onFile) onFile(safeFileName(nm),std::vector<uint8_t>(b.begin()+1+b[0],b.end())); } } }
}}
