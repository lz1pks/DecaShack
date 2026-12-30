// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Only in DecaShack-XP.exe: stand-ins for system functions that came after Windows XP. The linker finds these before the import library.
#include <winsock2.h>
#include <windows.h>
#include <wincrypt.h>
#include <cstdarg>
#include <cstdio>
extern "C" {
static ULONGLONG WINAPI ticks64(){ static LONG last=0,high=0; static CRITICAL_SECTION cs; static LONG st=0; if(InterlockedCompareExchange(&st,1,0)==0){ InitializeCriticalSection(&cs); InterlockedExchange(&st,2); } while(InterlockedCompareExchange(&st,2,2)!=2) Sleep(0); EnterCriticalSection(&cs); DWORD t=GetTickCount(); if(t<(DWORD)last) high++; last=(LONG)t; ULONGLONG r=(ULONGLONG)(DWORD)high<<32|t; LeaveCriticalSection(&cs); return r; } // GetTickCount starts again after 49 days
extern void* const deca_imp_ticks __asm__("__imp__GetTickCount64@0"); void* const deca_imp_ticks=(void*)ticks64;
int deca_vsn(char* b,size_t size,size_t most,const char* f,va_list a) __asm__("_vsnprintf_s");
int deca_vsn(char* b,size_t size,size_t most,const char* f,va_list a){ if(!b||!size||!f) return -1; size_t n=most<size-1?most:size-1; int r=_vsnprintf(b,n,f,a); if(r<0||(size_t)r>=n){ b[n]=0; return r==(int)n?r:-1; } return r; }
int mbedtls_hardware_poll(void*,unsigned char* out,size_t len,size_t* olen){ *olen=0; HCRYPTPROV p=0; if(!CryptAcquireContextW(&p,0,0,PROV_RSA_FULL,CRYPT_VERIFYCONTEXT|CRYPT_SILENT)) return -0x003C; BOOL ok=CryptGenRandom(p,(DWORD)len,out); CryptReleaseContext(p,0); if(!ok) return -0x003C; *olen=len; return 0; } // -0x3C: entropy source failed
}
