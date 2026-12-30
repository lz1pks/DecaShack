// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Keeps the time of the program right without touching the clock of the PC: asks an internet time server and tells the main window how far the clock is off.
#include <winsock2.h>
#include <ws2tcpip.h>
#include "app.h"
#include "../core/clock.h"
#include <wincrypt.h>
#include <cmath>
using namespace deca;
static std::atomic<long long> gOff{0}; // microseconds
static double rawSeconds(){ FILETIME f; GetSystemTimeAsFileTime(&f); ULARGE_INTEGER u; u.LowPart=f.dwLowDateTime; u.HighPart=f.dwHighDateTime; return (double)(u.QuadPart-116444736000000000ULL)/1e7; }
double clockOffset(){ return gOff/1e6; } void setClockOffset(double s){ gOff=(long long)llround(s*1e6); } void moveClock(double s){ gOff+=(long long)llround(s*1e6); }
double utcSeconds(){ return rawSeconds()+gOff/1e6; }
void utcNow(SYSTEMTIME* s){ ULARGE_INTEGER u; FILETIME f; GetSystemTimeAsFileTime(&f); u.LowPart=f.dwLowDateTime; u.HighPart=f.dwHighDateTime; u.QuadPart+=gOff*10; f.dwLowDateTime=u.LowPart; f.dwHighDateTime=u.HighPart; FileTimeToSystemTime(&f,s); }
std::string utcString(bool secs){ SYSTEMTIME s; utcNow(&s); char b[32]; wsprintfA(b,secs?"%02d:%02d:%02d":"%02d:%02d",s.wHour,s.wMinute,s.wSecond); return b; }
struct ClockSync::Impl { HWND w=0; std::mutex m; HANDLE ev=CreateEventW(0,0,0,0); bool stop=false,on=false,now=false; std::string server;
  static uint64_t nonce(){ uint64_t n=0; HCRYPTPROV p; if(CryptAcquireContextW(&p,0,0,PROV_RSA_FULL,CRYPT_VERIFYCONTEXT)){ CryptGenRandom(p,8,(BYTE*)&n); CryptReleaseContext(p,0); } LARGE_INTEGER q; QueryPerformanceCounter(&q); return (n^(uint64_t)q.QuadPart)|1; }
  // Four questions to one server. Only the request itself is sent, nothing about the station.
  bool ask(const std::string& sv,NtpSample& best,std::string& why){ std::string host=sv,port="123"; size_t k=sv.rfind(':'); if(k!=std::string::npos){ host=sv.substr(0,k); port=sv.substr(k+1); } addrinfo h={},*a=0; h.ai_family=AF_UNSPEC; h.ai_socktype=SOCK_DGRAM; h.ai_protocol=IPPROTO_UDP; if(getaddrinfo(host.c_str(),port.c_str(),&h,&a)||!a){ why="name not found"; return false; }
    bool ok=false; why="no answer"; for(addrinfo* i=a;i&&!ok;i=i->ai_next){ SOCKET s=socket(i->ai_family,i->ai_socktype,i->ai_protocol); if(s==INVALID_SOCKET) continue; std::vector<NtpSample> v; if(!connect(s,i->ai_addr,(int)i->ai_addrlen)){ int lost=0; for(int n=0;n<4&&lost<2;n++){ { std::lock_guard<std::mutex> l(m); if(stop) break; } uint64_t id=nonce(); std::string q=ntpRequest(id); double t1=rawSeconds(); if(::send(s,q.data(),(int)q.size(),0)!=(int)q.size()){ lost++; continue; } DWORD t0=GetTickCount(); bool got=false;
          while(!got&&GetTickCount()-t0<1500){ fd_set r; FD_ZERO(&r); FD_SET(s,&r); timeval tv={0,200000}; if(select(0,&r,0,0,&tv)<1) continue; char b[256]; int c=::recv(s,b,sizeof b,0); double t4=rawSeconds(); if(c<=0) break; NtpSample x; std::string e; if(ntpAnswer(std::string(b,c),id,t1,t4,x,e)){ v.push_back(x); got=true; } else why=e; } if(!got) lost++; Sleep(200); } } closesocket(s); ok=ntpBest(v,best); if(!ok&&v.size()>1) why="the answers disagree"; } freeaddrinfo(a); return ok; }
  void run(){ WSADATA d; if(WSAStartup(MAKEWORD(2,2),&d)) return; DWORD next=GetTickCount(),tick=GetTickCount(); double raw=rawSeconds(); int fails=0;
    for(;;){ WaitForSingleObject(ev,500); bool go,force; std::string sv; { std::lock_guard<std::mutex> l(m); if(stop) break; go=on; force=now; now=false; sv=server; } double r=rawSeconds(); DWORD t=GetTickCount(); double step=(r-raw)-(DWORD)(t-tick)/1000.0; raw=r; tick=t; if(!go) continue;
      if(fabs(step)>0.08){ if(fabs(step)<120) gOff-=(long long)llround(step*1e6); /* Windows has just set the clock: our time goes on evenly */ if((int)(next-t)>5000){ next=t+5000; } } // a big jump is more likely the PC waking up; then only a new measurement helps
      if(!force&&(int)(t-next)<0) continue; NtpSample s; std::string why; bool ok=false; if(!sv.empty()) ok=ask(sv,s,why); else for(const char* x:{"time.cloudflare.com","time.google.com","time.windows.com"}){ if(ask(x,s,why)){ sv=x; ok=true; break; } std::lock_guard<std::mutex> l(m); if(stop) break; }
      { std::lock_guard<std::mutex> l(m); if(stop) break; if(!on) continue; } { double r2=rawSeconds(); DWORD t2=GetTickCount(); double st=(r2-raw)-(DWORD)(t2-tick)/1000.0; if(fabs(st)>0.08) continue; } /* the clock was set meanwhile: measure again */ fails=ok?0:fails+1; next=GetTickCount()+(ok?1800000:fails<3?60000:600000); auto* p=new ClockReport{ok,s.offset-gOff/1e6,s.delay,ok?sv:why}; if(!PostMessageW(w,WMU_CLOCK,0,(LPARAM)p)) delete p; }
    WSACleanup(); } };
ClockSync::ClockSync(HWND w):p_(std::make_shared<Impl>()){ p_->w=w; }
ClockSync::~ClockSync(){ { std::lock_guard<std::mutex> l(p_->m); p_->stop=true; p_->w=0; } SetEvent(p_->ev); }
void ClockSync::set(bool on,const std::string& server){ { std::lock_guard<std::mutex> l(p_->m); p_->now=on&&(!p_->on||p_->server!=server); p_->on=on; p_->server=server; } SetEvent(p_->ev); if(on&&!started_){ started_=true; auto p=p_; std::thread([p]{ p->run(); }).detach(); } }
