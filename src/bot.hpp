#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include <vector>

enum class BotMode { Disabled = 0, Record = 1, Playback = 2 };

struct BotInput {
    unsigned int step = 0;
    int button = 1;
    bool down = false;
    bool p1 = true;
};

inline BotMode g_botMode = BotMode::Disabled;
inline std::vector<BotInput> g_botInputs;
inline std::string g_botName;
inline int g_botSel = 0;

std::vector<std::string> botList();
std::string botDirPath();
void botNew();
bool botSave();
bool botLoad(std::string const& name);
bool botDelete(std::string const& name);