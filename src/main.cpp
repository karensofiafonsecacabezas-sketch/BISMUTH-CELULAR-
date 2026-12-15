#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/binding/CCLabelBMFont.hpp>
#include <Geode/binding/CCScale9Sprite.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <cmath>
#include <ctime>
#include "flags.hpp"

using namespace geode::prelude;

// v1.5.0 - VERITY.MOD
static char const* VERITY_VERSION = "v1.5.0";

namespace {
constexpr ccColor4B ORANGE = {255, 140, 0, 255};
constexpr ccColor4B BORDER = {74, 80, 110, 255};
constexpr ccColor4B BG = {37, 41, 60, 255};
constexpr ccColor4B BOX = {49, 54, 80, 255};
constexpr ccColor4B LAV = {226, 226, 255, 255};
constexpr ccColor4B INK = {30, 32, 48, 255};
constexpr ccColor4B WHITE = {255, 255, 255, 255};
constexpr ccColor4B GRAY = {150, 156, 184, 255};
} // namespace

static float g_speed = 1.f;
static float g_fps = 0.f;
static float g_frameTime = 0.f;
static int g_frameCount = 0;
static time_t g_sessionStart = time(nullptr);

static CCLabelBMFont* g_hud = nullptr;

static void tickFps() {
    g_frameCount = 0;
    g_frameTime = 0.f;
}

// Limita los FPS. El ajuste vive en mod.json ("fps-cap") y se puede
// cambiar desde el panel en caliente.
static void applyFpsCap() {
    int cap = (int)Mod::get()->getSettingValue<int64_t>("fps-cap");
    if (cap < 30) cap = 30;
    if (cap > 240) cap = 240;
    CCDirector::get()->setAnimationInterval(1.f / (float)cap);
}

static void refreshHud() {
    if (!g_hud) return;
    if (g_hideHud) {
        g_hud->setVisible(false);
        return;
    }
    g_hud->setVisible(true);

    std::string line;
    auto p = PlayLayer::get();
    if (p && g_showPct) {
        float pct = p->getCurrentPercent();
        if (g_accPct) {
            line += fmt::format("{:.2f}%", pct);
        } else {
            line += fmt::format("{}%", (int)pct);
        }
    }
    if (g_showFps) {
        line += fmt::format("  {:.0f} FPS", g_fps);
    }
    if (g_clock) {
        auto t = std::time(nullptr);
        std::tm tm {};
        localtime_r(&t, &tm);
        char buf[16];
        std::strftime(buf, sizeof(buf), "%H:%M", &tm);
        line += fmt::format("  {}", buf);
    }
    if (g_showSpeed) {
        line += fmt::format("  {:.2f}x", g_speed);
    }
    if (g_session) {
        int secs = (int)(std::time(nullptr) - g_sessionStart);
        line += fmt::format("  {}h {:02d}m", secs / 3600, (secs % 3600) / 60);
    }
    if (g_hudVersion) {
        line += fmt::format("  VERITY {}", VERITY_VERSION);
    }
    g_hud->setString(line.c_str());
}

// El HUD vive en la escena activa, asi que hay que volver a colgarlo
// cada vez que el juego cambia de escena (menu <-> nivel).
static void ensureHud(CCNode* parent) {
    if (!parent) return;
    if (!g_hud) {
        auto lbl = CCLabelBMFont::create("", "bigFont.fnt");
        lbl->setScale(.42f);
        lbl->setColor(ORANGE);
        lbl->setPosition({16.f, 30.f});
        lbl->setAnchorPoint({0.f, 0.5f});
        lbl->setZOrder(9999);
        g_hud = lbl;
    }
    if (g_hud->getParent() != parent) {
        g_hud->removeFromParentAndCleanup(false);
        parent->addChild(g_hud);
    }
}

class $modify(VeritySchedulerHook, CCScheduler) {
    void update(float dt) {
        // Multiplicador de velocidad. Se aplica al dt del scheduler, que
        // es el mismo intervalo que usa el juego: asi el fisico no se
        // desincroniza y no hace falta ningun sleep propio.
        if (g_speed != 1.f) {
            dt *= g_speed;
        }
        g_frameCount++;
        g_frameTime += dt;
        if (g_frameTime >= 0.5f) {
            g_fps = g_frameCount / g_frameTime;
            tickFps();
        }
        refreshHud();
        CCScheduler::update(dt);
    }
};

// --- Panel -----------------------------------------------------------------

class VerityPopup;

static CCMenuItemSpriteExtra* makeOrangeButton();

class $modify(VerityPlay, PlayLayer) {
    bool init() {
        if (!PlayLayer::init()) return false;
        ensureHud(this);
        return true;
    }
};

class $modify(VerityMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        ensureHud(this);
        auto bottom = this->getChildByID("bottom-menu");
        if (!bottom) return true;
        bottom->addChild(makeOrangeButton());
        bottom->updateLayout();
        return true;
    }
};

class VerityPopup : public Popup<VerityPopup> {
protected:
    CCLabelBMFont* m_info = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;
    CCMenu* m_buttonMenu = nullptr;
    CCNode* m_mainLayer = nullptr;
    std::vector<CCNode*> m_tabBg;
    std::vector<CCNode*> m_tabLbl;
    std::vector<CCNode*> m_dyn;
    int m_tab = 0;

    static CCNode* makeBox(float w, float h, ccColor4B color) {
        auto spr = CCScale9Sprite::create("square02b_001.png", CCRectMake(0, 0, 12, 12), CCPointZero, CCPointZero);
        spr->setContentSize({w, h});
        spr->setColor(color);
        return spr;
    }

    void addText(std::string const& txt, float x, float y, float scale, ccColor4B color) {
        auto lbl = CCLabelBMFont::create(txt.c_str(), "chatFont.fnt");
        lbl->setScale(scale);
        lbl->setColor(color);
        lbl->setPosition({x, y});
        lbl->setAnchorPoint({0.f, 0.5f});
        m_mainLayer->addChild(lbl);
        m_dyn.push_back(lbl);
    }

    void addHeader(std::string const& txt, float y) {
        auto lbl = CCLabelBMFont::create(txt.c_str(), "bigFont.fnt");
        lbl->setScale(.55f);
        lbl->setColor(ORANGE);
        lbl->setPosition({-172.f, y});
        lbl->setAnchorPoint({0.f, 0.5f});
        m_mainLayer->addChild(lbl);
        m_dyn.push_back(lbl);
    }

    void addToggle(char const* key, std::string const& name, std::string const& desc,
                  int col, float y) {
        (void)desc;
        float x = col == 0 ? -100.f : 78.f;
        bool on = Mod::get()->getSavedValue<bool>(key, false);
        auto lbl = CCLabelBMFont::create(name.c_str(), "chatFont.fnt");
        lbl->setScale(.72f);
        lbl->setColor(on ? ORANGE : LAV);
        lbl->setPosition({x + 18.f, y});
        lbl->setAnchorPoint({0.f, 0.5f});
        m_mainLayer->addChild(lbl);
        m_dyn.push_back(lbl);

        auto box = makeBox(30.f, 18.f, BOX);
        box->setPosition({x, y});
        m_mainLayer->addChild(box);
        m_dyn.push_back(box);
        auto knob = CCLabelBMFont::create(on ? "X" : "-", "chatFont.fnt");
        knob->setScale(.55f);
        knob->setColor(on ? ORANGE : GRAY);
        knob->setPosition({0.f, 0.f});
        box->addChild(knob);

        std::string nm = name;
        std::string ds = desc;
        auto btn = CCMenuItemExt::createSpriteExtra(box, [this, key, nm, ds](CCMenuItemSpriteExtra*) {
            bool now = !Mod::get()->getSavedValue<bool>(key, false);
            Mod::get()->setSavedValue<bool>(key, now, true);
            refreshFlags();
            this->refresh();
            if (m_info) m_info->setString(ds.c_str());
            if (g_notifyChange) {
                Notification::create(fmt::format("{}: {}", nm, now ? "SI" : "NO"),
                                     NotificationIcon::Success)
                    ->show();
            }
        });
        m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {x, y});
    }

    void addPill(std::string const& txt, float x, float y, float w, std::function<void()> cb) {
        auto bg = makeBox(w, 26.f, BOX);
        bg->setPosition({x, y});
        m_mainLayer->addChild(bg);
        m_dyn.push_back(bg);
        auto lbl = CCLabelBMFont::create(txt.c_str(), "chatFont.fnt");
        lbl->setScale(.7f);
        lbl->setColor(LAV);
        lbl->setPosition({0.f, 0.f});
        bg->addChild(lbl);
        auto btn = CCMenuItemExt::createSpriteExtra(bg, [cb](CCMenuItemSpriteExtra*) {
            cb();
        });
        m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {x, y});
    }

    void addSpeedPill(int s, float x, float y) {
        bool active = std::abs(g_speed - (float)s / 100.f) < 0.001f;
        std::string txt = fmt::format("{}%", s);
        auto bg = makeBox(54.f, 26.f, active ? ORANGE : BOX);
        bg->setPosition({x, y});
        m_mainLayer->addChild(bg);
        m_dyn.push_back(bg);
        auto lbl = CCLabelBMFont::create(txt.c_str(), "chatFont.fnt");
        lbl->setScale(.7f);
        lbl->setColor(active ? INK : LAV);
        lbl->setPosition({0.f, 0.f});
        bg->addChild(lbl);
        int v = s;
        auto btn = CCMenuItemExt::createSpriteExtra(bg, [this, v](CCMenuItemSpriteExtra*) {
            g_speed = (float)v / 100.f;
            refreshFlags();
            this->refresh();
            this->updateSpeedLabel();
        });
        m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {x, y});
    }

    void stepSpeed(float d) {
        g_speed += d;
        if (g_speed < 0.1f) g_speed = 0.1f;
        if (g_speed > 5.f) g_speed = 5.f;
        refreshFlags();
        this->refresh();
        this->updateSpeedLabel();
    }

    void updateSpeedLabel() {
        if (m_speedLabel) {
            m_speedLabel->setString(fmt::format("{:.2f}x", g_speed).c_str());
        }
    }

    void selectTab(int index) {
        m_tab = index;
        if (m_info) m_info->setString("VERITY.MOD v1.5.0");
        for (int i = 0; i < (int)m_tabBg.size(); i++) {
            auto bg = (CCNode*)m_tabBg[i];
            auto lbl = (CCLabelBMFont*)m_tabLbl[i];
            bool active = i == index;
            bg->setColor(active ? ORANGE : BOX);
            lbl->setColor(active ? INK : LAV);
        }
        this->buildTab();
    }

    void refresh() {
        for (auto n : m_dyn) n->removeFromParentAndCleanup(true);
        m_dyn.clear();
        this->buildTab();
    }

    void buildTab() {
        auto sz = m_mainLayer->getContentSize();
        float cx = sz.width / 2.f;

        if (m_tab == 0) {
            this->addHeader("Global", 116.f);
            this->addToggle("light-mode", "Modo ligero", "Activa de golpe sin particulas, sin efectos de muerte, sin sacudida y sin estela.", 0, 92.f);
            this->addToggle("notify-change", "Avisar al cambiar", "Muestra una notificacion cada vez que cambias un ajuste.", 1, 92.f);
            this->addToggle("menu-saver", "Ahorro en menus", "Reduce el gasto de recursos en el menu principal.", 0, 60.f);
            this->addToggle("pause-saver", "Ahorro en pausa", "Reduce el gasto de recursos con el juego en pausa.", 1, 60.f);
            this->addToggle("hide-pause-btn", "Ocultar boton en pausa", "Quita el boton V de la pantalla de pausa. El del menu principal se queda.", 0, 28.f);
            this->addHeader("Limite de FPS", 4.f);
            float x = -80.f;
            for (int c : {30, 60, 120, 240}) {
                int cap = (int)Mod::get()->getSettingValue<int64_t>("fps-cap");
                bool active = cap == c;
                std::string txt = fmt::format("{}", c);
                auto bg = makeBox(54.f, 26.f, active ? ORANGE : BOX);
                bg->setPosition({x, -22.f});
                m_mainLayer->addChild(bg);
                m_dyn.push_back(bg);
                auto lbl = CCLabelBMFont::create(txt.c_str(), "chatFont.fnt");
                lbl->setScale(.7f);
                lbl->setColor(active ? INK : LAV);
                lbl->setPosition({0.f, 0.f});
                bg->addChild(lbl);
                int v = c;
                auto btn = CCMenuItemExt::createSpriteExtra(bg, [this, v](CCMenuItemSpriteExtra*) {
                    Mod::get()->setSettingValue<int64_t>("fps-cap", v);
                    applyFpsCap();
                    this->refresh();
                });
                m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {x, -22.f});
                x += 62.f;
            }
            this->addPill("Restablecer todo", -30.f, -66.f, 160.f, [this]() {
                char const* keys[] = {
                    "perf-particles", "perf-death", "perf-shake", "perf-trail",
                    "pause-saver", "menu-saver", "speed-gameplay",
                    "lbl-fps", "lbl-clock", "lbl-pct", "lbl-speed", "lbl-session",
                    "ui-right", "ui-big", "ui-white", "ui-dim", "hide-pause-btn",
                    "confirm-restart", "confirm-quit", "light-mode", "notify-change",
                    "no-end-shake", "acc-pct", "hud-version", "hide-hud"
                };
                for (auto k : keys) Mod::get()->setSavedValue<bool>(k, false);
                g_speed = 1.f;
                Mod::get()->setSettingValue<int64_t>("fps-cap", 60);
                Mod::get()->setSavedValue<int>("ui-scale", 100);
                m_mainLayer->setScale(1.f);
                applyFpsCap();
                refreshFlags();
                tickFps();
                Notification::create("Ajustes restablecidos", NotificationIcon::Success)->show();
                this->onClose(nullptr);
            });
            this->addText("El limite no puede pasar de los FPS que da tu pantalla.", 60.f, -66.f, .6f, GRAY);
        } else if (m_tab == 1) {
            this->addHeader("Nivel", 116.f);
            this->addToggle("confirm-restart", "Confirmar reiniciar", "Pide confirmacion antes de reiniciar el nivel.", 0, 92.f);
            this->addToggle("confirm-quit", "Confirmar salir", "Pide confirmacion antes de abandonar el nivel.", 1, 92.f);
            this->addToggle("no-end-shake", "Sin sacudida al terminar", "La camara no tiembla cuando llegas al 100%.", 0, 60.f);
            this->addToggle("speed-gameplay", "Velocidad solo en niveles", "El multiplicador de velocidad no se aplica en los menus.", 1, 60.f);
            this->addText("Todo lo de esta categoria se aplica mientras juegas un nivel.", 60.f, 20.f, .62f, GRAY);
        } else if (m_tab == 2) {
            this->addHeader("Jugador", 116.f);
            this->addToggle("perf-particles", "Sin particulas", "Oculta las particulas del juego y las restaura al apagar.", 0, 92.f);
            this->addToggle("perf-death", "Sin efecto de muerte", "Quita la explosion y el efecto de sonido de la muerte.", 1, 92.f);
            this->addToggle("perf-shake", "Sin sacudida de camara", "La camara no tiembla durante el nivel.", 0, 60.f);
            this->addToggle("perf-trail", "Sin estela", "Oculta la estela del icono y la restaura al apagar.", 1, 60.f);
            this->addHeader("Velocidad", 30.f);
            this->addPill("-", -150.f, -6.f, 34.f, [this]() { this->stepSpeed(-0.05f); });
            this->addPill("+", 150.f, -6.f, 34.f, [this]() { this->stepSpeed(0.05f); });
            m_speedLabel = CCLabelBMFont::create(fmt::format("{:.2f}x", g_speed).c_str(), "bigFont.fnt");
            m_speedLabel->setScale(.7f);
            m_speedLabel->setColor(ORANGE);
            m_speedLabel->setPosition({cx - 183.f, -6.f});
            m_mainLayer->addChild(m_speedLabel);
            m_dyn.push_back(m_speedLabel);
            float x = -80.f;
            for (int s : {10, 25, 50, 75}) {
                this->addSpeedPill(s, x, -44.f);
                x += 62.f;
            }
            x = -80.f;
            for (int s : {100, 150, 200, 300}) {
                this->addSpeedPill(s, x, -76.f);
                x += 62.f;
            }
        } else if (m_tab == 3) {
            this->addHeader("Bot", 116.f);
            this->addText("Sincronizacion con el bot, auto kill y jump hack llegan en la", -100.f, 80.f, .62f, GRAY);
            this->addText("proxima version: necesitan ganchos del bot que todavia no", -100.f, 58.f, .62f, GRAY);
            this->addText("estan probados en tu version del juego.", -100.f, 36.f, .62f, GRAY);
            this->addText("Por ahora la categoria queda reservada.", -100.f, 4.f, .62f, GRAY);
        } else if (m_tab == 4) {
            this->addHeader("Creador", 116.f);
            this->addText("Modo editor, forzar plataforma y cambios de color por", -100.f, 80.f, .62f, GRAY);
            this->addText("objeto llegan cuando esten probados en el editor de", -100.f, 58.f, .62f, GRAY);
            this->addText("niveles. No se activan a ciegas para no romper niveles.", -100.f, 36.f, .62f, GRAY);
        } else if (m_tab == 5) {
            this->addHeader("Etiquetas", 116.f);
            this->addToggle("lbl-fps", "FPS real", "Muestra los FPS reales en pantalla.", 0, 92.f);
            this->addToggle("lbl-clock", "Reloj", "Muestra la hora en pantalla.", 1, 92.f);
            this->addToggle("lbl-pct", "Porcentaje", "Muestra el porcentaje del nivel mientras juegas.", 0, 60.f);
            this->addToggle("lbl-speed", "Velocidad", "Muestra la velocidad actual del juego.", 1, 60.f);
            this->addToggle("lbl-session", "Tiempo de sesion", "Muestra cuanto tiempo llevas con el juego abierto.", 0, 28.f);
            this->addToggle("acc-pct", "Porcentaje preciso", "Muestra el porcentaje con dos decimales.", 1, 28.f);
            this->addToggle("hud-version", "Version del mod", "Muestra la version de VERITY.MOD en el HUD.", 0, -4.f);
            this->addToggle("hide-hud", "Ocultar etiquetas", "Oculta todas las etiquetas del HUD.", 1, -4.f);
        } else if (m_tab == 6) {
            this->addHeader("Atajos", 116.f);
            this->addPill("Cerrar menu", -30.f, 88.f, 160.f, [this]() {
                this->onClose(nullptr);
            });
            this->addText("Atajos de teclado globales (abrir el menu con una tecla)", -100.f, 50.f, .62f, GRAY);
            this->addText("y combinaciones rapidas llegan en la proxima version:", -100.f, 28.f, .62f, GRAY);
            this->addText("Toggle, Instant Mirror, Legacy Pulse y Speedhack 3.0.", -100.f, 6.f, .62f, GRAY);
        } else {
            this->addHeader("Interfaz", 116.f);
            this->addToggle("ui-right", "Etiquetas a la derecha", "Mueve las etiquetas a la esquina derecha.", 0, 92.f);
            this->addToggle("ui-big", "Etiquetas grandes", "Hace mas grandes las etiquetas.", 1, 92.f);
            this->addToggle("ui-white", "Etiquetas blancas", "Cambia las etiquetas de naranja a blanco.", 0, 60.f);
            this->addToggle("ui-dim", "Etiquetas translucidas", "Hace las etiquetas semitransparentes.", 1, 60.f);
            this->addHeader("Tamano de la interfaz", 30.f);
            float x = -80.f;
            for (int s : {80, 100, 120}) {
                int cur = Mod::get()->getSavedValue<int>("ui-scale", 100);
                bool active = cur == s;
                std::string txt = fmt::format("{}%", s);
                auto bg = makeBox(54.f, 26.f, active ? ORANGE : BOX);
                bg->setPosition({x, -6.f});
                m_mainLayer->addChild(bg);
                m_dyn.push_back(bg);
                auto lbl = CCLabelBMFont::create(txt.c_str(), "chatFont.fnt");
                lbl->setScale(.7f);
                lbl->setColor(active ? INK : LAV);
                lbl->setPosition({0.f, 0.f});
                bg->addChild(lbl);
                int v = s;
                auto btn = CCMenuItemExt::createSpriteExtra(bg, [this, v](CCMenuItemSpriteExtra*) {
                    Mod::get()->setSavedValue<int>("ui-scale", v);
                    m_mainLayer->setScale(static_cast<float>(v) / 100.f);
                    this->refresh();
                });
                m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {x, -6.f});
                x += 62.f;
            }
            this->addText("El boton V sigue visible en el menu principal.", 60.f, -48.f, .62f, GRAY);
        }
    }

    bool init() {
        if (!Popup::init(500.f, 340.f, "square02b_001.png")) return false;
        m_bgSprite->setColor(BORDER);
        m_bgSprite->setZOrder(-10);
        auto sz = m_mainLayer->getContentSize();
        float cx = sz.width / 2.f;
        float cy = sz.height / 2.f;

        auto inner = makeBox(494.f, 334.f, BG);
        inner->setPosition({cx, cy});
        m_mainLayer->addChild(inner, -6);

        // Las 8 categorias del panel de referencia.
 