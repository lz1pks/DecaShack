// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#include "embed.h"
#include <zlib.h>
#include <mutex>
#define STR2(x) #x
#define STR(x) STR2(x)
#define SYM(n) STR(__USER_LABEL_PREFIX__) n
#ifdef _WIN32
#define SEC ".section .rdata,\"dr\"\n"
#else
#define SEC ".section .rodata\n"
#endif
#define BIN(name,file) __asm__(SEC ".globl " SYM(#name) "\n.globl " SYM(#name "_end") "\n.balign 4\n" SYM(#name) ":\n.incbin \"" file "\"\n" SYM(#name "_end") ":\n.byte 0\n.text\n"); extern "C" const unsigned char name[],name##_end[];
BIN(deca_js8words,"data/js8words.z")
BIN(deca_cacert,"data/cacert.z")
BIN(deca_cty,"data/cty.z")
BIN(deca_map,"data/map.z")
BIN(deca_help,"data/help.txt")
BIN(deca_third,"THIRD-PARTY.txt")
BIN(deca_gpl,"LICENSE")
namespace deca {
std::string embeddedText(int w){ static const struct{ const unsigned char *a,*b; } T[3]={{deca_help,deca_help_end},{deca_third,deca_third_end},{deca_gpl,deca_gpl_end}}; return std::string((const char*)T[w].a,(const char*)T[w].b); }
const std::string& embedded(int w){ static std::string s[4]; static std::once_flag f[4]; std::call_once(f[w],[w]{ static const struct{ const unsigned char *a,*b; size_t max; } T[4]={{deca_js8words,deca_js8words_end,3500000},{deca_cacert,deca_cacert_end,400000},{deca_cty,deca_cty_end,600000},{deca_map,deca_map_end,1000000}}; std::string o(T[w].max,0); z_stream z{}; inflateInit(&z); z.next_in=(Bytef*)T[w].a; z.avail_in=(uInt)(T[w].b-T[w].a); z.next_out=(Bytef*)&o[0]; z.avail_out=(uInt)o.size(); int r=inflate(&z,Z_FINISH); if(r==Z_STREAM_END) o.resize(z.total_out); else o.clear(); inflateEnd(&z); s[w]=o; }); return s[w]; }
}
