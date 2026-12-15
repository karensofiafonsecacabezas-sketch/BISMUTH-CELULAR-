#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include "common.hpp"

class VerityBase : public Popup {
protected:
    int m_tab = 0;
    CCLabelBMFont* m_info = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;
    std::vector<CCNode*> m_dyn;
    std::vector<CCScale9Sprite*> m_tabBg;
    std::vector<CCLabelBMFont*> m_tabLbl;
    std::vector<Pill> m_capPills;
    std::vector<Pill> m_speedPills;

    virtual void buildTab() = 0;

    void refresh() {
        int fps = static_cast<int>(Mod::get()->getSettingValue<int64_t>("fps-cap"));
        m_info->setString(fmt::format("Limite: {} FPS   Velocidad: {:.2f}x", fps, g_speed).c_str());
        for (auto& p : m_capPills) paint(p, p.v == fps);
        int cur = static_cast<int>(std::lround(g_speed * 100.f));
        for (auto& p : m_speedPills) paint(p, p.v == cur);
        if (m_speedLabel) m_speedLabel->setString(fmt::format("{:.2f}x", g_speed).c_str());
    }

    void clearDyn() {
        for (auto n : m_dyn) n->removeFromParent();
        m_dyn.clear();
        m_capPills.clear();
        m_speedPills.clear();
        m_speedLabel = nullptr;
    }

    void addText(char const* text, float x, float y, float scale, ccColor3B color) {
        auto l = CCLabelBMFont::create(text, "chatFont.fnt");
        l->setScale(scale);
        l->setColor(color);
        l->setAnchorPoint({0.f, .5f});
        auto sz = m_mainLayer->getContentSize();
        l->setPosition({sz.width / 2.f + x, sz.height / 2.f + y});
        m_mainLayer->addChild(l);
        m_dyn.push_back(l);
    }

    void addHeader(char const* text, float y) {
        this->addText(text, -108.f, y, .85f, LAV);
    }

    void addNote(char const* text, float y) {
        this->addText(text, -108.f, y, .55f, GRAY);
    }

    void addToggle(char const* key, char const* name, char const* info, int col, float y) {
        float x = col == 0 ? -100.f : 78.f;
        std::string k = key;
        std::string title = name;
        std::string desc = info;
        bool cur = Mod::get()->getSavedValue<bool>(k, false);

        auto box = makeRect(26.f, 26.f, BOXLINE);
        auto inner = makeRect(24.f, 24.f, BOX);
        inner->setPosition({13.f, 13.f});
        box->addChild(inner);
        auto chk = CCNode::create();
        auto s1 = makeRect(10.f, 4.f, WHITE);
        s1->setPosition({8.f, 10.f});
        s1->setRotation(45.f);
        auto s2 = makeRect(18.f, 4.f, WHITE);
        s2->setPosition({14.f, 13.f});
        s2->setRotation(-45.f);
        chk->addChild(s1);
        chk->addChild(s2);
        chk->setVisible(cur);
        box->addChild(chk);

        auto btn = CCMenuItemExt::createSpriteExtra(box, [k, title, chk](CCMenuItemSpriteExtra*) {
            bool now = !Mod::get()->getSavedValue<bool>(k, false);
            Mod::get()->setSavedValue<bool>(k, now);
            chk->setVisible(now);
            refreshFlags();
            if (g_notifyChange) {
                Notification::create(fmt::format("{}: {}", title, now ? "SI" : "NO"),
                                     NotificationIcon::Success)->show();
            }
        });
        m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {x, y});
        m_dyn.push_back(btn);
        this->addText(name, x + 18.f, y, .72f, WHITE);

        auto isp = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
        isp->setScale(.5f);
        auto ib = CCMenuItemExt::createSpriteExtra(isp, [title, desc](CCMenuItemSpriteExtra*) {
            FLAlertLayer::create(title.c_str(), desc, "OK")->show();
        });
        m_buttonMenu->addChildAtPosition(ib, Anchor::Center, {x + 152.f, y});
        m_dyn.push_back(ib);
    }

    template <class F>
    Pill addPill(std::string const& text, float x, float y, float w, F cb) {
        Pill p;
        p.bg = makeBox(w, 24.f, BOX);
        p.lbl = CCLabelBMFont::create(text.c_str(), "chatFont.fnt");
        p.lbl->setScale(.85f);
        p.lbl->setPosition({w / 2.f, 12.f});
        p.bg->addChild(p.lbl);
        auto btn = CCMenuItemExt::createSpriteExtra(p.bg, [cb](CCMenuItemSpriteExtra*) {
            cb();
        });
        m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {x, y});
        m_dyn.push_back(btn);
        return p;
    }

    void addFpsPill(int c, float x, float y) {
        auto p = this->addPill(fmt::format("{}", c), x, y, 54.f, [this, c]() {
            Mod::get()->setSettingValue<int64_t>("fps-cap", c);
            tickFps();
            this->refresh();
        });
        p.v = c;
        m_capPills.push_back(p);
    }

    void addSpeedPill(int s, float x, float y) {
        auto p = this->addPill(fmt::format("{}%", s), x, y, 54.f, [this, s]() {
            g_speed = static_cast<float>(s) / 100.f;
            this->refresh();
        });
        p.v = s;
        m_speedPills.push_back(p);
    }

    void stepSpeed(float d) {
        float v = std::round((g_speed + d) * 100.f) / 100.f;
        g_speed = std::min(5.f, std::max(0.1f, v));
        this->refresh();
    }

    void addResetPill(float x, float y) {
        this->addPill("Restablecer todo", x, y, 160.f, [this]() {
            resetAllSettings();
            Notification::create("Ajustes restablecidos", NotificationIcon::Success)->show();
            this->onClose(nullptr);
        });
    }

    void selectTab(int i) {
        m_tab = i;
        for (size_t k = 0; k < m_tabBg.size(); k++) {
            bool sel = static_cast<int>(k) == i;
            m_tabBg[k]->setColor(sel ? LAV : BOX);
            m_tabLbl[k]->setColor(sel ? INK : WHITE);
        }
        this->buildTab();
    }
};