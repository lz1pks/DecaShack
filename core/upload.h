// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// QRZ.com logbook and eQSL.cc: what to send and what the answers mean. No network here.
#pragma once
#include "adif.h"
namespace deca {
enum class Service { QRZ=0, EQSL=1 };
struct Account { std::string qrzKey,eqslUser,eqslPass,eqslNick; bool ready(Service s) const { return s==Service::QRZ?!qrzKey.empty():!eqslUser.empty()&&!eqslPass.empty(); } };
struct WebRequest { std::string host,method,path,body; };
enum class Verdict { OK, HAVE, REJECTED, LOGIN, RETRY }; // RETRY: temporary, try again later
struct WebResult { Verdict v=Verdict::RETRY; std::string text; };
std::string urlEncode(const std::string& s);
WebRequest uploadRequest(Service s,const Account& a,const Adif& qso);
WebResult uploadResult(Service s,int httpStatus,const std::string& body);
inline const char* serviceName(Service s){ return s==Service::QRZ?"QRZ.com":"eQSL.cc"; }
}
