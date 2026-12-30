// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// FT8, FT4 and FT2 encode/decode on top of kgoba/ft8_lib (MIT). FT2 = FT4 coding/sync/scrambling with 24 ms symbols, 3.75 s slots.
#pragma once
#include <string>
#include <vector>
namespace deca {
enum class FtxMode { FT8, FT2, FT4 };
struct FtxDecode { std::string text; float freq,dt,snr; };
double ftxSlot(FtxMode m);       // 15, 3.75 or 7.5 s
double ftxDecodeAt(FtxMode m);   // seconds into the slot when decoding should start
double ftxTxStart();             // 0.5 s
double ftxDuration(FtxMode m);   // seconds on the air
double ftxLate(FtxMode m);       // latest useful start after the normal one
bool ftxEncode(FtxMode m,const std::string& text,float freq,std::vector<float>& wave,std::string* asSent); // 12 kHz, amplitude 1
std::vector<FtxDecode> ftxDecode(FtxMode m,const std::vector<float>& slotAudio); // audio starts at the slot boundary
// ---- QSO auto-sequencer (standard messages)
struct FtxQso {
  std::string my,grid4; std::string dx,dxGrid; int rptSent=-10; std::string rptRcvd; int step=0; // 0 idle 1..6 = Tx message, as in WSJT-X
  bool cqWait=false; bool done=false;
  std::string message(int n) const;
  std::string current() const { return step?message(step):""; }
  void callCq(){ dx.clear(); dxGrid.clear(); rptRcvd.clear(); step=6; cqWait=true; done=false; }
  void answer(const std::string& line,int snr);          // user picked a decoded line
  bool onDecode(const std::string& line,int snr);        // returns true when the sequence advanced
  void onSent();                                         // called after each transmission; may finish the QSO
};
bool ftxIsCq(const std::string& line,std::string* call,std::string* grid);
}
