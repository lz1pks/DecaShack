// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// What a contact achieved: data rate now, average, lowest and highest, SNR and time; one line per contact in contacts.csv, and the statistics made from them.
#pragma once
#include <deque>
#include <string>
#include <vector>
namespace deca {
struct RateWindow { double len,gap; }; // seconds: the rate is that of the last len seconds; after gap seconds without data the flow is over
RateWindow rateWindow(int mode); // the mode numbers of the program
class RateMeter { public: explicit RateMeter(RateWindow w={10,5}):w_(w){} // user data, spread over the time it needed on the air
  void add(double from,double to,double bits); void cut(){ cut_=true; } /* what comes next is a new flow */ double now(double t) const; bool any() const { return bits_>0; } double bits() const { return bits_; } double first() const { return first_; } double last() const { return last_; }
  double highest() const,lowest() const; // over full windows inside a flow of data, pauses between overs do not count; if no flow was that long, the flows as a whole
private: struct E{ double a,b,n; }; RateWindow w_; std::deque<E> e_; double bits_=0,first_=0,last_=0,flow_=0,fbits_=0,hi_=-1,lo_=-1,shi_=-1,slo_=-1; bool cut_=false; double rate(double a,double b) const; void over(double& hi,double& lo) const; };
// The course of a contact: data and SNR for each step of time. rxSecs: how much of the step the other station filled with data
struct CourseStep { double tx=0,rx=0,snr=0; bool has=false; int level=-1; double rxSecs=0; }; std::string courseText(const std::vector<CourseStep>& v); std::vector<CourseStep> courseRead(const std::string& s);
struct Contact { double start=0; int secs=0; std::string call,grid,band,mode,type,sent,rcvd,myCall,myGrid; double km=-1,mhz=0,bitsTx=0,bitsRx=0,avg=0,hi=0,lo=0; bool hasSnr=false; double snr=0,snrLo=0,snrHi=0; int blkTx=0,blkRep=0,blkRx=0,blkBad=0; /* Stork: blocks sent, of these repeated; received, of these not readable */ std::string power,swr; /* highest while sending: "45 W", "60 %"; "1.3", "~1.5", "ok", "high" */ int step=0; std::string course; std::string line; }; // line: as in the file, without the line end
class ContactMeter { public: // one contact at a time
  void begin(const std::string& call,int mode,double t,bool timed); // timed: the time of the contact runs from begin to end (a connection), not from the first to the last data
  void clear(){ call_.clear(); } bool active() const { return !call_.empty(); } const std::string& call() const { return call_; }
  void flow(bool tx,double from,double to,double bits); void snr(double db,double t=-1); void level(int l,double t); const std::vector<CourseStep>& course() const { return cs_; } int step() const { return st_; } bool hasSnr() const { return sn_>0; } double average(double t) const; double seconds(double t) const; const RateMeter& rate() const { return r_; }
  bool worth() const { return timed_||(tx_>0&&rx_>0); } // something went both ways
  bool end(double t,Contact& c); // fills in what was measured; false: not a contact
private: std::string call_; bool timed_=false,turn_=false,dir_=false; double t0_=0,tx_=0,rx_=0,s_=0,sl_=0,sh_=0; int sn_=0; RateMeter r_; std::vector<CourseStep> cs_; std::vector<int> cn_; int st_=10; double c0_=-1,rxEnd_=-1e18; int at(double t); };
double contactRepeats(const Contact& c); /* per cent of the blocks, -1: none */ bool contactsHead(std::string& file); /* true: had the heading of version 2.9, now the new one */ extern const char* const CONTACT_HEAD; std::string contactLine(const Contact& c); std::vector<Contact> contactsRead(const std::string& file); // lines that cannot be read are left out, but stay in the file
bool contactsRemove(std::string& file,const std::vector<std::string>& lines); // each line once; false: one was not there, nothing changed
std::string contactsCsv(const std::vector<Contact>& c,const std::vector<int>& ix,char sep); // for Excel
enum ContactCol { CC_DATE=0,CC_UTC,CC_CALL,CC_COUNTRY,CC_BAND,CC_MODE,CC_TYPE,CC_TIME,CC_AVG,CC_LO,CC_HI,CC_SNR,CC_SNRLO,CC_SNRHI,CC_TX,CC_RX,CC_REP,CC_POWER,CC_SWR,CC_KM,CC_GRID,CC_MHZ,CC_RSTS,CC_RSTR,CC_COUNT };
std::string contactCell(const Contact& c,int col); std::vector<int> contactsFind(const std::vector<Contact>& c,const std::string& words,const std::string& band,const std::string& mode); void contactsSort(const std::vector<Contact>& c,std::vector<int>& ix,int col,bool down);
enum StatBy { BY_MODE=0,BY_TYPE,BY_BAND,BY_SNR,BY_KM,BY_COUNTRY,BY_CALL,BY_HOUR,BY_MONTH,BY_COUNT }; extern const char* const STAT_NAME[BY_COUNT];
struct Stat { std::string key; double order=0; int n=0; double secs=0,bits=0,hi=0,lo=0,snr=0,km=0; int nSnr=0,nKm=0; long long blk=0,rep=0; }; std::vector<Stat> contactStats(const std::vector<Contact>& c,const std::vector<int>& ix,int by); // the last one is the total
std::string statCell(const Stat& s,int col); static const int STAT_COLS=11; extern const char* const STAT_HEAD[STAT_COLS];
std::string rateText(double bps),timeText(double secs);
}
