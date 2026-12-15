#include "popup_base.hpp"

class VerityPopup : public VerityBase {
protected:
    void buildTab() override {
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
        m_info->setColor(GRAY);
        m_info->setPosition({cx + 55.f, cy - 128.f});
        m_mainLayer->addChild(m_info);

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

void openVerityPopup() {
    VerityPopup::create()->show();
}