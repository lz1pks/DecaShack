// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "help.h"
#include "embed.h"
namespace deca {
static std::vector<std::string> lines(const std::string& s){ std::vector<std::string> v(1); for(char c:s){ if(c=='\n') v.emplace_back(); else if(c!='\r') v.back()+=c; } if(v.back().empty()) v.pop_back(); return v; }
std::vector<HelpTopic> helpTopics(const std::string& ver){ std::vector<HelpTopic> v; for(std::string l:lines(embeddedText(TXT_HELP))){ for(size_t p;(p=l.find("{VERSION}"))!=std::string::npos;) l.replace(p,9,ver); if(l.compare(0,2,"# ")==0) v.push_back({l.substr(2),""}); else if(!v.empty()) v.back().text+=l+"\n"; }
  v.push_back({"Work of others: notices",embeddedText(TXT_THIRD),true}); v.push_back({"Licence: GNU GPL 3",embeddedText(TXT_GPL),true}); return v; }
// UTF-8 to RTF; **...** is bold
static std::string esc(const std::string& s,bool marks){ std::string o; bool bold=false; for(size_t i=0;i<s.size();){ unsigned char c=s[i]; if(marks&&c=='*'&&i+1<s.size()&&s[i+1]=='*'){ bold=!bold; o+=bold?"{\\b ":"}"; i+=2; continue; } if(c<128){ if(c=='\\'||c=='{'||c=='}') o+='\\'; if(c=='\t') o+="\\tab "; else if(c>=32) o+=(char)c; i++; continue; }
    int n=c>=0xF0?3:c>=0xE0?2:c>=0xC0?1:0; unsigned u=n==3?c&7:n==2?c&15:c&31; i++; for(;n>0&&i<s.size();n--,i++) u=u<<6|((unsigned char)s[i]&63); if(u>0xFFFF){ u-=0x10000; o+="\\u"+std::to_string((int)(short)(0xD800+(u>>10)))+"?"; u=0xDC00+(u&1023); } o+="\\u"+std::to_string((int)(short)u)+"?"; } if(bold) o+='}'; return o; }
std::string helpRtf(const HelpTopic& t,const std::string& font,const std::string& fix){ std::string o="{\\rtf1\\ansi\\ansicpg1252\\deff0{\\fonttbl{\\f0\\fnil "+font+";}{\\f1\\fmodern "+fix+";}}{\\colortbl;\\red0\\green80\\blue150;}\\uc1\n"; const std::string h="\\pard\\sb";
  o+="\\pard\\sa160\\f0\\b\\cf1\\fs30 "+esc(t.title,false)+"\\b0\\cf0\\par\n"; if(t.plain){ o+="\\pard\\f1\\fs17\n"; for(auto&l:lines(t.text)) o+=esc(l,false)+"\\par\n"; return o+"}"; }
  for(auto&l:lines(t.text)){ if(l.empty()) continue; if(l.compare(0,3,"## ")==0) o+=h+"160\\sa60\\f0\\b\\cf1\\fs22 "+esc(l.substr(3),false)+"\\b0\\cf0\\par\n"; else if(l.compare(0,2,"- ")==0) o+="\\pard\\sa50\\li300\\fi-200\\tx300\\f0\\fs20 \\u8226?\\tab "+esc(l.substr(2),true)+"\\par\n"; else o+="\\pard\\sa110\\f0\\fs20 "+esc(l,true)+"\\par\n"; } return o+"}"; }
}
