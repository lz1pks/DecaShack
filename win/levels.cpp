// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "levels.h"
#include <initguid.h>
#include <windows.h>
#include <mmsystem.h>
#include <mmddk.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <algorithm>
#include <vector>
#ifdef LEVELS_FAKE // tests: a simulated sound card in place of Windows
#include "../tests/fake_card.h"
#endif
static const CLSID kEnumClass={0xBCDE0395,0xE52F,0x467C,{0x8E,0x3D,0xC4,0x57,0x92,0x91,0x69,0x2E}}; static const IID kEnumIid={0xA95664D2,0x9614,0x4F35,{0xA7,0x46,0xDE,0x8D,0xB6,0x36,0x17,0xE6}}; static const IID kVolIid={0x5CDF2C82,0x841E,0x4546,{0x97,0x22,0x0C,0xF7,0x40,0x78,0x22,0x9A}};
struct Side { bool out=false; UINT id=WAVE_MAPPER; IAudioEndpointVolume* ep=0; HMIXER mx=0; MIXERCONTROLW vol={}; DWORD volCh=1; bool hasMute=false; MIXERCONTROLW mute={}; std::wstring name; DWORD tried=0;
  void close(){ if(ep) ep->Release(); ep=0; if(mx) mixerClose(mx); mx=0; hasMute=false; name.clear(); }
  UINT msg(UINT m,DWORD_PTR a,DWORD_PTR b){ return out?waveOutMessage((HWAVEOUT)(UINT_PTR)id,m,a,b):waveInMessage((HWAVEIN)(UINT_PTR)id,m,a,b); }
  bool openEndpoint(){ IMMDeviceEnumerator* e=0; if(FAILED(CoCreateInstance(kEnumClass,0,CLSCTX_ALL,kEnumIid,(void**)&e))||!e) return false; IMMDevice* d=0; if(id==WAVE_MAPPER) e->GetDefaultAudioEndpoint(out?eRender:eCapture,eConsole,&d); else { ULONG n=0; if(!msg(DRV_QUERYFUNCTIONINSTANCEIDSIZE,(DWORD_PTR)&n,0)&&n>=2&&n<4096){ std::vector<wchar_t> s(n/2+1,0); if(!msg(DRV_QUERYFUNCTIONINSTANCEID,(DWORD_PTR)s.data(),n)) e->GetDevice(s.data(),&d); } } e->Release(); if(!d) return false; void* v=0; HRESULT h=d->Activate(kVolIid,CLSCTX_ALL,0,&v); d->Release(); if(FAILED(h)||!v) return false; ep=(IAudioEndpointVolume*)v; return true; }
  bool control(DWORD line,DWORD type,MIXERCONTROLW& c){ MIXERLINECONTROLSW l={}; l.cbStruct=sizeof l; l.dwLineID=line; l.dwControlType=type; l.cControls=1; l.cbmxctrl=sizeof c; l.pamxctrl=&c; c={}; c.cbStruct=sizeof c; return !mixerGetLineControlsW((HMIXEROBJ)mx,&l,MIXER_OBJECTF_HMIXER|MIXER_GETLINECONTROLSF_ONEBYTYPE)&&!(c.fdwControl&MIXERCONTROL_CONTROLF_DISABLED); }
  bool take(const MIXERLINEW& l){ if(!control(l.dwLineID,MIXERCONTROL_CONTROLTYPE_VOLUME,vol)||vol.Bounds.dwMaximum<=vol.Bounds.dwMinimum) return false; volCh=vol.fdwControl&MIXERCONTROL_CONTROLF_UNIFORM?1:std::max<DWORD>(1,l.cChannels); hasMute=control(l.dwLineID,MIXERCONTROL_CONTROLTYPE_MUTE,mute); name=l.szName; return true; }
  std::vector<DWORD> selected(DWORD line){ std::vector<DWORD> o; MIXERCONTROLW m; if(!control(line,MIXERCONTROL_CONTROLTYPE_MUX,m)&&!control(line,MIXERCONTROL_CONTROLTYPE_MIXER,m)) return o; DWORD n=m.cMultipleItems; if(!n||n>64) return o; std::vector<MIXERCONTROLDETAILS_LISTTEXTW> t(n); std::vector<MIXERCONTROLDETAILS_BOOLEAN> b(n); MIXERCONTROLDETAILS d={}; d.cbStruct=sizeof d; d.dwControlID=m.dwControlID; d.cChannels=1; d.cMultipleItems=n; d.cbDetails=sizeof t[0]; d.paDetails=t.data(); if(mixerGetControlDetailsW((HMIXEROBJ)mx,&d,MIXER_OBJECTF_HMIXER|MIXER_GETCONTROLDETAILSF_LISTTEXT)) return o; d.cbDetails=sizeof b[0]; d.paDetails=b.data(); if(mixerGetControlDetailsW((HMIXEROBJ)mx,&d,MIXER_OBJECTF_HMIXER|MIXER_GETCONTROLDETAILSF_VALUE)) return o; for(DWORD i=0;i<n;i++) if(b[i].fValue) o.push_back(t[i].dwParam1); return o; }
  bool openMixer(){ UINT dev=id; if(id==WAVE_MAPPER){ DWORD a=0,f=0; dev=msg(DRVM_MAPPER_PREFERRED_GET,(DWORD_PTR)&a,(DWORD_PTR)&f)||a==(DWORD)-1?0:a; } if(mixerOpen(&mx,dev,0,0,out?MIXER_OBJECTF_WAVEOUT:MIXER_OBJECTF_WAVEIN)){ mx=0; return false; }
    auto info=[&](MIXERLINEW& l,DWORD how){ l.cbStruct=sizeof l; return !mixerGetLineInfoW((HMIXEROBJ)mx,&l,MIXER_OBJECTF_HMIXER|how); }; MIXERLINEW l={};
    if(out){ for(DWORD t:{MIXERLINE_COMPONENTTYPE_DST_SPEAKERS,MIXERLINE_COMPONENTTYPE_DST_HEADPHONES,MIXERLINE_COMPONENTTYPE_DST_LINE}){ l={}; l.dwComponentType=t; if(info(l,MIXER_GETLINEINFOF_COMPONENTTYPE)&&take(l)) return true; } }
    else { l.dwComponentType=MIXERLINE_COMPONENTTYPE_DST_WAVEIN; if(info(l,MIXER_GETLINEINFOF_COMPONENTTYPE)){ auto s=selected(l.dwLineID); MIXERLINEW any={}; bool have=false; // the source ticked in the Windows recording control; with several ticked, line in or microphone
        for(DWORD i=0;i<l.cConnections;i++){ MIXERLINEW q={}; q.dwDestination=l.dwDestination; q.dwSource=i; if(!info(q,MIXER_GETLINEINFOF_SOURCE)||std::find(s.begin(),s.end(),q.dwLineID)==s.end()) continue; bool good=q.dwComponentType==MIXERLINE_COMPONENTTYPE_SRC_LINE||q.dwComponentType==MIXERLINE_COMPONENTTYPE_SRC_MICROPHONE; if(good&&take(q)) return true; if(!have){ any=q; have=true; } }
        if(have&&take(any)) return true; if(take(l)) return true; } }
    mixerClose(mx); mx=0; return false; }
  void open(){ close(); tried=GetTickCount(); if(!openEndpoint()) openMixer(); }
  bool value(MIXERCONTROLW& c,DWORD ch,DWORD* v,bool set){ MIXERCONTROLDETAILS d={}; d.cbStruct=sizeof d; d.dwControlID=c.dwControlID; d.cChannels=ch; d.cbDetails=sizeof(DWORD); d.paDetails=v; return !(set?mixerSetControlDetails((HMIXEROBJ)mx,&d,MIXER_OBJECTF_HMIXER|MIXER_SETCONTROLDETAILSF_VALUE):mixerGetControlDetailsW((HMIXEROBJ)mx,&d,MIXER_OBJECTF_HMIXER|MIXER_GETCONTROLDETAILSF_VALUE)); }
  SoundLevel get(){ SoundLevel r; if(ep){ float f=0; BOOL m=0; if(SUCCEEDED(ep->GetMasterVolumeLevelScalar(&f))){ r.ok=true; r.percent=std::max(0,std::min(100,(int)(f*100+0.5f))); r.mute=SUCCEEDED(ep->GetMute(&m))&&m; } }
    else if(mx){ std::vector<DWORD> v(volCh,0); if(value(vol,volCh,v.data(),false)){ DWORD top=*std::max_element(v.begin(),v.end()),lo=vol.Bounds.dwMinimum,hi=vol.Bounds.dwMaximum; r.ok=true; r.percent=top<=lo?0:(int)((std::min(top,hi)-lo)*100.0/(hi-lo)+0.5); DWORD m=0; r.mute=hasMute&&value(mute,1,&m,false)&&m; r.name=name; } }
    if(!r.ok&&GetTickCount()-tried>5000) open(); return r; } // unplugged or changed: look again now and then
  bool set(int p){ p=std::max(0,std::min(100,p)); if(ep){ if(FAILED(ep->SetMasterVolumeLevelScalar(p/100.0f,0))) return false; BOOL m=0; if(p&&SUCCEEDED(ep->GetMute(&m))&&m) ep->SetMute(FALSE,0); return true; } if(!mx) return false; DWORD v=vol.Bounds.dwMinimum+(DWORD)((vol.Bounds.dwMaximum-vol.Bounds.dwMinimum)*(p/100.0)+0.5); if(!value(vol,1,&v,true)) return false; DWORD m=0; if(p&&hasMute&&value(mute,1,&m,false)&&m){ m=0; value(mute,1,&m,true); } return true; } }; // one channel given = all channels alike
struct Levels::Impl { Side s[2]; };
Levels::Levels():p_(new Impl){ p_->s[1].out=true; } Levels::~Levels(){ p_->s[0].close(); p_->s[1].close(); }
void Levels::open(unsigned i,unsigned o){ p_->s[0].id=i; p_->s[1].id=o; p_->s[0].open(); p_->s[1].open(); }
SoundLevel Levels::get(bool o){ return p_->s[o].get(); } bool Levels::set(bool o,int p){ return p_->s[o].set(p); }
