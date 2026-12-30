// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// The recording and playback levels of the chosen sound devices, as in the Windows volume control.
// Windows Vista and later: endpoint volume of the device. Windows XP: the mixer of the sound card.
#pragma once
#include <memory>
#include <string>
struct SoundLevel { bool ok=false; int percent=0; bool mute=false; std::wstring name; }; // name: what the slider moves, if Windows tells
class Levels { public: Levels(); ~Levels(); void open(unsigned inId,unsigned outId); SoundLevel get(bool out); bool set(bool out,int percent); // ids as for waveInOpen and waveOutOpen, WAVE_MAPPER = Windows default. set() also ends "mute"
private: struct Impl; std::unique_ptr<Impl> p_; };
