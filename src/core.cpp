#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <ctime>
#include <chrono>
#include <thread>
#include <algorithm>
#include "common.hpp"

static CCLabelBMFont* g_hud = nullptr;
static float g_acc = 0.f;
static int g_frames = 0;
static int64_t g_appliedFps = 0;
static auto g_start = std::chrono::steady_clock::now();
static auto g_last = std::chrono::steady_clock::now();

static void applyFps(int64_t fps) {
    if (fps < 30) fps = 30;
    CCDirector::get()->setAnimationInterval(1.0 / static_cast<double>(fps));
}

static bool pauseOpen() {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) return false;
    auto kids = scene->getChildren();
    if (!kids) return false;
    for (auto child : CCArrayExt<CCNode*>(kids)) {
        if (typeinfo_cast<PauseLayer*>(child)) return true;
    }
    return false;
}

void tickFps() {
    auto m = Mod::get();
    int64_t cap = m->getSettingValue<int64_t>("fps-cap");
    bool inLevel = PlayLayer::get() != nullptr;
    if (m->getSavedValue<bool>("menu-saver", false) && !inLevel) {
        cap = std::min<int64_t>(cap, 30);
    }
    if (m->getSavedValue<bool>("pause-saver", false) && inLevel && pauseOpen()) {
        cap = std::min<int64_t>(cap, 30);
    }
    if (cap != g_appliedFps) {
        g_appliedFps = cap;
        applyFps(cap);
    }
}

void resetAllSettings() {
    char const* keys[] = {
        "perf-particles", "perf-death", "perf-ldm", "perf-shake", "perf-trail",
        "no-end-shake", "light-mode", "notify-change", "menu-saver", "pause-saver",
        "speed-gameplay", "hide-pause-btn", "lbl-fps", "lbl-clock", "lbl-pct",
        "lbl-speed", "lbl-session", "acc-pct", "hud-version", "hide-hud",
        "ui-right", "ui-big", "ui-white", "ui-dim", "confirm-restart", "confirm-quit"
    };
    for (auto k : keys) Mod::get()->setSavedValue<bool>(k, false);
    g_speed = 1.f;
    Mod::get()->setSettingValue<int64_t>("fps-cap", 60);
    Mod::get()->setSavedValue<int>("ui-scale", 100);
    refreshFlags();
    tickFps();
}

void refreshHud(float fps) {
    auto m = Mod::get();
    if (g_hideHud) {
        if (g_hud) g_hud->setVisible(false);
        return;
    }

    std::string text;
    if (m->getSavedValue<bool>("lbl-fps", false)) {
        text += fmt::format("{} FPS\n", static_cast<int>(fps + .5f));
    }
    if (m->getSavedValue<bool>("lbl-clock", false)) {
        auto t = std::time(nullptr);
        auto lt = std::localtime(&t);
        if (lt) text += fmt::format("{:02}:{:02}\n", lt->tm_hour, lt->tm_min);
    }
    if (m->getSavedValue<bool>("lbl-pct", false)) {
        if (auto pl = PlayLayer::get()) {
            if (g_accPct) {
                text += fmt::format("{:.2f}%\n", pl->getCurrentPercent());
            } else {
                text += fmt::format("{:.0f}%\n", pl->getCurrentPercent());
            }
        }
    }
    if (m->getSavedValue<bool>("lbl-speed", false)) {
        text += fmt::format("{:.2f}x\n", g_speed);
    }
    if (m->getSavedValue<bool>("lbl-session", false)) {
        auto secs = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - g_start).count();
        text += fmt::format("{:02}:{:02}\n", secs / 60, secs % 60);
    }
    if (g_hudVersion) {
        text += fmt::format("VERITY {}\n", VERITY_VERSION);
    }

    if (text.empty()) {
        if (g_hud) g_hud->setVisible(false);
        return;
    }
    text.pop_back();

    if (!g_hud) {
        g_hud = CCLabelBMFont::create("", "bigFont.fnt");
        g_hud->retain();
    }
    auto scene = CCDirector::get()->getRunningScene();
    if (scene && g_hud->getParent() != scene) {
        g_hud->removeFromParentAndCleanup(false);
        scene->addChild(g_hud, 10000);
    }

    bool right = m->getSavedValue<bool>("ui-right", false);
    bool big = m->getSavedValue<bool>("ui-big", false);
    bool white = m->getSavedValue<bool>("ui-white", false);
    bool dim = m->getSavedValue<bool>("ui-dim", false);

    g_hud->setVisible(true);
    g_hud->setString(text.c_str());
    g_hud->setScale(big ? .6f : .4f);
    g_hud->setColor(white ? WHITE : ORANGE);
    g_hud->setOpacity(dim ? 120 : 255);
    g_hud->setAnchorPoint({right ? 1.f : 0.f, 1.f});
    g_hud->setAlignment(right ? kCCTextAlignmentRight : kCCTextAlignmentLeft);
    auto win = CCDirector::get()->getWinSize();
    g_hud->setPosition({right ? win.width - 8.f : 8.f, win.height - 6.f});
}

class $modify(VeritySchedulerHook, CCScheduler) {
    void update(float dt) {
        if (g_appliedFps >= 30) {
            auto target = std::chrono::duration<double>(1.0 / static_cast<double>(g_appliedFps));
            auto el = std::chrono::steady_clock::now() - g_last;
            if (el < target) {
                std::this_thread::sleep_for(target - el);
            }
            g_last = std::chrono::steady_clock::now();
        }

        g_acc += dt;
        g_frames++;
        if (g_acc >= 0.25f) {
            float fps = static_cast<float>(g_frames) / g_acc;
            g_acc = 0.f;
            g_frames = 0;
            tickFps();
            refreshHud(fps);
        }
        float k = g_speed;
        if (g_speedGameplayOnly && !PlayLayer::get()) k = 1.f;
        CCScheduler::update(dt * k);
    }
};