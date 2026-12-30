// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// Compressed data files linked into the program
#pragma once
#include <string>
namespace deca { const std::string& embedded(int which); enum { TXT_HELP=0, TXT_THIRD=1, TXT_GPL=2 }; std::string embeddedText(int which); /* plain text files, never compressed */ enum { EMB_JS8WORDS=0, EMB_CACERT=1, EMB_CTY=2, EMB_MAP=3 }; }
