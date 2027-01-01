// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// The help texts: all topics there, version filled in, RTF well formed, and the copyright notices complete.
#include "../core/help.h"
#include <cstdio>
#include <set>
using namespace deca; typedef std::string S; static int bad=0,n=0; static void ok(bool c,const S& w){ n++; if(!c){ bad++; printf("FAIL %s\n",w.c_str()); } }
int main(){ auto v=helpTopics("9.8"); std::set<S> names; S all; ok(v.size()==25,"number of topics "+std::to_string(v.size())); for(auto&t:v){ ok(names.insert(t.title).second,"twice: "+t.title); ok(t.text.size()>100,"empty: "+t.title); ok(t.text.find("{VERSION}")==S::npos,"version: "+t.title); all+=t.text; int depth=0,least=1; bool ascii=true; S r=helpRtf(t,"Tahoma","Consolas"); for(size_t i=0;i<r.size();i++){ if(r[i]=='\\'){ i++; continue; } depth+=(r[i]=='{')-(r[i]=='}'); if(i+1<r.size()&&depth<least) least=depth; ascii&=(unsigned char)r[i]<128; } ok(depth==0&&least>=0&&ascii,"RTF: "+t.title); ok(t.plain||r.find("**")==S::npos,"bold marks: "+t.title); }
  for(const char* m:{"FT8","JS8","PSK31","RTTY","Olivia","CW","WSPR","Stork HF","Stork FM"}){ bool f=false; for(auto&t:v) f|=t.title.find(m)!=S::npos; ok(f,S("no topic for ")+m); }
  HelpTopic q; q.title="{a\\b}"; q.text="x **y** \xD0\x96 \xF0\x9F\x98\x80 {MY}\n"; S r=helpRtf(q,"F","G"); ok(r.find("\\{a\\\\b\\}")!=S::npos,"title escaped"); ok(r.find("x {\\b y} \\u1046? \\u-10179?\\u-8704? \\{MY\\}")!=S::npos,"text escaped: "+r);
  for(const char* m:{"Copyright (C) 2026 LZ1PKS","WITHOUT ANY WARRANTY","look-and-feel of WSJT-X","material Copyright (C)","Karlis Goba","Goba","Mark Borgerding","Mbed TLS","Jean-loup Gailly","Jim Reisert","Natural Earth","Michael Bostock","MPL/2.0","mingw-w64 project","Lockless Inc.","GCC Runtime Library Exception","Hamlib Group","W1HKJ","SP9VRC","GNU GENERAL PUBLIC LICENSE","END OF TERMS AND CONDITIONS"}) ok(all.find(m)!=S::npos,S("notice missing: ")+m);
  printf("help: %d topics, %d checks, %d failed\n",(int)v.size(),n,bad); return bad!=0; }
