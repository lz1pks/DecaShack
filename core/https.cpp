// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "https.h"
#include "embed.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#include "mbedtls/error.h"
#include "mbedtls/net_sockets.h"
#include "mbedtls/ssl.h"
#include "psa/crypto.h"
namespace deca {
int httpsRequest(const std::string& host,const std::string& method,const std::string& path,const std::string& body,const std::string& agent,std::string& ans,std::string& err,const HttpsOptions& o){
  struct Ctx { mbedtls_net_context net; mbedtls_ssl_context ssl; mbedtls_ssl_config conf; mbedtls_x509_crt ca; mbedtls_entropy_context ent; mbedtls_ctr_drbg_context rng; Ctx(){ mbedtls_net_init(&net); mbedtls_ssl_init(&ssl); mbedtls_ssl_config_init(&conf); mbedtls_x509_crt_init(&ca); mbedtls_entropy_init(&ent); mbedtls_ctr_drbg_init(&rng); } ~Ctx(){ mbedtls_ssl_free(&ssl); mbedtls_ssl_config_free(&conf); mbedtls_x509_crt_free(&ca); mbedtls_ctr_drbg_free(&rng); mbedtls_entropy_free(&ent); mbedtls_net_free(&net); } } c;
  ans.clear(); err.clear(); auto fail=[&](const char* w,int r){ char b[160]=""; mbedtls_strerror(r,b,sizeof b); err=std::string(w)+": "+b; return 0; }; int r;
  if(psa_crypto_init()!=PSA_SUCCESS){ err="encryption could not start"; return 0; }
  if((r=mbedtls_ctr_drbg_seed(&c.rng,mbedtls_entropy_func,&c.ent,(const unsigned char*)"DecaShack",9))) return fail("random numbers",r);
  if(!o.plain){ const std::string& pem=embedded(EMB_CACERT); if(mbedtls_x509_crt_parse(&c.ca,(const unsigned char*)pem.c_str(),pem.size()+1)<0||!c.ca.raw.p){ err="built-in certificates unreadable"; return 0; }
  if(!o.extraCa.empty()) mbedtls_x509_crt_parse(&c.ca,(const unsigned char*)o.extraCa.c_str(),o.extraCa.size()+1); }
  if((r=mbedtls_net_connect(&c.net,(o.connectTo.empty()?host:o.connectTo).c_str(),std::to_string(o.port).c_str(),MBEDTLS_NET_PROTO_TCP))) return fail("no connection to the server",r);
  if(!o.plain){ if((r=mbedtls_ssl_config_defaults(&c.conf,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT))) return fail("TLS",r);
  mbedtls_ssl_conf_authmode(&c.conf,MBEDTLS_SSL_VERIFY_REQUIRED); mbedtls_ssl_conf_ca_chain(&c.conf,&c.ca,0); mbedtls_ssl_conf_rng(&c.conf,mbedtls_ctr_drbg_random,&c.rng); mbedtls_ssl_conf_read_timeout(&c.conf,(uint32_t)o.timeoutMs);
  if((r=mbedtls_ssl_setup(&c.ssl,&c.conf))||(r=mbedtls_ssl_set_hostname(&c.ssl,host.c_str()))) return fail("TLS",r); mbedtls_ssl_set_bio(&c.ssl,&c.net,mbedtls_net_send,mbedtls_net_recv,mbedtls_net_recv_timeout);
  while((r=mbedtls_ssl_handshake(&c.ssl))) if(r!=MBEDTLS_ERR_SSL_WANT_READ&&r!=MBEDTLS_ERR_SSL_WANT_WRITE){ uint32_t f=mbedtls_ssl_get_verify_result(&c.ssl); if(f&&f!=0xFFFFFFFFu){ err=f&(MBEDTLS_X509_BADCERT_EXPIRED|MBEDTLS_X509_BADCERT_FUTURE)?"certificate date does not fit: check the PC date":"the server's certificate is not trusted; nothing was sent"; return 0; } return fail("secure connection failed",r); } }
  auto wr=[&](const unsigned char* p,size_t n){ return o.plain?mbedtls_net_send(&c.net,p,n):mbedtls_ssl_write(&c.ssl,p,n); }; auto rd=[&](unsigned char* p,size_t n){ return o.plain?mbedtls_net_recv_timeout(&c.net,p,n,(uint32_t)o.timeoutMs):mbedtls_ssl_read(&c.ssl,p,n); };
  std::string q=method+" "+path+" HTTP/1.1\r\nHost: "+host+"\r\nUser-Agent: "+agent+"\r\nAccept: */*\r\nConnection: close\r\n"; if(!body.empty()||method=="POST") q+="Content-Type: application/x-www-form-urlencoded\r\nContent-Length: "+std::to_string(body.size())+"\r\n"; q+="\r\n"+body;
  for(size_t p=0;p<q.size();){ r=wr((const unsigned char*)q.data()+p,q.size()-p); if(r>0) p+=r; else if(r!=MBEDTLS_ERR_SSL_WANT_READ&&r!=MBEDTLS_ERR_SSL_WANT_WRITE) return fail("sending",r); }
  std::string in; unsigned char b[4096]; size_t he=std::string::npos; long len=-1; bool chunk=false; auto low=[](std::string s){ for(auto&x:s) x=(char)tolower((unsigned char)x); return s; };
  for(;;){ r=rd(b,sizeof b); if(r==MBEDTLS_ERR_SSL_WANT_READ||r==MBEDTLS_ERR_SSL_WANT_WRITE||r==MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET) continue; if(r==0||r==MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY||r==MBEDTLS_ERR_SSL_CONN_EOF||(r==MBEDTLS_ERR_NET_CONN_RESET&&he!=std::string::npos)) break; if(r<0) return fail("no answer",r); in.append((char*)b,r); if(in.size()>(4u<<20)){ err="answer too long"; return 0; }
    if(he==std::string::npos&&(he=in.find("\r\n\r\n"))!=std::string::npos){ std::string h=low(in.substr(0,he)); size_t p=h.find("\r\ncontent-length:"); if(p!=std::string::npos) len=atol(h.c_str()+p+17); chunk=h.find("\r\ntransfer-encoding: chunked")!=std::string::npos; } if(he!=std::string::npos){ if(!chunk&&len>=0&&in.size()>=he+4+(size_t)len) break; if(chunk&&in.size()>=he+5&&in.compare(in.size()-5,5,"0\r\n\r\n")==0) break; } }
  if(!o.plain) mbedtls_ssl_close_notify(&c.ssl); if(he==std::string::npos||in.compare(0,5,"HTTP/")){ err="no proper answer from the server"; return 0; } int st=atoi(in.c_str()+in.find(' ')+1); std::string d=in.substr(he+4); if(!chunk){ if(len>=0&&d.size()<(size_t)len){ err="answer cut off"; return 0; } ans=d; return st; }
  for(size_t p=0;p<d.size();){ size_t e=d.find("\r\n",p); if(e==std::string::npos) break; long n=strtol(d.c_str()+p,0,16); if(n<=0) break; ans+=d.substr(e+2,n); p=e+2+n+2; } return st; }
}
