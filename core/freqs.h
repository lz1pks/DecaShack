// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Usual dial frequencies (Hz, USB) loaded for each mode and band. 0 = no usual frequency known. Conventions, not rules: the band plan decides.
#pragma once
namespace deca {
static const int NBANDS=13,NMODES=12; struct Band { const wchar_t* name; long long lo,hi; };
static const Band BANDS[NBANDS]={{L"160 m",1800000,2000000},{L"80 m",3500000,4000000},{L"60 m",5250000,5450000},{L"40 m",7000000,7300000},{L"30 m",10100000,10150000},{L"20 m",14000000,14350000},{L"17 m",18068000,18168000},{L"15 m",21000000,21450000},{L"12 m",24890000,24990000},{L"10 m",28000000,29700000},{L"6 m",50000000,54000000},{L"2 m",144000000,148000000},{L"70 cm",420000000,450000000}};
inline int bandOf(long long f){ for(int i=0;i<NBANDS;i++) if(f>=BANDS[i].lo&&f<=BANDS[i].hi) return i; return -1; }
// rows: FT8, FT2, PSK31, Stork (suggestions), CW (frequency of the signal itself; the dial is set lower by the tone pitch), FT4, JS8, RTTY (middle of the usual range; bands without a dependable source are left empty), Olivia (8/250, list of the Olivia group), WSPR (from WSJT-X; 60 m is the newer one of the two in use), Stork FM narrow and wide (suggestions inside the digital segments of the IARU Region 1 band plan; wide needs more than the 12 kHz that 2 m allows)
static const long long USUAL[NMODES][NBANDS]={
  {1840000,3573000,0,7074000,10136000,14074000,18100000,21074000,24915000,28074000,50313000,144174000,432174000},
  {1843000,3578000,5360000,7052000,10144000,14084000,18108000,21144000,24923000,28184000,0,0,0},
  {1838000,3580000,0,7040000,10142000,14070000,18097000,21070000,24920000,28120000,50290000,0,0},
  {0,3605000,0,7054000,0,14107000,18113000,21112000,24932000,28305000,0,0,0},
  {1836000,3560000,0,7030000,10116000,14060000,18086000,21060000,24906000,28060000,50060000,144060000,0},
  {0,3575000,5357000,7047500,10140000,14080000,18104000,21140000,24919000,28180000,50318000,144170000,0},
  {1842000,3578000,0,7078000,10130000,14078000,18104000,21078000,24922000,28078000,50318000,144178000,0},
  {0,0,0,7040000,10146000,14086000,0,21085000,0,28085000,0,0,0},
  {0,3581500,0,7071500,10141500,14071500,18101500,21071500,0,28121500,0,0,0},
  {1836600,3568600,5364700,7038600,10138700,14095600,18104600,21094600,24924600,28124600,50293000,144489000,0},
  {0,0,0,0,0,0,0,0,0,0,0,144925000,433700000},
  {0,0,0,0,0,0,0,0,0,0,0,0,433650000}};
inline long long usualDial(int mode,int band,int pitch){ if(mode<0||mode>=NMODES||band<0||band>=NBANDS) return 0; long long f=USUAL[mode][band]; return f&&mode==4?f-pitch:f; }
}
