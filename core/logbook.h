// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// The contacts of log.adi as rows for the log window: parse, search, sort
#pragma once
#include "adif.h"
namespace deca {
enum LogCol { LC_DATE=0,LC_UTC,LC_CALL,LC_COUNTRY,LC_BAND,LC_MODE,LC_FREQ,LC_SENT,LC_RCVD,LC_GRID,LC_KM,LC_COUNT };
struct LogRow { std::string c[LC_COUNT]; std::string key; size_t at=0,len=0; }; // key: everything in upper case, for the search
std::vector<LogRow> logRows(const std::string& adif);                                                        // in the order of the file
std::vector<int> logFind(const std::vector<LogRow>& r,const std::string& words,const std::string& band,const std::string& mode); // every word must occur somewhere; empty = all
void logSort(const std::vector<LogRow>& r,std::vector<int>& ix,int col,bool down);
// Contacts of another program's ADIF file that are not in the log yet. The same contact: same call, band and mode, less than 30 minutes apart (programs differ in what they write as the time).
// confirm: a card or LoTW confirmation in the file for a contact the log already has; kept in a file of its own, so that the log is never rewritten.
struct LogImport { std::string add,confirm; int total=0,added=0,have=0,bad=0,confirmed=0; std::string firstBad; };
LogImport logImport(const std::string& log,const std::string& confirmations,const std::string& file);
// Changing the log. Only the record concerned is touched; every other byte of the file stays as it is, fields this program does not know included.
struct LogForm { std::string call,date,time,band,mode,freq,sent,rcvd,grid,comment; }; // date 2026-12-24, time 10:15 or 10:15:30
LogForm logForm(const Adif& r); const std::vector<std::string>& logModes();
std::string logChanges(const Adif& old,LogForm f,const std::string& today,Adif& change); // compares with the old contact. Returns what is wrong, or "" and the fields to write (empty value: remove)
std::string adifEdit(const std::string& record,const Adif& change);
bool logReplace(std::string& log,const LogRow& r,const std::string& record); // "" deletes the contact. False: the file is not what the row was read from
std::string dropConfirmation(const std::string& confirmations,const Adif& old,const std::string& newLog); // without the confirmation of a contact that is no longer in the log
std::string logAdif(const std::string& log,const std::vector<LogRow>& r,std::vector<int> ix,const std::string& version);
std::string logCsv(const std::string& log,const std::vector<LogRow>& r,const std::vector<int>& ix,char sep); // UTF-8 with byte order mark, as Excel wants it
inline bool imported(const Adif& r){ return !adifGet(r,"APP_DECASHACK_IMPORTED").empty(); } // such contacts are never uploaded from here
}
