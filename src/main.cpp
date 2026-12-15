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

static char const* VERITY_VERSION = "v1.6.0";

static float g_speed = 1.f;
static CCLabelBMFont* g_hud = nullptr;
static float g_acc = 0.f;
static int g_frames = 0;
static int64_t g_appliedFps = 0;
static auto g_start = std::chrono::steady_clock::now();
static auto g_last = std::chrono::steady_clock::now();

static ccColor3B const ORANGE = {255, 140, 0};
static ccColor3B const BORDER = {74, 80, 110};
static ccColor3B const BG = {37, 41, 60};
static ccColor3B const BOX = {49, 54, 80};
static ccColor3B const BOXLINE = {96, 104, 140};
static ccColor3B const LAV = {226, 226, 255};
static ccColor3B const INK = {30, 32, 48};
static ccColor3B const WHITE = {255, 255, 255};
static ccColor3B const GRAY = {150, 156, 184};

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

static void resetAllSettings() {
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

static void refreshHud(float fps) {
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

static CCScale9Sprite* makeBox(float w, float h, ccColor3B c) {
    auto s = CCScale9Sprite::create("square02b_001.png");
    s->setContentSize({w, h});
    s->setColor(c);
    return s;
}

static CCLayerColor* makeRect(float w, float h, ccColor3B c) {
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

static void paint(Pill const& p, bool sel) {
    p.bg->setColor(sel ? LAV : BOX);
    p.lbl->setColor(sel ? INK : WHITE);
}

class VerityPopup : public Popup {
protected:
    int m_tab = 0;
    CCLabelBMFont* m_info = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;
    std::vector<CCNode*> m_dyn;
    std::vector<CCScale9Sprite*> m_tabBg;
    std::vector<CCLabelBMFont*> m_tabLbl;
    std::vector<Pill> m_capPills;
    std::vector<Pill> m_speedPills;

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

    void buildTab() {
        this->clearDyn();
        auto sz = m_mainLayer->getContentSize();

        if (m_tab == 0) {
            this->addToggle("light-mode", "Modo ligero", "Activa de golpe: sin particulas, sin efecto de muerte, sin sacudida y sin estela.", 0, 104.f);
            this->addToggle("notify-change", "Avisar al cambiar", "Muestra una notificacion cada vez que cambias un ajuste.", 1, 104.f);
            this->addToggle("menu-saver", "Ahorro en menus", "Baja a 30 FPS fuera de los niveles para gastar menos bateria.", 0, 72.f);
            this->addToggle("pause-saver", "Ahorro en pausa", "Baja a 30 FPS en pausa para gastar menos bateria.", 1, 72.f);
            this->addToggle("hide-pause-btn", "Ocultar boton en pausa", "Quita el boton V de la pantalla de pausa. El del menu principal se queda.", 0, 40.f);
            this->addHeader("Limite de FPS", 8.f);
            float x = -80.f;
            for (int c : {30, 60, 120, 240}) {
                this->addFpsPill(c, x, -20.f);
                x += 62.f;
            }
            this->addResetPill(-28.f, -56.f);
            this->addNote("El limite baja los FPS, no puede pasar de tu pantalla", -86.f);
        } else if (m_tab == 1) {
            this->addToggle("confirm-restart", "Confirmar reiniciar", "Pide confirmacion antes de reiniciar el nivel desde la pausa.", 0, 104.f);
            this->addToggle("confirm-quit", "Confirmar salir", "Pide confirmacion antes de salir del nivel desde la pausa.", 1, 104.f);
            this->addToggle("perf-ldm", "LDM automatico", "Activa el modo de bajo detalle al entrar a un nivel que lo tenga.", 0, 72.f);
            this->addToggle("no-end-shake", "Sin sacudida al terminar", "La camara no tiembla cuando llegas al 100%.", 1, 72.f);
            this->addToggle("speed-gameplay", "Velocidad solo en niveles", "La velocidad solo se aplica jugando, no en los menus.", 0, 40.f);
            this->addNote("El LDM se aplica al entrar a un nivel que lo tenga", 4.f);
        } else if (m_tab == 2) {
            this->addToggle("perf-particles", "Sin particulas", "Oculta las particulas del juego y las devuelve al apagar. Es lo que mas ayuda en niveles pesados.", 0, 104.f);
            this->addToggle("perf-death", "Sin efecto de muerte", "Quita la explosion al morir.", 1, 104.f);
            this->addToggle("perf-shake", "Sin sacudida de camara", "La camara no tiembla durante el nivel.", 0, 72.f);
            this->addToggle("perf-trail", "Sin estela", "Oculta la estela del icono y la devuelve al apagar.", 1, 72.f);
            this->addHeader("Velocidad del juego", 38.f);
            this->addPill("-", -60.f, 8.f, 34.f, [this]() { this->stepSpeed(-0.05f); });
            this->addPill("+", 140.f, 8.f, 34.f, [this]() { this->stepSpeed(0.05f); });
            m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
            m_speedLabel->setScale(.8f);
            m_speedLabel->setColor(LAV);
            m_speedLabel->setPosition({sz.width / 2.f + 40.f, sz.height / 2.f + 8.f});
            m_mainLayer->addChild(m_speedLabel);
            m_dyn.push_back(m_speedLabel);
            float x = -80.f;
            for (int s : {10, 25, 50, 75}) {
                this->addSpeedPill(s, x, -26.f);
                x += 62.f;
            }
            x = -80.f;
            for (int s : {100, 150, 200, 300}) {
                this->addSpeedPill(s, x, -56.f);
                x += 62.f;
            }
        } else if (m_tab == 3) {
            this->addHeader("Bot", 104.f);
            this->addText("Esta categoria queda reservada.", -108.f, 70.f, .6f, GRAY);
            this->addText("Auto kill y sincronizacion con el bot necesitan ganchos", -108.f, 46.f, .6f, GRAY);
            this->addText("que todavia no estan probados en tu version del juego.", -108.f, 24.f, .6f, GRAY);
        } else if (m_tab == 4) {
            this->addHeader("Creador", 104.f);
            this->addText("Esta categoria queda reservada.", -108.f, 70.f, .6f, GRAY);
            this->addText("Las opciones del editor se activan solo cuando esten", -108.f, 46.f, .6f, GRAY);
            this->addText("probadas, para no romper tus niveles.", -108.f, 24.f, .6f, GRAY);
        } else if (m_tab == 5) {
            this->addToggle("lbl-fps", "FPS real", "Muestra los FPS reales en pantalla.", 0, 104.f);
            this->addToggle("lbl-clock", "Reloj", "Muestra la hora en pantalla.", 1, 104.f);
            this->addToggle("lbl-pct", "Porcentaje", "Muestra el porcentaje del nivel mientras juegas.", 0, 72.f);
            this->addToggle("lbl-speed", "Velocidad", "Muestra la velocidad actual del juego.", 1, 72.f);
            this->addToggle("lbl-session", "Tiempo de sesion", "Muestra cuanto tiempo llevas con el juego abierto.", 0, 40.f);
            this->addToggle("acc-pct", "Porcentaje preciso", "Muestra el porcentaje con dos decimales.", 1, 40.f);
            this->addToggle("hud-version", "Version del mod", "Muestra la version de VERITY.MOD en las etiquetas.", 0, 8.f);
            this->addToggle("hide-hud", "Ocultar etiquetas", "Oculta todas las etiquetas de pantalla.", 1, 8.f);
        } else if (m_tab == 6) {
            this->addHeader("Atajos", 104.f);
            this->addPill("Cerrar menu", -28.f, 70.f, 160.f, [this]() {
                this->onClose(nullptr);
            });
            this->addResetPill(140.f, 70.f);
            this->addText("Mas atajos llegan en proximas versiones.", -108.f, 30.f, .6f, GRAY);
        } else {
            this->addToggle("ui-right", "A la derecha", "Mueve las etiquetas a la esquina derecha.", 0, 104.f);
            this->addToggle("ui-big", "Grandes", "Hace mas grandes las etiquetas.", 1, 104.f);
            this->addToggle("ui-white", "Blancas", "Cambia las etiquetas de naranja a blanco.", 0, 72.f);
            this->addToggle("ui-dim", "Translucidas", "Hace las etiquetas semitransparentes.", 1, 72.f);
            this->addHeader("Tamano de la interfaz", 38.f);
            float x = -80.f;
            for (int s : {80, 100, 120}) {
                this->addPill(fmt::format("{}%", s), x, 8.f, 54.f, [this, s]() {
                    Mod::get()->setSavedValue<int>("ui-scale", s);
                    m_mainLayer->setScale(static_cast<float>(s) / 100.f);
                });
                x += 62.f;
            }
            this->addNote("El boton V siempre se queda en el menu principal", -26.f);
        }
        this->refresh();
    }

    bool init() {
        if (!Popup::init(500.f, 290.f, "square02b_001.png")) return false;
        m_bgSprite->setColor(BORDER);
        m_bgSprite->setZOrder(-10);
        auto sz = m_mainLayer->getContentSize();
        float cx = sz.width / 2.f;
        float cy = sz.height / 2.f;

        auto inner = makeBox(494.f, 284.f, BG);
        inner->setPosition({cx, cy});
        m_mainLayer->addChild(inner, -6);

        char const* names[] = {"Global", "Nivel", "Jugador", "Bot", "Creador", "Etiquetas", "Atajos", "Interfaz"};
        float y = 104.f;
        for (int i = 0; i < 8; i++) {
            auto bg = makeBox(118.f, 24.f, BOX);
            auto lbl = CCLabelBMFont::create(names[i], "chatFont.fnt");
            lbl->setScale(.9f);
            lbl->setPosition({59.f, 12.f});
            bg->addChild(lbl);
            m_tabBg.push_back(bg);
            m_tabLbl.push_back(lbl);
            auto btn = CCMenuItemExt::createSpriteExtra(bg, [this, i](CCMenuItemSpriteExtra*) {
                this->selectTab(i);
            });
            m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {-183.f, y});
            y -= 27.f;
        }

        auto brand = CCLabelBMFont::create("VERITY.MOD", "bigFont.fnt");
        brand->setScale(.38f);
        brand->setColor(ORANGE);
        brand->setPosition({cx - 183.f, cy - 122.f});
        m_mainLayer->addChild(brand);

        m_info = CCLabelBMFont::create("", "chatFont.fnt");
        m_info->setScale(.6f);
        m_info->