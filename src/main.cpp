#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <ctime>
#include <cmath>
#include <chrono>
#include <thread>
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
static auto g_start = std::chrono::steady_clock::now();
static auto g_last = std::chrono::steady_clock::now();

static ccColor3B const ORANGE = {255, 140, 0};
static ccColor3B const DARK = {20, 22, 32};
static ccColor3B const SIDE = {14, 16, 24};
static ccColor3B const HEAD = {30, 32, 48};
static ccColor3B const FOOT = {16, 18, 28};
static ccColor3B const CARD = {36, 40, 58};
static ccColor3B const CARD_ON = {92, 60, 16};
static ccColor3B const PILL = {58, 64, 92};
static ccColor3B const WHITE = {255, 255, 255};
static ccColor3B const GRAY = {160, 166, 190};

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

static void tickFps() {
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
    if (m->getSavedValue<bool>("lbl-session", false)) {
        auto secs = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - g_start).count();
        text += fmt::format("{:02}:{:02}\n", secs / 60, secs % 60);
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

static CCScale9Sprite* makeBox(float w, float h, ccColor3B c) {
    auto s = CCScale9Sprite::create("square02b_001.png");
    s->setContentSize({w, h});
    s->setColor(c);
    return s;
}

class VerityPopup : public Popup {
protected:
    int m_tab = 0;
    CCLabelBMFont* m_info = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;
    std::vector<CCNode*> m_dyn;
    std::vector<CCScale9Sprite*> m_tabBg;
    std::vector<std::pair<int, CCScale9Sprite*>> m_capPills;
    std::vector<std::pair<int, CCScale9Sprite*>> m_speedPills;

    void refresh() {
        auto fps = Mod::get()->getSettingValue<int64_t>("fps-cap");
        m_info->setString(fmt::format("Limite: {} FPS   Velocidad: {:.2f}x", fps, g_speed).c_str());
        for (auto& p : m_capPills) p.second->setColor(p.first == fps ? ORANGE : PILL);
        int cur = static_cast<int>(std::lround(g_speed * 100.f));
        for (auto& p : m_speedPills) p.second->setColor(p.first == cur ? ORANGE : PILL);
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
        auto l = CCLabelBMFont::create(text, "bigFont.fnt");
        l->setScale(scale);
        l->setColor(color);
        l->setAnchorPoint({0.f, .5f});
        auto sz = m_mainLayer->getContentSize();
        l->setPosition({sz.width / 2.f + x, sz.height / 2.f + y});
        m_mainLayer->addChild(l);
        m_dyn.push_back(l);
    }

    void addSection(char const* text, float y) {
        this->addText(text, -112.f, y, .45f, ORANGE);
        auto sz = m_mainLayer->getContentSize();
        auto line = makeBox(330.f, 2.f, PILL);
        line->setPosition({sz.width / 2.f + 53.f, sz.height / 2.f + y - 11.f});
        m_mainLayer->addChild(line, -4);
        m_dyn.push_back(line);
    }

    void addNote(char const* text, float y) {
        this->addText(text, -112.f, y, .28f, GRAY);
    }

    void addToggle(char const* key, char const* name, float left, float y) {
        auto sz = m_mainLayer->getContentSize();
        std::string k = key;
        bool cur = Mod::get()->getSavedValue<bool>(k, false);

        auto card = makeBox(160.f, 24.f, cur ? CARD_ON : CARD);
        card->setPosition({sz.width / 2.f + left + 80.f, sz.height / 2.f + y});
        m_mainLayer->addChild(card, -4);
        m_dyn.push_back(card);

        auto on = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
        auto off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        auto tog = CCMenuItemExt::createToggler(on, off, [k, card](CCMenuItemToggler* t) {
            bool now = !t->isToggled();
            Mod::get()->setSavedValue<bool>(k, now);
            card->setColor(now ? CARD_ON : CARD);
            refreshFlags();
        });
        tog->toggle(cur);
        tog->setScale(.5f);
        m_buttonMenu->addChildAtPosition(tog, Anchor::Center, {left + 14.f, y});
        m_dyn.push_back(tog);
        this->addText(name, left + 28.f, y, .3f, WHITE);
    }

    template <class F>
    CCScale9Sprite* addPill(std::string const& text, float x, float y, float w, F cb) {
        auto bg = makeBox(w, 24.f, PILL);
        auto lbl = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        lbl->setScale(.4f);
        lbl->setPosition({w / 2.f, 12.f});
        bg->addChild(lbl);
        auto btn = CCMenuItemExt::createSpriteExtra(bg, [cb](CCMenuItemSpriteExtra*) {
            cb();
        });
        m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {x, y});
        m_dyn.push_back(btn);
        return bg;
    }

    void addFpsPill(int c, float x, float y) {
        auto bg = this->addPill(fmt::format("{}", c), x, y, 52.f, [this, c]() {
            Mod::get()->setSettingValue<int64_t>("fps-cap", c);
            tickFps();
            this->refresh();
        });
        m_capPills.push_back({c, bg});
    }

    void addSpeedPill(int s, float x, float y) {
        auto bg = this->addPill(fmt::format("{}%", s), x, y, 52.f, [this, s]() {
            g_speed = static_cast<float>(s) / 100.f;
            this->refresh();
        });
        m_speedPills.push_back({s, bg});
    }

    void stepSpeed(float d) {
        float v = std::round((g_speed + d) * 100.f) / 100.f;
        g_speed = std::min(3.f, std::max(0.1f, v));
        this->refresh();
    }

    void selectTab(int i) {
        m_tab = i;
        for (size_t k = 0; k < m_tabBg.size(); k++) {
            m_tabBg[k]->setColor(static_cast<int>(k) == i ? ORANGE : PILL);
        }
        this->buildTab();
    }

    void buildTab() {
        this->clearDyn();
        auto sz = m_mainLayer->getContentSize();
        float L = -118.f;
        float R = 50.f;

        if (m_tab == 0) {
            this->addSection("Rendimiento", 92.f);
            this->addToggle("perf-particles", "Sin particulas", L, 62.f);
            this->addToggle("perf-death", "Sin efecto de muerte", R, 62.f);
            this->addToggle("perf-ldm", "LDM automatico", L, 32.f);
            this->addToggle("perf-shake", "Sin sacudida de camara", R, 32.f);
            this->addToggle("perf-trail", "Sin estela del jugador", L, 2.f);
            this->addToggle("pause-saver", "Ahorro en pausa (30)", R, 2.f);
            this->addToggle("menu-saver", "Ahorro en menus (30)", L, -28.f);
            this->addNote("El LDM se aplica al entrar a un nivel que lo tenga", -54.f);
        } else if (m_tab == 1) {
            this->addSection("Limite de FPS", 92.f);
            float x = -90.f;
            for (int c : {30, 60, 90, 120}) {
                this->addFpsPill(c, x, 62.f);
                x += 60.f;
            }
            this->addSection("Ahorro", 24.f);
            this->addToggle("menu-saver", "Ahorro en menus (30)", L, -4.f);
            this->addToggle("lbl-fps", "Mostrar FPS real", R, -4.f);
            this->addNote("El limite baja los FPS, no puede pasar de tu pantalla", -40.f);
        } else if (m_tab == 2) {
            this->addSection("Velocidad del juego", 92.f);
            this->addPill("-", -70.f, 62.f, 34.f, [this]() { this->stepSpeed(-0.05f); });
            this->addPill("+", 150.f, 62.f, 34.f, [this]() { this->stepSpeed(0.05f); });
            m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
            m_speedLabel->setScale(.8f);
            m_speedLabel->setColor(ORANGE);
            m_speedLabel->setPosition({sz.width / 2.f + 40.f, sz.height / 2.f + 62.f});
            m_mainLayer->addChild(m_speedLabel);
            m_dyn.push_back(m_speedLabel);
            float x = -90.f;
            for (int s : {10, 25, 50, 75}) {
                this->addSpeedPill(s, x, 30.f);
                x += 60.f;
            }
            x = -90.f;
            for (int s : {100, 150, 200, 300}) {
                this->addSpeedPill(s, x, 2.f);
                x += 60.f;
            }
            this->addToggle("speed-gameplay", "Solo dentro de niveles", L, -28.f);
        } else if (m_tab == 3) {
            this->addSection("Etiquetas en pantalla", 92.f);
            this->addToggle("lbl-fps", "FPS real", L, 64.f);
            this->addToggle("lbl-clock", "Reloj", R, 64.f);
            this->addToggle("lbl-pct", "Porcentaje", L, 36.f);
            this->addToggle("lbl-speed", "Velocidad", R, 36.f);
            this->addToggle("lbl-session", "Tiempo de sesion", L, 8.f);
            this->addSection("Aspecto", -20.f);
            this->addToggle("ui-right", "A la derecha", L, -48.f);
            this->addToggle("ui-big", "Grandes", R, -48.f);
            this->addToggle("ui-white", "Blancas", L, -76.f);
            this->addToggle("ui-dim", "Translucidas", R, -76.f);
        } else if (m_tab == 4) {
            this->addSection("Atajos", 92.f);
            this->addPill("Cerrar menu", -38.f, 62.f, 160.f, [this]() {
                this->onClose(nullptr);
            });
            this->addPill("Restablecer todo", 130.f, 62.f, 160.f, [this]() {
                char const* keys[] = {
                    "perf-particles", "perf-death", "perf-ldm", "perf-shake",
                    "perf-trail", "pause-saver", "speed-gameplay", "menu-saver",
                    "lbl-fps", "lbl-clock", "lbl-pct", "lbl-speed", "lbl-session",
                    "ui-right", "ui-big", "ui-white", "ui-dim", "hide-pause-btn"
                };
                for (auto k : keys) Mod::get()->setSavedValue<bool>(k, false);
                g_speed = 1.f;
                Mod::get()->setSettingValue<int64_t>("fps-cap", 60);
                refreshFlags();
                tickFps();
                Notification::create("Ajustes restablecidos", NotificationIcon::Success)->show();
                this->onClose(nullptr);
            });
        } else {
            this->addSection("Menu", 92.f);
            this->addText("Tamano de la interfaz", -112.f, 64.f, .35f, WHITE);
            float x = -90.f;
            for (int s : {80, 100, 120}) {
                this->addPill(fmt::format("{}%", s), x, 38.f, 52.f, [this, s]() {
                    Mod::get()->setSavedValue<int>("ui-scale", s);
                    m_mainLayer->setScale(static_cast<float>(s) / 100.f);
                });
                x += 60.f;
            }
            this->addToggle("hide-pause-btn", "Ocultar boton en pausa", L, 4.f);
            this->addNote("El boton del menu principal siempre se queda", -28.f);
        }
        this->refresh();
    }

    bool init() {
        if (!Popup::init(460.f, 260.f, "square02b_001.png")) return false;
        m_bgSprite->setColor(ORANGE);
        m_bgSprite->setZOrder(-10);
        auto sz = m_mainLayer->getContentSize();
        float cx = sz.width / 2.f;
        float cy = sz.height / 2.f;

        auto inner = makeBox(452.f, 252.f, DARK);
        inner->setPosition({cx, cy});
        m_mainLayer->addChild(inner, -6);

        auto side = makeBox(108.f, 206.f, SIDE);
        side->setPosition({cx - 170.f, cy - 6.f});
        m_mainLayer->addChild(side, -5);

        auto head = makeBox(452.f, 26.f, HEAD);
        head->setPosition({cx, cy + 113.f});
        m_mainLayer->addChild(head, -3);

        auto headLine = makeBox(452.f, 2.f, ORANGE);
        headLine->setPosition({cx, cy + 100.f});
        m_mainLayer->addChild(headLine, -2);

        auto foot = makeBox(452.f, 18.f, FOOT);
        foot->setPosition({cx, cy - 118.f});
        m_mainLayer->addChild(foot, -5);

        this->setTitle("VERITY.MOD");

        char const* names[] = {"Rendimiento", "FPS", "Velocidad", "Etiquetas", "Atajos", "Config"};
        float y = 78.f;
        for (int i = 0; i < 6; i++) {
            auto bg = makeBox(96.f, 26.f, PILL);
            auto lbl = CCLabelBMFont::create(names[i], "bigFont.fnt");
            lbl->setScale(.36f);
            lbl->setPosition({48.f, 13.f});
            bg->addChild(lbl);
            m_tabBg.push_back(bg);
            auto btn = CCMenuItemExt::createSpriteExtra(bg, [this, i](CCMenuItemSpriteExtra*) {
                this->selectTab(i);
            });
            m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {-170.f, y});
            y -= 33.f;
        }

        m_info = CCLabelBMFont::create("", "bigFont.fnt");
        m_info->setScale(.33f);
        m_info->setColor(GRAY);
        m_info->setPosition({cx + 20.f, cy - 118.f});
        m_mainLayer->addChild(m_info);

        auto ver = CCLabelBMFont::create("v1.3", "bigFont.fnt");
        ver->setScale(.28f);
        ver->setColor(GRAY);
        ver->setPosition({cx + 200.f, cy - 118.f});
        m_mainLayer->addChild(ver);

        this->selectTab(0);
        m_mainLayer->setScale(static_cast<float>(Mod::get()->getSavedValue<int>("ui-scale", 100)) / 100.f);
        return true;
    }

public:
    static VerityPopup* create() {
        auto ret = new VerityPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

static CCMenuItemSpriteExtra* makeOrangeButton() {
    auto label = CCLabelBMFont::create("V", "bigFont.fnt");
    auto spr = CircleButtonSprite::create(label, CircleBaseColor::Gray, CircleBaseSize::Medium);
    spr->setColor(ORANGE);
    return CCMenuItemExt::createSpriteExtra(spr, [](CCMenuItemSpriteExtra*) {
        VerityPopup::create()->show();
    });
}

class $modify(VerityMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto bottom = this->getChildByID("bottom-menu");
        if (!bottom) return true;
        bottom->addChild(makeOrangeButton());
        bottom->updateLayout();
        return true;
    }
};

class $modify(VerityPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (Mod::get()->getSavedValue<bool>("hide-pause-btn", false)) return;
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