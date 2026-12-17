#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <ctime>
#include <cstdio>
#include "bot.hpp"

using namespace geode::prelude;
namespace fs = std::filesystem;

static size_t g_botIdx = 0;
static long long g_botLastStep = -1;

static fs::path replayDir() {
    fs::path dir = fs::path(std::string(Mod::get()->getSaveDir().string())) / "replays";
    std::error_code ec;
    fs::create_directories(dir, ec);
    return dir;
}

static std::string autoName() {
    auto t = std::time(nullptr);
    auto lt = std::localtime(&t);
    char buf[48];
    if (lt) {
        std::strftime(buf, sizeof(buf), "replay_%Y%m%d_%H%M%S", lt);
    } else {
        std::snprintf(buf, sizeof(buf), "replay_%lld", static_cast<long long>(t));
    }
    return buf;
}

std::string botDirPath() {
    return replayDir().string();
}

std::vector<std::string> botList() {
    std::vector<std::string> out;
    std::error_code ec;
    for (auto& e : fs::directory_iterator(replayDir(), ec)) {
        if (e.path().extension() == ".vbot") out.push_back(e.path().stem().string());
    }
    std::sort(out.begin(), out.end());
    return out;
}

void botNew() {
    g_botInputs.clear();
    g_botName = autoName();
    g_botIdx = 0;
    g_botLastStep = -1;
}

bool botSave() {
    if (g_botInputs.empty()) return false;
    if (g_botName.empty()) g_botName = autoName();
    std::ofstream f(replayDir() / (g_botName + ".vbot"));
    if (!f) return false;
    f << "VBOT1\n";
    for (auto& in : g_botInputs) {
        f << in.step << ' ' << in.button << ' ' << (in.down ? 1 : 0) << ' ' << (in.p1 ? 1 : 0) << '\n';
    }
    return static_cast<bool>(f);
}

bool botLoad(std::string const& name) {
    std::ifstream f(replayDir() / (name + ".vbot"));
    if (!f) return false;
    std::string head;
    std::getline(f, head);
    if (head != "VBOT1") return false;
    std::vector<BotInput> list;
    std::string line;
    while (std::getline(f, line)) {
        std::istringstream ss(line);
        unsigned int step = 0;
        int button = 0;
        int down = 0;
        int p1 = 1;
        if (ss >> step >> button >> down >> p1) {
            BotInput in;
            in.step = step;
            in.button = button;
            in.down = down != 0;
            in.p1 = p1 != 0;
            list.push_back(in);
        }
    }
    g_botInputs = list;
    g_botName = name;
    g_botIdx = 0;
    g_botLastStep = -1;
    return true;
}

bool botDelete(std::string const& name) {
    std::error_code ec;
    return fs::remove(replayDir() / (name + ".vbot"), ec);
}

static bool isRealLevel(GJBaseGameLayer* layer) {
    return static_cast<GJBaseGameLayer*>(PlayLayer::get()) == layer;
}

class $modify(BotGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (g_botMode == BotMode::Record && isRealLevel(this)) {
            BotInput in;
            in.step = m_gameState.m_currentProgress;
            in.button = button;
            in.down = down;
            in.p1 = isPlayer1;
            g_botInputs.push_back(in);
        } else if (g_botMode == BotMode::Playback && isRealLevel(this)) {
            if (Mod::get()->getSavedValue<bool>("bot-ignore", false)) return;
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (g_botMode == BotMode::Playback && isRealLevel(this)) {
            long long step = static_cast<long long>(m_gameState.m_currentProgress);
            if (step != g_botLastStep) {
                g_botLastStep = step;
                while (g_botIdx < g_botInputs.size() && g_botInputs[g_botIdx].step <= static_cast<unsigned int>(step)) {
                    auto in = g_botInputs[g_botIdx];
                    g_botIdx++;
                    GJBaseGameLayer::handleButton(in.down, in.button, in.p1);
                }
            }
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};

class $modify(BotPlayLayer, PlayLayer) {
    void resetLevel() {
        PlayLayer::resetLevel();
        g_botIdx = 0;
        g_botLastStep = -1;
        if (g_botMode == BotMode::Record) g_botInputs.clear();
    }
};