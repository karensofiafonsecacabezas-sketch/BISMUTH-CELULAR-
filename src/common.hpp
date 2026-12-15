#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include "flags.hpp"

using namespace geode::prelude;

static ccColor3B const ORANGE = {255, 140, 0};
static ccColor3B const BORDER = {74, 80, 110};
static ccColor3B const BG = {37, 41, 60};
static ccColor3B const BOX = {49, 54, 80};
static ccColor3B const BOXLINE = {96, 104, 140};
static ccColor3B const LAV = {226, 226, 255};
static ccColor3B const INK = {30, 32, 48};
static ccColor3B const WHITE = {255, 255, 255};
static ccColor3B const GRAY = {150, 156, 184};

inline float g_speed = 1.f;
inline char const* const VERITY_VERSION = "v1.6.0";

void tickFps();
void resetAllSettings();
void refreshHud(float fps);
void openVerityPopup();

inline CCScale9Sprite* makeBox(float w, float h, ccColor3B c) {
    auto s = CCScale9Sprite::create("square02b_001.png");
    s->setContentSize({w, h});
    s->setColor(c);
    return s;
}

inline CCLayerColor* makeRect(float w, float h, ccColor3B c) {
    auto s = CCLayerColor::create({c.r, c.g, c.b, 255}, w, h);
    s->ignoreAnchorPointForPosition(false);
    s->setAnchorPoint({.5f, .5f});
    return s;
}

struct Pill {
    int v = 0;
    CCScale9Sprite* bg = nullptr;
    CCLabelBMFont* lbl = nullptr;
};

inline void paint(Pill const& p, bool sel) {
    p.bg->setColor(sel ? LAV : BOX);
    p.lbl->setColor(sel ? INK : WHITE);
}