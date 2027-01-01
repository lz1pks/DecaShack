// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "turbo.h"
#include <emmintrin.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <mutex>
namespace deca {
uint32_t crc24(const uint8_t* d, size_t n){ uint32_t c=0xB704CE; while(n--){ c^=(uint32_t)*d++<<16; for(int i=0;i<8;i++){ c<<=1; if(c&0x1000000) c^=0x1864CFB; } } return c&0xFFFFFF; }
uint32_t crc32(const uint8_t* d, size_t n){ uint32_t c=~0u; while(n--){ c^=*d++; for(int i=0;i<8;i++) c=(c>>1)^(0xEDB88320u&(0u-(c&1))); } return ~c; }

static std::vector<int> sRandom(int K){
  // Deterministic S-random interleaver: candidates from xorshift32(K*2654435761+attempt).
  int S=std::min(60,(int)std::sqrt(K/2.0)*2/3); // the limit keeps the search short for the long blocks of Stork FM
  for(int attempt=0;;attempt++){
    if(attempt && attempt%8==0 && S>1) S--;
    Xorshift32 r((uint32_t)K*2654435761u+attempt);
    std::vector<int> pool(K),prev(K+1),next(K+1),out; /* positions 1..K, 0 = end of the list */ out.reserve(K);
    for(int i=0;i<K;i++) pool[i]=i;
    for(int i=K-1;i>0;i--) std::swap(pool[i],pool[r.next()%(uint32_t)(i+1)]);
    for(int i=0;i<=K;i++){ prev[i]=i?i-1:K; next[i]=i<K?i+1:0; }
    // The last S values chosen are all at least S apart, so of each S wide group of values at most one is among them: three looks tell whether v fits
    std::vector<int> grp(K/S+3,-1); auto near=[&](int q,int v){ return q>=0&&std::abs(q-v)<S; };
    bool ok=true;
    while(prev[0]){
      bool found=false;
      for(int c=prev[0];c;c=prev[c]){
        const int v=pool[c-1],b=v/S+1;
        if(!near(grp[b-1],v)&&!near(grp[b],v)&&!near(grp[b+1],v)){ if((int)out.size()>=S){ int w=out[out.size()-S]; grp[w/S+1]=-1; } grp[b]=v; out.push_back(v); next[prev[c]]=next[c]; prev[next[c]]=prev[c]; found=true; break; }
      }
      if(!found){ ok=false; break; }
    }
    if(ok) return out;
  }
}
Turbo::Turbo(int K):K_(K),pi_(sRandom(K)){
  // mother order: sys[0..K), p1[K..2K), p2[2K..3K), tail[3K..3K+12)
  auto perm=[&](uint32_t seed){ std::vector<int> p(K); for(int i=0;i<K;i++)p[i]=i; Xorshift32 r(seed);
    for(int i=K-1;i>0;i--) std::swap(p[i],p[r.next()%(uint32_t)(i+1)]); return p; };
  auto ps=perm(0x51u+K), pp=perm(0xA7u+K);
  // Tail first (always sent in rv0), then systematic, then interlaced parity
  for(int i=0;i<12;i++) cb_.push_back(3*K+i);
  for(int i=0;i<K;i++) cb_.push_back(ps[i]);
  for(int i=0;i<K;i++){ cb_.push_back(K+pp[i]); cb_.push_back(2*K+pp[(i+K/2)%K]); }
}
int Turbo::start(int rv) const { return (int)((long long)motherLen()*(rv&3)/4); }
static inline void rsc(int u,int& s,int& p){ int d1=s>>2,d2=(s>>1)&1,d3=s&1; int a=u^d2^d3; p=a^d1^d3; s=(a<<2)|(s>>1); }
void Turbo::encode(const std::vector<uint8_t>& b,int rv,int E,std::vector<uint8_t>& out) const {
  std::vector<uint8_t> m(motherLen()); int s1=0,s2=0,p;
  for(int i=0;i<K_;i++){ m[i]=b[i]; rsc(b[i],s1,p); m[K_+i]=p; rsc(b[pi_[i]],s2,p); m[2*K_+i]=p; }
  for(int i=0;i<3;i++){ int u=((s1>>1)&1)^(s1&1); rsc(u,s1,p); m[3*K_+2*i]=u; m[3*K_+2*i+1]=p; }
  for(int i=0;i<3;i++){ int u=((s2>>1)&1)^(s2&1); rsc(u,s2,p); m[3*K_+6+2*i]=u; m[3*K_+7+2*i]=p; }
  out.resize(E); int n=motherLen(),j=start(rv);
  for(int i=0;i<E;i++){ out[i]=m[cb_[j]]; if(++j==n) j=0; }
}
void Turbo::accumulate(std::vector<float>& soft,const std::vector<float>& llr,int rv) const {
  if((int)soft.size()!=motherLen()) soft.assign(motherLen(),0.f);
  int n=motherLen(),j=start(rv);
  for(float x:llr){ soft[cb_[j]]+=x; if(++j==n) j=0; }
}
// SSE2 max-log-MAP. gamma = +-Lu +- Lp (i.e. metrics are 2x).
void Turbo::siso(const int16_t* Lu,const int16_t* Lp,const int16_t* tail,int16_t* ext,std::vector<int16_t>& mem) const {
  alignas(16) int16_t uA0[8],pA0[8],uA1[8],pA1[8],uB0[8],pB0[8],uB1[8],pB1[8];
  for(int t=0;t<8;t++){ int a=t>>2,d1=(t>>1)&1,d2=t&1; // predecessor (d1,d2,d3)
    uA0[t]=(a^d2)?0:-1; pA0[t]=(a^d1)?0:-1; uA1[t]=(a^d2^1)?0:-1; pA1[t]=(a^d1^1)?0:-1;
    int e1=t>>2,e2=(t>>1)&1,e3=t&1;                     // current state for beta
    uB0[t]=(e2^e3)?0:-1; pB0[t]=(e1^e3)?0:-1; uB1[t]=(1^e2^e3)?0:-1; pB1[t]=(1^e1^e3)?0:-1; }
  #define LD(x) _mm_load_si128((const __m128i*)x)
  const __m128i ua0=LD(uA0),pa0=LD(pA0),ua1=LD(uA1),pa1=LD(pA1),ub0=LD(uB0),pb0=LD(pB0),ub1=LD(uB1),pb1=LD(pB1);
  auto sg=[](__m128i v,__m128i m){ return _mm_sub_epi16(_mm_xor_si128(v,m),m); };
  mem.resize((size_t)(K_+1)*8+8); int16_t* A=(int16_t*)(((uintptr_t)mem.data()+15)&~(uintptr_t)15);
  __m128i a=_mm_setr_epi16(0,-16000,-16000,-16000,-16000,-16000,-16000,-16000);
  for(int k=0;k<K_;k++){
    _mm_store_si128((__m128i*)(A+8*k),a);
    __m128i lu=_mm_set1_epi16(Lu[k]),lp=_mm_set1_epi16(Lp[k]);
    __m128i ev=_mm_srai_epi32(_mm_slli_epi32(a,16),16),od=_mm_srai_epi32(a,16);
    ev=_mm_packs_epi32(ev,ev); od=_mm_packs_epi32(od,od);
    __m128i x=_mm_adds_epi16(ev,_mm_adds_epi16(sg(lu,ua0),sg(lp,pa0)));
    __m128i y=_mm_adds_epi16(od,_mm_adds_epi16(sg(lu,ua1),sg(lp,pa1)));
    a=_mm_max_epi16(x,y);
    __m128i h=_mm_max_epi16(a,_mm_shuffle_epi32(a,0x4E)); h=_mm_max_epi16(h,_mm_shuffle_epi32(h,0xB1)); h=_mm_max_epi16(h,_mm_srli_epi32(h,16));
    a=_mm_subs_epi16(a,_mm_set1_epi16((int16_t)_mm_extract_epi16(h,0)));
  }
  // beta from tail (state 0 at the end)
  __m128i b=_mm_setr_epi16(0,-16000,-16000,-16000,-16000,-16000,-16000,-16000);
  auto back=[&](__m128i bb,__m128i lu,__m128i lp){
    __m128i b0=_mm_unpacklo_epi16(bb,bb),b1=_mm_unpackhi_epi16(bb,bb);
    __m128i x=_mm_adds_epi16(b0,_mm_adds_epi16(sg(lu,ub0),sg(lp,pb0)));
    __m128i y=_mm_adds_epi16(b1,_mm_adds_epi16(sg(lu,ub1),sg(lp,pb1)));
    __m128i r=_mm_max_epi16(x,y);
    __m128i h=_mm_max_epi16(r,_mm_shuffle_epi32(r,0x4E)); h=_mm_max_epi16(h,_mm_shuffle_epi32(h,0xB1)); h=_mm_max_epi16(h,_mm_srli_epi32(h,16));
    return _mm_subs_epi16(r,_mm_set1_epi16((int16_t)_mm_extract_epi16(h,0))); };
  for(int i=2;i>=0;i--) b=back(b,_mm_set1_epi16(tail[2*i]),_mm_set1_epi16(tail[2*i+1]));
  for(int k=K_-1;k>=0;k--){
    __m128i al=_mm_load_si128((const __m128i*)(A+8*k)),lp=_mm_set1_epi16(Lp[k]);
    __m128i m0=_mm_adds_epi16(_mm_adds_epi16(al,_mm_unpacklo_epi16(b,b)),sg(lp,pb0));
    __m128i m1=_mm_adds_epi16(_mm_adds_epi16(al,_mm_unpackhi_epi16(b,b)),sg(lp,pb1));
    // ub0==0 -> branch a=0 carries u=1
    __m128i one =_mm_or_si128(_mm_andnot_si128(ub0,m0),_mm_and_si128(ub0,m1));
    __m128i zero=_mm_or_si128(_mm_and_si128(ub0,m0),_mm_andnot_si128(ub0,m1));
    auto hm=[](__m128i r){ __m128i h=_mm_max_epi16(r,_mm_shuffle_epi32(r,0x4E)); h=_mm_max_epi16(h,_mm_shuffle_epi32(h,0xB1)); h=_mm_max_epi16(h,_mm_srli_epi32(h,16)); return (int)(int16_t)_mm_extract_epi16(h,0); };
    int d=(hm(one)-hm(zero))/2;            // back to 1x LLR
    d=d*3/4; ext[k]=(int16_t)std::max(-4000,std::min(4000,d));
    b=back(b,_mm_set1_epi16(Lu[k]),lp);
  }
}
bool Turbo::decode(const std::vector<float>& soft,std::vector<uint8_t>& bits,int maxIter,bool(*check)(const std::vector<uint8_t>&,void*),void* ctx,int* used) const {
  int K=K_; if((int)soft.size()!=motherLen()) return false;
  std::vector<int16_t> q(motherLen());
  for(int i=0;i<motherLen();i++) q[i]=(int16_t)std::lrint(std::max(-1500.f,std::min(1500.f,soft[i]*24.f)));
  std::vector<int16_t> e1(K),e2(K,0),in1(K),in2(K),L2a(K); std::vector<int16_t> mem; bits.resize(K);
  auto cl=[](int v){ return (int16_t)std::max(-5000,std::min(5000,v)); };
  for(int it=0;it<maxIter;it++){
    for(int i=0;i<K;i++) in1[i]=cl(q[i]+L2a[i]);
    siso(in1.data(),&q[K],&q[3*K],e1.data(),mem);
    for(int i=0;i<K;i++) in2[i]=cl(q[pi_[i]]+e1[pi_[i]]);
    siso(in2.data(),&q[2*K],&q[3*K+6],e2.data(),mem);
    for(int i=0;i<K;i++) L2a[pi_[i]]=e2[i];
    for(int i=0;i<K;i++) bits[i]=(q[i]+e1[i]+L2a[i])>0;
    if(used)*used=it+1;
    if(check(bits,ctx)) return true;
  }
  return false;
}
const Turbo& Turbo::get(int K){ static std::map<int,std::unique_ptr<Turbo>> m; static std::mutex mu; { std::lock_guard<std::mutex> l(mu); auto i=m.find(K); if(i!=m.end()) return *i->second; }
  std::unique_ptr<Turbo> t(new Turbo(K)); std::lock_guard<std::mutex> l(mu); auto& p=m[K]; if(!p) p=std::move(t); return *p; } // prepared outside the lock: other sizes stay available meanwhile
}
