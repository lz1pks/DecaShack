// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// One HTTPS (or, only when asked for, HTTP) request with certificate checking. Own TLS (mbedTLS), because the one in Windows 7 may be too old for these sites.
#pragma once
#include <string>
namespace deca {
struct HttpsOptions { int port=443; std::string connectTo; std::string extraCa; int timeoutMs=30000; bool plain=false; }; // plain: without encryption, only for public data.  connectTo and extraCa: tests only
int httpsRequest(const std::string& host,const std::string& method,const std::string& path,const std::string& body,const std::string& agent,std::string& answer,std::string& err,const HttpsOptions& o=HttpsOptions()); // HTTP status, or 0 with err
}
