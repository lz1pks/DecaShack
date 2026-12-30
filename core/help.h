// DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
// The texts of the help window: topics from data/help.txt, made into RTF. No window here.
#pragma once
#include <string>
#include <vector>
namespace deca {
struct HelpTopic { std::string title,text; bool plain=false; }; // plain: a licence text, shown line by line as it is
std::vector<HelpTopic> helpTopics(const std::string& version);
std::string helpRtf(const HelpTopic& t,const std::string& font,const std::string& fixedFont);
}
