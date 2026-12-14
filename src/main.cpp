#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <ctime>
#include <string>
#include <vector>
#include <algorithm>
#include "flags.hpp"

using namespace geode::prelude;

static float g_speed = 1.f;
static CCLabelBMFont* g_hud = nullptr;
static float g_acc = 0.f;
static int g_frames = 0;
static int64_t g_appliedFps = 0;

static void applyFps(int64_t fps) {
    if (fps < 30) fps = 30;
    CCDirector::get()->setAnimationInterval(1.0 / static_cast<double>(fps));
}

static void tickFps() {
    auto m = Mod::get();
    int64_t cap = m->getSettingValue<int64_t>("fps-cap");
    if (m->getSavedValue<bool>("menu-saver", false) && !PlayLayer::get()) {
        cap = std::min<int64_t>(cap, 30);
    }
    if (cap != g_appliedFps) {
        g_appliedFps = cap;
        applyFps(cap);
    }
}

static void refreshHud(float fps) {
    auto m = Mod::get();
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
            text += fmt::format("{:.0f}%\n", pl->getCurrentPercent());
        }
    }
    if (m->getSavedValue<bool>("lbl-speed", false)) {
        text += fmt::format("{:.2f}x\n", g_speed);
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
    g_hud->setColor(white ? ccColor3B{255, 255, 255} : ccColor3B{255, 140, 0});
    g_hud->setOpacity(dim ? 120 : 255);
    g_hud->setAnchorPoint({right ? 1.f : 0.f, 1.f});
    g_hud->setAlignment(right ? kCCTextAlignmentRight : kCCTextAlignmentLeft);
    auto win = CCDirector::get()->getWinSize();
    g_hud->setPosition({right ? win.width - 8.f : 8.f, win.height - 6.f});
}

class $modify(BismuthScheduler, CCScheduler) {
    void update(float dt) {
        g_acc += dt;
        g_frames++;
        if (g_acc >= 0.25f) {
            float fps = static_cast<float>(g_frames) / g_acc;
            g_acc = 0.f;
            g_frames = 0;
            tickFps();
            refreshHud(fps);
        }
        CCScheduler::update(dt * g_speed);
    }
};

class BismuthPopup : public Popup {
protected:
    int m_tab = 0;
    CCLabelBMFont* m_info = nullptr;
    std::vector<CCNode*> m_dyn;

    void refresh() {
        auto fps = Mod::get()->getSettingValue<int64_t>("fps-cap");
        m_info->setString(fmt::format("Limite: {} FPS   Velocidad: {:.2f}x", fps, g_speed).c_str());
    }

    void clearDyn() {
        for (auto n : m_dyn) n->removeFromParent();
        m_dyn.clear();
    }

    void addText(char const* text, float x, float y, float scale) {
        auto l = CCLabelBMFont::create(text, "bigFont.fnt");
        l->setScale(scale);
        l->setAnchorPoint({0.f, .5f});
        auto sz = m_mainLayer->getContentSize();
        l->setPosition({sz.width / 2.f + x, sz.height / 2.f + y});
        m_mainLayer->addChild(l);
        m_dyn.push_back(l);
    }

    void addToggle(char const* key, char const* name, float x, float y) {
        auto on = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
        auto off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        std::string k = key;
        auto tog = CCMenuItemExt::createToggler(on, off, [k](CCMenuItemToggler* t) {
            Mod::get()->setSavedValue<bool>(k, !t->isToggled());
            refreshFlags();
        });
        tog->toggle(Mod::get()->getSavedValue<bool>(k, false));
        tog->setScale(.55f);
        m_buttonMenu->addChildAtPosition(tog, Anchor::Center, {x, y});
        m_dyn.push_back(tog);
        this->addText(name, x + 14.f, y, .32f);
    }

    void addFpsButton(int c, float x, float y) {
        auto spr = ButtonSprite::create(fmt::format("{}", c).c_str());
        spr->setScale(.6f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, c](CCMenuItemSpriteExtra*) {
            Mod::get()->setSettingValue<int64_t>("fps-cap", c);
            tickFps();
            this->refresh();
        });
        m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {x, y});
        m_dyn.push_back(btn);
    }

    void addSpeedButton(int s, float x, float y) {
        auto spr = ButtonSprite::create(fmt::format("{}%", s).c_str());
        spr->setScale(.55f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, s](CCMenuItemSpriteExtra*) {
            g_speed = static_cast<float>(s) / 100.f;
            this->refresh();
        });
        m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {x, y});
        m_dyn.push_back(btn);
    }

    void buildTab() {
        this->clearDyn();
        if (m_tab == 0) {
            this->addText("Limite de FPS", -105.f, 80.f, .4f);
            int caps[] = {30, 60, 90, 120};
            float x = -70.f;
            for (int c : caps) {
                this->addFpsButton(c, x, 56.f);
                x += 55.f;
            }
            this->addText("Ahorro", -105.f, 22.f, .4f);
            this->addToggle("menu-saver", "Ahorro en menus (30 FPS)", -95.f, 0.f);
            this->addToggle("lbl-fps", "Mostrar FPS real", -95.f, -28.f);
        } else if (m_tab == 1) {
            this->addText("Rendimiento", -105.f, 80.f, .4f);
            this->addToggle("perf-particles", "Sin particulas", -95.f, 52.f);
            this->addToggle("perf-death", "Sin efecto de muerte", 50.f, 52.f);
            this->addToggle("perf-ldm", "LDM automatico", -95.f, 22.f);
            this->addText("LDM aplica al entrar a un nivel", -105.f, -10.f, .3f);
        } else if (m_tab == 2) {
            this->addText("Etiquetas en pantalla", -105.f, 80.f, .4f);
            this->addToggle("lbl-fps", "FPS real", -95.f, 52.f);
            this->addToggle("lbl-clock", "Reloj", 50.f, 52.f);
            this->addToggle("lbl-pct", "Porcentaje", -95.f, 22.f);
            this->addToggle("lbl-speed", "Velocidad", 50.f, 22.f);
        } else if (m_tab == 3) {
            this->addText("Velocidad del juego", -105.f, 80.f, .4f);
            int s1[] = {25, 50, 75, 100};
            int s2[] = {125, 150, 175, 200};
            float x = -70.f;
            for (int s : s1) {
                this->addSpeedButton(s, x, 56.f);
                x += 55.f;
            }
            x = -70.f;
            for (int s : s2) {
                this->addSpeedButton(s, x, 28.f);
                x += 55.f;
            }
            this->addText("Cambia la velocidad de todo el juego", -105.f, -5.f, .3f);
        } else {
            this->addText("Aspecto de las etiquetas", -105.f, 80.f, .4f);
            this->addToggle("ui-right", "A la derecha", -95.f, 52.f);
            this->addToggle("ui-big", "Grandes", 50.f, 52.f);
            this->addToggle("ui-white", "Blancas", -95.f, 22.f);
            this->addToggle("ui-dim", "Translucidas", 50.f, 22.f);
        }
        this->refresh();
    }

    bool init() {
        if (!Popup::init(430.f, 250.f, "square02b_001.png")) return false;
        m_bgSprite->setColor({255, 140, 0});
        this->setTitle("Bismuth");

        char const* names[] = {"FPS", "Rendim.", "Etiquetas", "Juego", "Interfaz"};
        float y = 76.f;
        for (int i = 0; i < 5; i++) {
            auto spr = ButtonSprite::create(names[i]);
            spr->setScale(.55f);
            auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, i](CCMenuItemSpriteExtra*) {
                m_tab = i;
                this->buildTab();
            });
            m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {-165.f, y});
            y -= 38.f;
        }

        m_info = CCLabelBMFont::create("", "bigFont.fnt");
        m_info->setScale(.35f);
        m_mainLayer->addChildAtPosition(m_info, Anchor::Center, {40.f, -100.f});

        this->buildTab();
        return true;
    }

public:
    static BismuthPopup* create() {
        auto ret = new BismuthPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

static CCMenuItemSpriteExtra* makeOrangeButton() {
    auto label = CCLabelBMFont::create("FPS", "bigFont.fnt");
    auto spr = CircleButtonSprite::create(label, CircleBaseColor::Gray, CircleBaseSize::Medium);
    spr->setColor({255, 140, 0});
    return CCMenuItemExt::createSpriteExtra(spr, [](CCMenuItemSpriteExtra*) {
        BismuthPopup::create()->show();
    });
}

class $modify(BismuthMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto bottom = this->getChildByID("bottom-menu");
        if (!bottom) return true;
        bottom->addChild(makeOrangeButton());
        bottom->updateLayout();
        return true;
    }
};

class $modify(BismuthPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        auto btn = makeOrangeButton();
        auto win = CCDirector::get()->getWinSize();
        btn->setPosition({win.width - 30.f, win.height - 30.f});
        menu->addChild(btn);
        this->addChild(menu);
    }
};

$on_mod(Loaded) {
    g_speed = 1.f;
    refreshFlags();
    tickFps();
}