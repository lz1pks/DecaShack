// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "rigs.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
namespace deca {
// Scales from Hamlib and flrig, which call them approximate. The TS-570 answers 0-8 and nobody has published its scale: taken as the TS-480 scale compressed to 8 steps.
static const double SWR_KEN[5][2]={{0,1},{4,1.5},{8,2},{12,3},{20,10}},SWR_CIV[5][2]={{0,1},{48,1.5},{80,2},{120,3},{240,6}},PWR_CIV[13][2]={{0,0},{21,5},{43,10},{65,15},{83,20},{95,25},{105,30},{114,35},{124,40},{143,50},{183,75},{213,100},{255,120}},PWR_480[7][2]={{0,0},{2,5},{4,10},{7,25},{11,50},{16,100},{20,200}},PWR_2000[5][2]={{0,0},{6,12},{11,26},{18,50},{27,100}},PWR_857[9][2]={{0,0},{1,10},{2,15},{3,20},{4,34},{5,50},{6,66},{7,82},{8,100}};
// Yaesu (Hamlib). SWR_YT is Hamlib's general table for the FT-450 to FT-991 family, measured on an FT-991; SWR_K30 is the formula 60/(30-x)-1 Hamlib gives for the TS-850 and TS-870.
static const double SWR_K30[8][2]={{0,1},{6,1.5},{10,2},{15,3},{20,5},{25,11},{29,59},{30,99}},SWR_590[5][2]={{0,1},{6,1.5},{12,2},{18,3},{30,10}},SWR_890[5][2]={{0,1},{11,1.5},{23,2},{35,3},{70,15}},SWR_990[5][2]={{0,1},{7,1.5},{36,3},{43,6},{70,10}},
  SWR_YT[5][2]={{12,1},{39,1.35},{65,1.5},{89,2},{242,5}},SWR_Y101[8][2]={{0,1},{26,1.2},{52,1.5},{89,2},{126,3},{173,4},{236,5},{255,25}},
  PWR_YA[7][2]={{0,0},{10,0.8},{50,8},{100,26},{150,54},{200,92},{250,140}},PWR_Y101[6][2]={{0,0},{27,5},{94,25},{147,50},{176,75},{205,100}},PWR_Y2000[12][2]={{0,0},{51,10},{67,20},{97,40},{123,60},{140,80},{161,100},{168,120},{184,140},{195,160},{215,180},{224,200}},
  PWR_Y5000[12][2]={{0,0},{55,10},{75,20},{101,40},{125,60},{144,80},{161,100},{177,120},{190,140},{202,160},{215,180},{225,200}},PWR_Y9000[12][2]={{0,0},{35,10},{53,20},{80,40},{97,60},{119,80},{137,100},{154,120},{167,140},{177,160},{188,180},{197,200}};
template<int N_> static constexpr int N(const double (&)[N_][2]){ return N_; }
// Status blocks of the older Yaesus (Hamlib; FT-990, FT-1000D, FT-100 and FT-900 read the same way in flrig). Kenwood mode numbers: 1 LSB 2 USB 3 CW 4 FM 5 AM 6 FSK 7 CW-R.
typedef OldYaesu OY;
// Where the radio can report VFO A and B together (3), that is used: Hamlib and flrig agree on it.
static const OY Y840={3,18,1,OY::BIN3,10,1,6,7,"12354","\x00\x01\x02\x06\x04xx",-1,0,5,2,0x80}, Y990={3,32,1,OY::BIN3,10,1,7,7,"1235466","\x00\x01\x02\x06\x04\x08x",-1,0,5,0,0x80},
  Y1000MP={3,32,1,OY::BIN4,10,16,7,7,"1235466","\x00\x01\x02\x06\x04\x08\x03",-1,-2,0,0,0}, Y920={3,28,1,OY::BIN4,1,1,7,0x47,"7354","\x00\x01\x02\x06\x04\x08\x03",0x0A,1,8,0,0x80}, // Y920: the mode is decoded in the program, not by the table
  Y100={0,32,1,OY::BIN4,5,4,5,15,"12375644","\x00\x01\x02\x06\x04\x05\x03",5,1,8,0,0x80}, Y600={2,19,2,OY::BIN3,10,1,7,7,"123356","\x00\x01\x02x\x04\x09\x03",9,-2,0,0,0},
  Y747={0,344,1,OY::BCD,1,1,0x18,0x1f,"","\x00\x01\x02\x06\x04xx",-1,-1,0,0,0x20}, Y757={0,75,5,OY::BCDL,10,1,9,7,"123354","\x00\x01\x02\x05\x04xx",-1,-1,0,0,0x20};
static const char N_KEN[]="COM connector, straight 9-pin cable. Same speed in the radio's menu.",N_KOLD[]="Needs a level converter (Kenwood IF-232C or similar) between the radio and the COM port.",N_480[]="COM connector, straight 9-pin cable. Same speed in the radio's menu. Data box below: audio from the DATA socket, not the mic.",N_590[]="USB or COM connector. Same speed in the radio's menu. Data box below: audio through USB or the rear socket, not the mic.",
  N_857[]="CAT/LINEAR socket with a CT-62 type cable. Menu: CAT/LIN/TUN = CAT, and the same CAT RATE.",N_817[]="ACC socket with a CT-62 type cable. Same CAT RATE in the radio's menu.",N_847[]="CAT connector on the back. Same speed in the radio's menu. The radio does not confirm commands.",N_736[]="CAT socket with a level converter. The radio only listens: its own frequency cannot be shown here.",N_OLD[]="CAT socket with a level converter (Yaesu FIF-232C or similar), always 4800 baud.",
  N_100[]="CAT socket with a CT-62 type cable, always 4800 baud.",N_920[]="CAT connector on the back, always 4800 baud.",N_747[]="CAT socket with a level converter, always 4800 baud. Every answer takes 0.8 s, so the display follows slowly.",N_757[]="CAT socket with a level converter. The radio only listens and has no transmit command: use RTS, DTR or VOX for PTT.",N_757B[]="CAT socket with a level converter. No transmit command: use RTS, DTR or VOX for PTT.",
  N_YTA[]="CAT connector on the back. Same CAT RATE in the radio's menu. Use VFO A.",N_YTU[]="USB socket (Enhanced COM port) or CAT connector. Same CAT RATE in the radio's menu. Use VFO A.",N_YTX[]="USB socket. New radio, little tested by others. Same CAT RATE in the radio's menu.",
  N_CIV[]="REMOTE (CI-V) socket. Same speed and address in the radio's menu.",N_CIVN[]="REMOTE (CI-V) socket. This radio has no transmit command: use RTS, DTR or VOX for PTT.",N_USB[]="USB socket (or REMOTE). Set the same CI-V speed in the radio's menu.",N_751[]="Needs Icom's CI-V interface built in. No transmit command: use RTS, DTR or VOX for PTT.";
const RigInfo& rigInfo(RigType t){ static const RigInfo r[]={
  {"Kenwood TS-570D/S",RigProto::KENWOOD,9600,57600,0,true,true,false,60000000,N_KEN,500000,Stop::SLOW,MeterKind::KENWOOD,SWR_KEN,N(SWR_KEN)},
  {"Kenwood TS-2000",RigProto::KENWOOD,9600,57600,0,true,true,false,450000000,N_KEN,500000,Stop::SLOW,MeterKind::KENWOOD,SWR_KEN,N(SWR_KEN),PWR_2000,N(PWR_2000)},
  {"Yaesu FT-857/857D",RigProto::YAESU5,4800,38400,0,true,false,true,450000000,N_857,500000,Stop::TWO,MeterKind::YAESU_FLAG,0,0,PWR_857,N(PWR_857)},
  {"Icom IC-706MKIIG",RigProto::CIV,9600,19200,0x58,false,false,false,450000000,N_CIVN},
  {"Icom IC-7000",RigProto::CIV,9600,19200,0x70,true,false,false,450000000,N_CIV,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-7300",RigProto::CIV,19200,115200,0x94,true,false,true,74000000,N_USB,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Kenwood TS-480HX/SAT",RigProto::KENWOOD,9600,115200,0,true,true,true,60000000,N_480,500000,Stop::SLOW,MeterKind::KENWOOD_ALL,SWR_KEN,N(SWR_KEN),PWR_480,N(PWR_480)},
  {"Icom IC-746",RigProto::CIV,9600,19200,0x56,true,false,false,174000000,N_CIV,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-746PRO / IC-7400",RigProto::CIV,9600,19200,0x66,true,false,false,174000000,N_CIV,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-756PRO",RigProto::CIV,9600,19200,0x5c,true,false,false,60000000,N_CIV,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-756PROII",RigProto::CIV,9600,19200,0x64,true,false,false,60000000,N_CIV,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-756PROIII",RigProto::CIV,9600,19200,0x6e,true,false,false,60000000,N_CIV,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Aerial-51 ALT-512",RigProto::KENWOOD,9600,9600,0,true,false,false,74000000,"One USB cable for control and sound. Select DIGI on the radio yourself: the program sets only the frequency."},
  {"Yaesu FT-817/817ND",RigProto::YAESU5,4800,38400,0,true,false,true,450000000,N_817,500000,Stop::TWO,MeterKind::YAESU_FLAG,0,0,PWR_857,N(PWR_857)},
  {"Yaesu FT-818/818ND",RigProto::YAESU5,4800,38400,0,true,false,true,450000000,N_817,500000,Stop::TWO,MeterKind::YAESU_FLAG,0,0,PWR_857,N(PWR_857)},
  {"Yaesu FT-897/897D",RigProto::YAESU5,4800,38400,0,true,false,true,450000000,N_857,500000,Stop::TWO,MeterKind::YAESU_FLAG,0,0,PWR_857,N(PWR_857)},
  {"Yaesu FT-847",RigProto::YAESU5,4800,57600,0,true,false,false,450000000,N_847,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,60,false},
  {"Yaesu FT-736R",RigProto::YAESU5,4800,4800,0,true,false,false,450000000,N_736,50000000,Stop::TWO,MeterKind::NONE,0,0,0,0,false,60,false},
  {"Yaesu FT-100/100D",RigProto::YAESU_OLD,4800,4800,0,true,false,true,450000000,N_100,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,60,true,8,false,6,KwMode::MD,&Y100},
  {"Yaesu FT-600",RigProto::YAESU_OLD,4800,4800,0,true,false,true,30000000,N_OLD,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,200,true,8,false,6,KwMode::MD,&Y600},
  {"Yaesu FT-747GX",RigProto::YAESU_OLD,4800,4800,0,true,false,false,30000000,N_747,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,60,true,8,false,6,KwMode::MD,&Y747},
  {"Yaesu FT-757GX",RigProto::YAESU_OLD,4800,4800,0,false,false,false,30000000,N_757,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,false,60,true,8,false,6,KwMode::MD,&Y757},
  {"Yaesu FT-757GXII",RigProto::YAESU_OLD,4800,4800,0,false,false,false,30000000,N_757B,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,60,true,8,false,6,KwMode::MD,&Y757},
  {"Yaesu FT-840",RigProto::YAESU_OLD,4800,4800,0,true,false,false,30000000,N_OLD,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,60,true,8,false,6,KwMode::MD,&Y840},
  {"Yaesu FT-890",RigProto::YAESU_OLD,4800,4800,0,true,false,false,30000000,N_OLD,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,60,true,8,false,6,KwMode::MD,&Y840},
  {"Yaesu FT-900",RigProto::YAESU_OLD,4800,4800,0,true,false,false,30000000,N_OLD,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,60,true,8,false,6,KwMode::MD,&Y840},
  {"Yaesu FT-920",RigProto::YAESU_OLD,4800,4800,0,true,false,true,60000000,N_920,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,80,true,8,false,6,KwMode::MD,&Y920},
  {"Yaesu FT-990",RigProto::YAESU_OLD,4800,4800,0,true,false,false,30000000,N_OLD,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,60,true,8,false,6,KwMode::MD,&Y990},
  {"Yaesu FT-1000/1000D",RigProto::YAESU_OLD,4800,4800,0,true,false,false,30000000,N_OLD,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,60,true,8,false,6,KwMode::MD,&Y990},
  {"Yaesu FT-1000MP",RigProto::YAESU_OLD,4800,4800,0,true,false,false,30000000,N_OLD,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,60,true,8,false,6,KwMode::MD,&Y1000MP},
  {"Yaesu FT-1000MP MARK-V",RigProto::YAESU_OLD,4800,4800,0,true,false,false,30000000,N_OLD,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,60,true,8,false,6,KwMode::MD,&Y1000MP},
  {"Yaesu FT-1000MP MARK-V Field",RigProto::YAESU_OLD,4800,4800,0,true,false,false,30000000,N_OLD,500000,Stop::TWO,MeterKind::NONE,0,0,0,0,true,60,true,8,false,6,KwMode::MD,&Y1000MP},
  {"Yaesu FT-450/450D",RigProto::YAESU_TEXT,38400,38400,0,true,true,true,60000000,N_YTA,500000,Stop::TWO,MeterKind::YAESU_TEXT,SWR_YT,N(SWR_YT),PWR_YA,N(PWR_YA),true,20,true,8},
  {"Yaesu FT-950",RigProto::YAESU_TEXT,38400,38400,0,true,true,true,60000000,N_YTA,500000,Stop::TWO,MeterKind::YAESU_TEXT,SWR_YT,N(SWR_YT),PWR_YA,N(PWR_YA),true,50,true,8},
  {"Yaesu FT-2000/2000D",RigProto::YAESU_TEXT,38400,38400,0,true,true,true,60000000,N_YTA,500000,Stop::TWO,MeterKind::YAESU_TEXT,SWR_YT,N(SWR_YT),PWR_Y2000,N(PWR_Y2000),true,20,true,8},
  {"Yaesu FT-891",RigProto::YAESU_TEXT,38400,38400,0,true,true,true,60000000,N_YTU,500000,Stop::TWO,MeterKind::YAESU_TEXT,SWR_YT,N(SWR_YT),PWR_YA,N(PWR_YA),true,50,true,9},
  {"Yaesu FT-991/991A",RigProto::YAESU_TEXT,38400,38400,0,true,true,true,450000000,N_YTU,500000,Stop::TWO,MeterKind::YAESU_TEXT,SWR_YT,N(SWR_YT),PWR_YA,N(PWR_YA),true,20,true,9},
  {"Yaesu FTDX9000",RigProto::YAESU_TEXT,38400,38400,0,true,true,true,60000000,N_YTA,500000,Stop::TWO,MeterKind::YAESU_TEXT,SWR_YT,N(SWR_YT),PWR_Y9000,N(PWR_Y9000),true,20,true,8},
  {"Yaesu FTDX5000",RigProto::YAESU_TEXT,38400,38400,0,true,true,true,60000000,N_YTA,500000,Stop::TWO,MeterKind::YAESU_TEXT,SWR_YT,N(SWR_YT),PWR_Y5000,N(PWR_Y5000),true,20,true,8},
  {"Yaesu FTDX1200",RigProto::YAESU_TEXT,38400,38400,0,true,true,true,60000000,N_YTA,500000,Stop::TWO,MeterKind::YAESU_TEXT,SWR_YT,N(SWR_YT),PWR_YA,N(PWR_YA),true,20,true,8},
  {"Yaesu FTDX3000",RigProto::YAESU_TEXT,38400,38400,0,true,true,true,60000000,N_YTU,500000,Stop::TWO,MeterKind::YAESU_TEXT,SWR_YT,N(SWR_YT),PWR_YA,N(PWR_YA),true,20,true,8},
  {"Yaesu FTDX101D/MP",RigProto::YAESU_TEXT,38400,38400,0,true,true,true,74800000,N_YTU,500000,Stop::TWO,MeterKind::YAESU_TEXT,SWR_Y101,N(SWR_Y101),PWR_Y101,N(PWR_Y101),true,20,true,9},
  {"Yaesu FTDX10",RigProto::YAESU_TEXT,38400,38400,0,true,true,true,74800000,N_YTU,500000,Stop::TWO,MeterKind::YAESU_TEXT,SWR_Y101,N(SWR_Y101),PWR_Y101,N(PWR_Y101),true,20,true,9},
  {"Yaesu FT-710",RigProto::YAESU_TEXT,38400,115200,0,true,true,true,74800000,N_YTU,500000,Stop::ONE,MeterKind::YAESU_TEXT,SWR_Y101,N(SWR_Y101),PWR_Y101,N(PWR_Y101),true,20,true,9},
  {"Yaesu FTX-1",RigProto::YAESU_TEXT,38400,115200,0,true,true,true,450000000,N_YTX,500000,Stop::ONE,MeterKind::YAESU_TEXT,SWR_YT,N(SWR_YT),0,0,true,50,true,9},
  {"Kenwood TS-50S",RigProto::KENWOOD,4800,57600,0,true,true,false,30000000,N_KOLD,500000,Stop::TWO},
  {"Kenwood TS-140S / TS-680S",RigProto::KENWOOD,4800,9600,0,true,true,false,60000000,N_KOLD,500000,Stop::TWO},
  {"Kenwood TS-440S",RigProto::KENWOOD,4800,4800,0,true,true,false,30000000,N_KOLD,500000,Stop::TWO},
  {"Kenwood TS-450S",RigProto::KENWOOD,4800,4800,0,true,true,false,30000000,N_KOLD,500000,Stop::TWO,MeterKind::KENWOOD,SWR_K30,N(SWR_K30)},
  {"Kenwood TS-690S",RigProto::KENWOOD,4800,4800,0,true,true,false,60000000,N_KOLD,500000,Stop::TWO,MeterKind::KENWOOD,SWR_K30,N(SWR_K30),0,0,true,50},
  {"Kenwood TS-711",RigProto::KENWOOD,4800,4800,0,true,true,false,174000000,N_KOLD,118000000,Stop::TWO},
  {"Kenwood TS-790",RigProto::KENWOOD,4800,4800,0,true,true,false,450000000,N_KOLD,118000000,Stop::TWO},
  {"Kenwood TS-811",RigProto::KENWOOD,4800,4800,0,true,true,false,450000000,N_KOLD,400000000,Stop::TWO},
  {"Kenwood TS-850S",RigProto::KENWOOD,4800,4800,0,true,true,false,30000000,N_KOLD,500000,Stop::TWO,MeterKind::KENWOOD,SWR_K30,N(SWR_K30),0,0,true,50},
  {"Kenwood TS-870S",RigProto::KENWOOD,9600,57600,0,true,true,false,30000000,N_KEN,500000,Stop::ONE,MeterKind::KENWOOD,SWR_K30,N(SWR_K30)},
  {"Kenwood TS-940S",RigProto::KENWOOD,4800,4800,0,true,true,false,30000000,N_KOLD,500000,Stop::TWO},
  {"Kenwood TS-950S/SDX",RigProto::KENWOOD,4800,4800,0,true,true,false,30000000,N_KOLD,500000,Stop::TWO,MeterKind::KENWOOD,SWR_K30,N(SWR_K30),0,0,true,50},
  {"Kenwood TS-590S",RigProto::KENWOOD,9600,115200,0,true,true,true,60000000,N_590,500000,Stop::ONE,MeterKind::KENWOOD_ALL,SWR_590,N(SWR_590),0,0,true,20,true,8,false,6,KwMode::MD_DA},
  {"Kenwood TS-590SG",RigProto::KENWOOD,9600,115200,0,true,true,true,60000000,N_590,500000,Stop::ONE,MeterKind::KENWOOD_ALL,SWR_590,N(SWR_590),0,0,true,20,true,8,false,6,KwMode::MD_DA},
  {"Kenwood TS-890S",RigProto::KENWOOD,9600,115200,0,true,true,true,74800000,N_590,500000,Stop::ONE,MeterKind::KENWOOD_RM2,SWR_890,N(SWR_890),0,0,true,20,true,8,false,6,KwMode::SF},
  {"Kenwood TS-990S",RigProto::KENWOOD,9600,115200,0,true,true,true,60000000,N_590,500000,Stop::ONE,MeterKind::KENWOOD_RM2,SWR_990,N(SWR_990),0,0,true,20,true,8,false,6,KwMode::OM},
  {"Icom IC-703",RigProto::CIV,9600,19200,0x68,true,false,false,60000000,N_CIV,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-705",RigProto::CIV,19200,115200,0xa4,true,false,true,450000000,N_USB,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-706",RigProto::CIV,9600,19200,0x48,false,false,false,174000000,N_CIVN},
  {"Icom IC-706MKII",RigProto::CIV,9600,19200,0x4e,false,false,false,174000000,N_CIVN},
  {"Icom IC-707",RigProto::CIV,1200,9600,0x3e,false,false,false,30000000,N_CIVN,500000,Stop::TWO},
  {"Icom IC-718",RigProto::CIV,9600,19200,0x5e,false,false,false,30000000,N_CIVN},
  {"Icom IC-725",RigProto::CIV,1200,9600,0x28,false,false,false,30000000,N_CIVN},
  {"Icom IC-726",RigProto::CIV,1200,1200,0x30,false,false,false,60000000,N_CIVN},
  {"Icom IC-728",RigProto::CIV,1200,9600,0x38,false,false,false,30000000,N_CIVN,500000,Stop::TWO},
  {"Icom IC-729",RigProto::CIV,1200,9600,0x3a,false,false,false,60000000,N_CIVN,500000,Stop::TWO},
  {"Icom IC-735",RigProto::CIV,1200,9600,0x4,false,false,false,30000000,N_CIVN,500000,Stop::ONE,MeterKind::NONE,0,0,0,0,true,20,true,8,true},
  {"Icom IC-736",RigProto::CIV,1200,19200,0x40,false,false,false,60000000,N_CIVN},
  {"Icom IC-737",RigProto::CIV,1200,19200,0x3c,false,false,false,30000000,N_CIVN},
  {"Icom IC-738",RigProto::CIV,1200,19200,0x44,false,false,false,30000000,N_CIVN},
  {"Icom IC-751/751A",RigProto::CIV,1200,9600,0x1c,false,false,false,30000000,N_751},
  {"Icom IC-756",RigProto::CIV,9600,19200,0x50,false,false,false,60000000,N_CIVN},
  {"Icom IC-761",RigProto::CIV,1200,9600,0x1e,false,false,false,30000000,N_CIVN},
  {"Icom IC-765",RigProto::CIV,1200,9600,0x2c,false,false,false,30000000,N_CIVN},
  {"Icom IC-775DSP",RigProto::CIV,1200,19200,0x46,false,false,false,30000000,N_CIVN},
  {"Icom IC-78",RigProto::CIV,9600,19200,0x62,false,false,false,30000000,N_CIVN},
  {"Icom IC-781",RigProto::CIV,1200,9600,0x26,false,false,false,30000000,N_CIVN},
  {"Icom IC-7100",RigProto::CIV,19200,19200,0x88,true,false,true,450000000,N_USB,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-7200",RigProto::CIV,9600,19200,0x76,true,false,true,60000000,N_USB,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV),true,20,true,8,false,4},
  {"Icom IC-7300MK2",RigProto::CIV,19200,115200,0xb6,true,false,true,74000000,N_USB,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-7410",RigProto::CIV,19200,19200,0x80,true,false,true,60000000,N_USB,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV),true,20,true,8,false,0x106},
  {"Icom IC-7600",RigProto::CIV,19200,19200,0x7a,true,false,true,60000000,N_USB,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-7610",RigProto::CIV,19200,115200,0x98,true,false,true,60000000,N_USB,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-7700",RigProto::CIV,19200,19200,0x74,true,false,true,60000000,N_CIV,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-7760",RigProto::CIV,19200,19200,0xb2,true,false,true,60000000,N_USB,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-7800",RigProto::CIV,19200,19200,0x6a,true,false,true,60000000,N_CIV,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-7850/7851",RigProto::CIV,19200,19200,0x8e,true,false,true,60000000,N_USB,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-905",RigProto::CIV,19200,115200,0xac,true,false,true,450000000,N_USB,118000000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-910H",RigProto::CIV,9600,19200,0x60,true,false,false,450000000,N_CIV,118000000},
  {"Icom IC-9100",RigProto::CIV,19200,19200,0x7c,true,false,true,450000000,N_USB,500000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-9700",RigProto::CIV,19200,38400,0xa2,true,false,true,450000000,N_USB,118000000,Stop::ONE,MeterKind::CIV,SWR_CIV,N(SWR_CIV),PWR_CIV,N(PWR_CIV)},
  {"Icom IC-970",RigProto::CIV,1200,19200,0x2e,false,false,false,450000000,N_CIVN,118000000},
  {"Icom IC-271",RigProto::CIV,1200,9600,0x20,false,false,false,174000000,N_751,118000000},
  {"Icom IC-275",RigProto::CIV,1200,9600,0x10,false,false,false,174000000,N_CIVN,118000000},
  {"Icom IC-471",RigProto::CIV,1200,9600,0x22,false,false,false,450000000,N_751,400000000},
  {"Icom IC-475",RigProto::CIV,1200,9600,0x14,false,false,false,450000000,N_CIVN,400000000},
  {"Icom IC-575",RigProto::CIV,1200,9600,0x16,false,false,false,60000000,N_CIVN,26000000}};
  static_assert(sizeof r/sizeof r[0]==(size_t)RigType::COUNT,"one line per radio"); return r[std::max(0,std::min((int)t,(int)RigType::COUNT-1))]; }
const char* kenwoodIdName(int id){ static const char* n[]={0,"TS-940S","TS-811","TS-711","TS-440S","R-5000","TS-140S/680S","TS-790","TS-950S","TS-850S","TS-450S","TS-690S","TS-950SDX","TS-50S",0,"TS-870S",0,"TS-570D","TS-570S","TS-2000","TS-480","TS-590S","TS-990S","TS-590SG","TS-890S"}; return id>0&&id<(int)(sizeof n/sizeof n[0])?n[id]:0; }
const std::deque<int>& rigOrder(){ static std::deque<int> o; if(o.empty()){ for(int i=0;i<(int)RigType::COUNT;i++) o.push_back(i); auto key=[](int i){ std::string s=rigInfo((RigType)i).name,k; for(size_t p=0;p<s.size();){ if(s[p]<'0'||s[p]>'9'){ k+=s[p++]; continue; } std::string n; while(p<s.size()&&s[p]>='0'&&s[p]<='9') n+=s[p++]; k+=std::string(6-std::min<size_t>(6,n.size()),'0')+n; } return k; }; std::sort(o.begin(),o.end(),[&](int a,int b){ return key(a)<key(b); }); } return o; }
std::string RigCodec::civ(const std::string& b) const { return std::string("\xFE\xFE",2)+(char)addr_+(char)0xE0+b+(char)0xFD; }
static std::string y5(int a,int b,int c,int d,int op){ char x[5]={(char)a,(char)b,(char)c,(char)d,(char)op}; return std::string(x,5); }
RigCommand RigCodec::setFreq(long long hz) const { const RigInfo& i=rigInfo(t_); if(hz<i.minHz||hz>i.maxHz) return {};
  if(i.proto==RigProto::KENWOOD) return {kenwood::setFreq(hz),0};
  if(i.proto==RigProto::YAESU5){ long long v=(hz+5)/10; int b[4]; for(int k=3;k>=0;k--){ b[k]=(int)(v%10+(v/10%10)*16); v/=100; } return {y5(b[0],b[1],b[2],b[3],0x01),i.ack?1:0}; }
  if(i.proto==RigProto::YAESU_OLD){ long long v=(hz+5)/10; int b[4]; for(int k=0;k<4;k++){ b[k]=(int)(v%10+(v/10%10)*16); v/=100; } return {y5(b[0],b[1],b[2],b[3],0x0A),0}; }
  if(i.proto==RigProto::YAESU_TEXT){ char b[32]; snprintf(b,sizeof b,"FA%0*lld;",digits_,hz); return {b,0}; }
  std::string s(1,(char)0x05); long long v=hz; for(int k=0;k<(i.civ4?4:5);k++){ s+=(char)(v%10+(v/10%10)*16); v/=100; } return {civ(s),1}; }
std::deque<RigCommand> RigCodec::setMode(int m) const { const RigInfo& i=rigInfo(t_); std::deque<RigCommand> q; if(m<1||m>9||m==8||!rigSetsMode(t_)) return q;
  if(i.proto==RigProto::KENWOOD){ bool d=data_&&m<=2; if(i.kw==KwMode::OM||i.kw==KwMode::SF){ char c=d?(m==1?'C':'D'):(char)('0'+m),b[32]; if(i.kw==KwMode::OM) snprintf(b,sizeof b,"OM0%c;",c); else { if(st.freq<=0) return q; snprintf(b,sizeof b,"SF0%011lld%c;",st.freq,c); } q.push_back({b,0}); } else { q.push_back({kenwood::setMode(m),0}); if(i.kw==KwMode::MD_DA) q.push_back({d?"DA1;":"DA0;",0}); } }
  else if(i.proto==RigProto::YAESU_TEXT) q.push_back({std::string("MD0")+(data_&&m==1?'8':data_&&m==2?'C':data_&&m==4&&i.maxHz>=144000000?'A':(char)('0'+m))+";",0});
  else if(i.proto==RigProto::YAESU_OLD){ static const int w[]={-1,0,1,2,3,4,5,6,-1,-1}; int v=w[m]<0?'x':(unsigned char)i.old->wr[w[m]]; if(data_&&m==2&&i.old->data>=0) v=i.old->data; if(v!='x') q.push_back({y5(0,0,0,v,0x0C),0}); }
  else if(i.proto==RigProto::YAESU5){ static const int y[]={-1,0x00,0x01,0x02,0x08,0x04,0x0A,0x03,-1,0x0A}; int v=data_&&m<=2?0x0A:data_&&m==4?0x0C:y[m]; if(v==0x0A&&!i.dataMode) return q; q.push_back({y5(v,0,0,0,0x07),i.ack?1:0}); }
  else { static const int c[]={-1,0x00,0x01,0x03,0x05,0x02,0x04,0x07,-1,0x08}; q.push_back({civ(std::string(1,(char)0x06)+(char)c[m]),1}); if(i.dataMode){ const char on=data_&&(m<=2||(m==4&&i.maxHz>=144000000)); char d[4]={0x1A,(char)i.dataSub,on,on}; q.push_back({civ(std::string(d,i.dataSub>255?3:4)),1}); } }
  return q; }
std::deque<RigCommand> RigCodec::set(long long hz,int mode) const { auto f=setFreq(hz); if(rigInfo(t_).kw==KwMode::SF){ RigCodec c(*this); c.st.freq=hz; auto q=f.tx.empty()?std::deque<RigCommand>():c.setMode(mode); return q; } /* the TS-890S takes both in one command */ auto q=setMode(mode); if(!f.tx.empty()) q.push_back(f); return q; }
std::deque<RigCommand> RigCodec::wake() const { if(t_==RigType::FT847||t_==RigType::FT736R) return {{y5(0,0,0,0,0),0}}; return {}; } // CAT on
RigCommand RigCodec::ptt(bool on) const { const RigInfo& i=rigInfo(t_); if(!i.catPtt) return {}; if(i.proto==RigProto::KENWOOD) return {i.dataMode&&on?data_?"TX1;":"TX0;":kenwood::ptt(on),0}; if(i.proto==RigProto::YAESU_TEXT) return {on?"TX1;":"TX0;",0}; if(i.proto==RigProto::YAESU_OLD) return {y5(0,0,0,on?1:0,0x0F),0}; if(i.proto==RigProto::YAESU5) return {y5(0,0,0,t_==RigType::FT847&&!on?1:0,on?0x08:0x88),i.ack?1:0}; char d[3]={0x1C,0x00,(char)(on?1:0)}; return {civ(std::string(d,3)),1}; }
RigCommand RigCodec::identify() const { return rigInfo(t_).proto==RigProto::KENWOOD||rigInfo(t_).proto==RigProto::YAESU_TEXT?RigCommand{kenwood::queryId(),0}:RigCommand{}; }
std::deque<RigCommand> RigCodec::poll() const { const RigInfo& i=rigInfo(t_); if(!i.canRead) return {}; if(i.proto==RigProto::KENWOOD){ std::deque<RigCommand> q={{kenwood::query(),0}}; if(i.kw==KwMode::OM) q.push_back({"OM0;",0}); if(i.kw==KwMode::SF) q.push_back({"SF0;",0}); return q; }
  if(i.proto==RigProto::YAESU_TEXT) return {{"FA;",0},{"MD0;",0},{"TX;",0}}; if(i.proto==RigProto::YAESU_OLD){ std::deque<RigCommand> q={{y5(0,0,0,i.old->ask,0x10),i.old->len}}; if(i.old->flag>=0) q.push_back({y5(0,0,0,i.old->flag,0xFA),i.old->flen}); return q; } if(i.proto==RigProto::YAESU5) return {{y5(0,0,0,0,0x03),5},{y5(0,0,0,0,0xF7),1}};
  std::deque<RigCommand> q={{civ(std::string(1,(char)0x03)),1},{civ(std::string(1,(char)0x04)),1}}; if(i.catPtt) q.push_back({civ(std::string("\x1C\x00",2)),1}); return q; }
double swrOfScale(double x,const double (*t)[2],int n){ if(x<=t[0][0]) return t[0][1]; for(int i=1;i<n;i++) if(x<=t[i][0]) return t[i-1][1]+(t[i][1]-t[i-1][1])*(x-t[i-1][0])/(t[i][0]-t[i-1][0]); return t[n-1][1]; }
std::deque<RigCommand> RigCodec::meterStart() const { if(meterKind(t_)==MeterKind::KENWOOD) return {{"RM1;",0}}; if(meterKind(t_)==MeterKind::KENWOOD_RM2) return {{"RM21;",0}}; return {}; } // selects SWR, on the radio's own display too. No answer.
std::deque<RigCommand> RigCodec::meterPoll() const { switch(meterKind(t_)){ case MeterKind::KENWOOD: case MeterKind::KENWOOD_ALL: case MeterKind::KENWOOD_RM2: { std::deque<RigCommand> q={{"RM;",0}}; if(t_==RigType::TS570) q.push_back({"SM;",0}); else if(rigInfo(t_).pwr) q.push_back({"SM0;",0}); return q; }
    case MeterKind::YAESU_TEXT: { bool n=t_==RigType::FTDX9000; std::deque<RigCommand> q={{n?"RM09;":"RM6;",0}}; if(rigInfo(t_).pwr) q.push_back({n?"RM08;":"RM5;",0}); return q; } case MeterKind::YAESU_FLAG: return {{y5(0,0,0,0,0xF7),1}}; case MeterKind::CIV: return {{civ(std::string("\x15\x12",2)),1},{civ(std::string("\x15\x11",2)),1}}; default: return {}; } }
RigPower rigPower(RigType t){ typedef RigType R; const PowerKind W=PowerKind::WATT; switch(t){
  case R::TS570: case R::TS2000: case R::TS870: case R::TS590S: case R::TS590SG: case R::TS890: return {W,5,100,100}; case R::TS480: return {W,5,100,200}; /* SAT and HX have the same number */ case R::TS990: return {W,5,200,200};
  case R::FT950: case R::FT891: case R::FT991: case R::FTDX1200: case R::FTDX3000: case R::FTDX10: case R::FT710: return {W,5,100,100}; case R::FTDX101: return {W,5,100,200}; /* D and MP */ case R::FTDX5000: return {PowerKind::WATT255,10,200,200}; case R::FTX1: return {PowerKind::HEAD,1,10,100};
  case R::IC7000: case R::IC7300: case R::IC746: case R::IC746PRO: case R::IC756PRO: case R::IC756PRO2: case R::IC756PRO3: case R::IC703: case R::IC705: case R::IC718: case R::IC7100: case R::IC7200: case R::IC7300MK2: case R::IC7410: case R::IC7600: case R::IC7610: case R::IC7700: case R::IC7760: case R::IC7800: case R::IC7851: case R::IC905: case R::IC910: case R::IC9100: case R::IC9700: return {PowerKind::PERCENT,0,100,100};
  default: return {}; } }
int RigCodec::powerLo() const { return rigPower(t_).kind==PowerKind::HEAD&&rfHead_==2?5:rigPower(t_).lo; }
int RigCodec::powerHi() const { RigPower p=rigPower(t_); if(p.kind==PowerKind::HEAD) return rfHead_==2?100:10; return rfMax>p.hi?p.top:p.hi; }
RigCommand RigCodec::powerAsk() const { switch(rigPower(t_).kind){ case PowerKind::NONE: return {}; case PowerKind::PERCENT: return {civ("\x14\x0A"),1}; default: return {"PC;",0}; } }
RigCommand RigCodec::powerSet(int v) const { PowerKind k=rigPower(t_).kind; if(k==PowerKind::NONE||rfPower<0) return {}; /* never before the radio has said what is set */ v=std::max(powerLo(),std::min(powerHi(),v)); char b[16];
  if(k==PowerKind::PERCENT){ int r=(v*255+50)/100; char d[4]={0x14,0x0A,(char)(r/100),(char)(r/10%10*16+r%10)}; return {civ(std::string(d,4)),1}; }
  if(k==PowerKind::HEAD) snprintf(b,sizeof b,"PC%d%03d;",rfHead_,v); else snprintf(b,sizeof b,"PC%03d;",k==PowerKind::WATT255?(v*255+100)/200:v); return {b,0}; }
void RigCodec::gotPower(int v){ rfPower=v; rfMax=std::max(rfMax,v); rfMiss=0; }
bool RigCodec::textPower(const std::string& r){ PowerKind k=rigPower(t_).kind; if(k==PowerKind::NONE||k==PowerKind::PERCENT||r.compare(0,2,"PC")) return false; auto d=[&](size_t i){ return r[i]>='0'&&r[i]<='9'; };
  if(k==PowerKind::HEAD){ if(r.size()!=7||(r[2]!='1'&&r[2]!='2')||!d(3)||!d(5)) return false; int v; if(r[4]=='.') v=r[3]-'0'+(r[5]>='5'); else if(d(4)) v=(r[3]-'0')*100+(r[4]-'0')*10+r[5]-'0'; else return false; if(v>100) return false; if(rfHead_!=r[2]-'0') rfMax=0; rfHead_=r[2]-'0'; gotPower(v); return true; }
  if(r.size()!=6||!d(2)||!d(3)||!d(4)) return false; int v=(r[2]-'0')*100+(r[3]-'0')*10+r[4]-'0'; if(k==PowerKind::WATT255){ if(v>255) return false; v=(v*200+127)/255; } if(v>rigPower(t_).top) return false; gotPower(v); return true; }
static bool bcd(int b){ return (b&15)<10&&(b>>4)<10; }
bool RigCodec::civFrame(const std::string& f){ auto u=[&](size_t k){ return (int)(unsigned char)f[k]; }; if(f.size()<4) return false; int to=u(0),from=u(1),cmd=u(2); size_t n=f.size()-3; // to from cmd data...
  if(from!=addr_||(to!=0xE0&&to!=0)) return false; // our own echo, or another station on the bus
  if(cmd==0x00||cmd==0x03){ if(n<4||n>5) return false; long long v=0; for(size_t k=n;k-->0;){ if(!bcd(u(3+k))) return false; v=v*100+(u(3+k)>>4)*10+(u(3+k)&15); } st.freq=v; st.valid=st.mode>0; }
  else if(cmd==0x01||cmd==0x04){ static const int k[]={1,2,5,3,6,4,4,7,9}; int m=u(3); st.mode=m<=8?k[m]:0; st.valid=st.freq>0; }
  else if(cmd==0x15&&n==3&&(u(3)==0x11||u(3)==0x12)){ if(!bcd(u(4))||!bcd(u(5))) return false; int v=((u(4)>>4)*10+(u(4)&15))*100+(u(5)>>4)*10+(u(5)&15); if(v>255) return false; meterMiss=0; if(u(3)==0x12){ m.swr=v?swrOfScale(v,rigInfo(t_).swr,rigInfo(t_).swrN):0; m.swrKnown=true; swrNew=true; } else m.power=(int)(swrOfScale(v,rigInfo(t_).pwr,rigInfo(t_).pwrN)+0.5); }
  else if(cmd==0x14&&n==3&&u(3)==0x0A&&rigPower(t_).kind==PowerKind::PERCENT){ if(!bcd(u(4))||!bcd(u(5))) return false; int v=((u(4)>>4)*10+(u(4)&15))*100+(u(5)>>4)*10+(u(5)&15); if(v>255) return false; gotPower((v*100+127)/255); }
  else if(cmd==0x1C&&n>=2&&u(3)==0) st.tx=u(4)==1; else return false;
  if(to==0xE0&&!due_.empty()) due_.pop_front(); return true; }
bool RigCodec::feedText(const std::string& r){ const RigInfo& i=rigInfo(t_); auto num=[&](size_t a,size_t n)->long long { if(r.size()<a+n+1) return -1; long long v=0; for(size_t k=a;k<a+n;k++){ if(r[k]<'0'||r[k]>'9') return -1; v=v*10+r[k]-'0'; } return v; };
  if(!r.compare(0,2,"FA")&&(r.size()==11||r.size()==12)){ long long v=num(2,r.size()-3); if(v<30000) return false; digits_=(int)r.size()-3; /* 8 or 9 digits: answer the way the radio does */ st.freq=v; st.valid=st.mode>0; return true; }
  if(textPower(r)) return true;
  if(!r.compare(0,3,"MD0")&&r.size()==5){ char c=r[3]; int m=c>='1'&&c<='7'?c-'0':c=='8'?1:c=='9'?9:c=='C'?2:c=='D'?5:c=='A'||c=='B'||c=='E'||c=='F'?4:0; if(!m) return false; st.mode=m; st.valid=st.freq>0; return true; } // 8 and C are the data modes on LSB and USB
  if(!r.compare(0,2,"TX")&&r.size()==4&&r[2]>='0'&&r[2]<='3'){ st.tx=r[2]!='0'; return true; } if(!r.compare(0,2,"ID")&&r.size()==7&&num(2,4)>0){ id=(int)num(2,4); return true; }
  if(!r.compare(0,2,"RM")&&i.meter==MeterKind::YAESU_TEXT){ bool n=t_==RigType::FTDX9000; size_t a=n?4:3; int w=n?(int)num(2,2):(int)num(2,1),v=(int)num(a,3); if(v<0||v>255) return false; if(w==(n?9:6)){ meterMiss=0; m.swrKnown=true; swrNew=true; m.swr=v?swrOfScale(v,i.swr,i.swrN):0; return true; } if(w==(n?8:5)&&i.pwr){ meterMiss=0; m.power=(int)(swrOfScale(v,i.pwr,i.pwrN)+0.5); return true; } }
  return false; }
bool RigCodec::feed(const char* p,size_t n){ bool ok=false; const RigInfo& i=rigInfo(t_);
  if(i.proto==RigProto::YAESU_TEXT){ sp_.feed(p,n); std::string r; while(sp_.next(r)) ok|=feedText(r); return ok; }
  if(i.proto==RigProto::KENWOOD){ sp_.feed(p,n); std::string r; while(sp_.next(r)){ if(int k=kenwood::parseId(r)){ id=k; ok=true; } if(textPower(r)) ok=true; kenwood::Status t; if(kenwood::parseIF(r,t)){ if(i.kw==KwMode::OM||i.kw==KwMode::SF){ t.mode=st.mode; t.valid=st.mode>0; } /* these say more about the mode than IF can */ st=t; ok=true; }
      if((i.kw==KwMode::OM&&r.size()==5&&!r.compare(0,3,"OM0"))||(i.kw==KwMode::SF&&r.size()==16&&!r.compare(0,3,"SF0"))){ char c=r[r.size()-2]; int m=0; if(c>='1'&&c<='9'&&c!='8') m=c-'0'; else if(c>='A'&&c<='L') m="661245124512"[c-'A']-'0'; if(m){ st.mode=m; st.valid=st.freq>0; ok=true; } }
      auto num=[&](size_t k){ int v=0; if(r.size()<k+5) return -1; for(size_t i=k;i+1<r.size();i++){ if(r[i]<'0'||r[i]>'9') return -1; v=v*10+r[i]-'0'; } return v; }; bool s570=t_==RigType::TS570;
      if(r.size()==8&&!r.compare(0,2,"RM")&&r[2]>='0'&&r[2]<='9'){ int v=num(3),w=r[2]-'0'; if(w==2&&meterKind(t_)==MeterKind::KENWOOD_RM2) w=1; else if(w==1&&meterKind(t_)==MeterKind::KENWOOD_RM2) w=9; if(v>=0){ ok=true; meterMiss=0; if(meterKind(t_)==MeterKind::KENWOOD) m.shown=w; if(w==1){ m.swrKnown=true; swrNew=true; m.swr=v?swrOfScale(s570?v*2.5:v,i.swr,i.swrN):0; if(s570) m.swrStep=std::min(v,8); } else if(meterKind(t_)==MeterKind::KENWOOD){ m.swr=0; m.swrKnown=false; m.swrStep=-1; } } }
      else if(!r.compare(0,2,"SM")&&r.size()==(s570?7u:8u)){ int v=num(s570?2:3); if(v>=0){ ok=true; if(s570) m.power=std::max(0,std::min(100,(int)(0.34+(((0.035*v-0.407)*v+5.074)*v)))); else if(i.pwr) m.power=(int)swrOfScale(v,i.pwr,i.pwrN); } } } return ok; }
  buf_.append(p,n); if(buf_.size()>2048) buf_.erase(0,buf_.size()-256);
  if(i.proto==RigProto::YAESU5||i.proto==RigProto::YAESU_OLD){ if(due_.empty()){ buf_.clear(); return false; } // these radios have no framing: answers are matched to what was asked
    while(!due_.empty()&&(int)buf_.size()>=due_.front().n){ Due d=due_.front(); due_.pop_front(); std::string r=buf_.substr(0,d.n); buf_.erase(0,d.n); int op=(unsigned char)d.cmd[4]; if(i.proto==RigProto::YAESU_OLD){ const OldYaesu& o=*i.old; auto u=[&](int k){ return (long long)(unsigned char)r[k]; }; if(op==0xFA){ st.tx=(u(o.fbyte)&o.fmask)!=0; ok=true; continue; }
        long long v=0; int c=(int)u(o.m)&o.mask,m=0; bool good=true; if(o.form==OldYaesu::BIN3) v=(u(o.f)<<16|u(o.f+1)<<8|u(o.f+2))*o.num/o.den; else if(o.form==OldYaesu::BIN4) v=(u(o.f)<<24|u(o.f+1)<<16|u(o.f+2)<<8|u(o.f+3))*o.num/o.den; else for(int k=0;k<4;k++){ int b=(int)u(o.form==OldYaesu::BCD?o.f+k:o.f+3-k); good&=bcd(b); v=v*100+(b>>4)*10+(b&15); } if(o.form==OldYaesu::BCDL) v*=10;
        if(i.old==&Y747) m=c==0x10?1:c==8?2:c==4?3:c==1?4:c==2?5:0; else if(i.old==&Y920){ switch(c){ case 0x00: m=1; break; case 0x40: m=2; break; case 0x01: m=7; break; case 0x41: m=3; break; case 0x02: case 0x42: m=5; break; case 0x03: case 0x43: m=4; break; case 0x04: case 0x44: m=1; break; case 0x05: case 0x45: m=2; break; case 0x06: case 0x46: m=4; break; } } else if(c<(int)strlen(o.rd)) m=o.rd[c]-'0';
        if((i.old==&Y100||i.old==&Y600)&&c==5) m=2; if(!good||!m||v<100000||v>470000000){ reset(); return ok; } st.freq=v; st.mode=m; st.valid=true; if(o.flag==-1) st.tx=(u(o.fbyte)&o.fmask)!=0; ok=true; continue; }
      if(op==0x03){ long long v=0; bool good=true; for(int k=0;k<4;k++){ int b=(unsigned char)r[k]; good&=bcd(b); v=v*100+(b>>4)*10+(b&15); } int m=0; switch((unsigned char)r[4]){ case 0: m=1; break; case 1: m=2; break; case 2: m=3; break; case 0x82: m=3; break; case 3: case 0x83: m=7; break; case 4: case 0x84: m=5; break; case 6: case 8: case 0x88: m=4; break; case 0x0A: m=data_?2:6; break; case 0x0C: m=4; break; default: good=false; } if(!good||v<10000){ reset(); return ok; } st.freq=v*10; st.mode=m; st.valid=true; ok=true; }
      else if(op==0xF7){ int b=(unsigned char)r[0]; st.tx=!(b&0x80); ok=true; meterMiss=0; if(st.tx&&i.meter==MeterKind::YAESU_FLAG){ m.power=(int)swrOfScale(b&15,PWR_857,9); m.swrFlag=(b&0x40)!=0; m.swrKnown=true; swrNew=true; m.swr=m.swrFlag?99:m.power>0?1:0; } } else { acks++; ok=true; } } return ok; }
  size_t e; while((e=buf_.find((char)0xFD))!=std::string::npos){ std::string f=buf_.substr(0,e); buf_.erase(0,e+1); size_t s=f.rfind("\xFE\xFE"); if(s==std::string::npos) continue; f=f.substr(s+2); if(f.size()==3&&(unsigned char)f[0]==0xE0&&(unsigned char)f[1]==addr_&&((unsigned char)f[2]==0xFB||(unsigned char)f[2]==0xFA)){ refused=(unsigned char)f[2]==0xFA; if(!refused) acks++; if(!due_.empty()) due_.pop_front(); ok=true; continue; } if(civFrame(f)) ok=true; }
  return ok; }
}
