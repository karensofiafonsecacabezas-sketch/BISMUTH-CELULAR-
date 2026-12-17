#pragma once
#include "popup_base.hpp"
#include "bot.hpp"

class VerityBot : public VerityBase {
protected:
    std::vector<Pill> m_modePills;
    CCLabelBMFont* m_botName = nullptr;
    CCLabelBMFont* m_botStatus = nullptr;

    void refreshBot() {
        auto names = botList();
        int n = static_cast<int>(names.size());
        if (g_botSel >= n) g_botSel = n - 1;
        if (g_botSel < 0) g_botSel = 0;
        for (auto& p : m_modePills) paint(p, p.v == static_cast<int>(g_botMode));
        if (m_botName) {
            std::string label = names.empty() ? std::string("(sin replays)") : names[g_botSel];
            if (label.size() > 22) label = label.substr(0, 22);
            m_botName->setString(label.c_str());
        }
        if (m_botStatus) {
            m_botStatus->setString(fmt::format("Pasos grabados: {}   Actual: {}",
                g_botInputs.size(), g_botName.empty() ? std::string("-") : g_botName).c_str());
        }
    }

    void moveBotSel(int d) {
        auto names = botList();
        if (names.empty()) return;
        int n = static_cast<int>(names.size());
        g_botSel = ((g_botSel + d) % n + n) % n;
        this->refreshBot();
    }

    void buildBotTab() {
        auto sz = m_mainLayer->getContentSize();
        m_modePills.clear();
        this->addHeader("Bot de replays", 108.f);

        char const* modes[] = {"Desactivado", "Grabar", "Reproducir"};
        float mx[] = {-50.f, 52.f, 154.f};
        for (int i = 0; i < 3; i++) {
            auto p = this->addPill(modes[i], mx[i], 80.f, 96.f, [this, i]() {
                g_botMode = static_cast<BotMode>(i);
                if (g_botMode == BotMode::Record && g_botName.empty()) botNew();
                if (g_botMode == BotMode::Playback && g_botInputs.empty()) {
                    Notification::create("No hay replay cargado", NotificationIcon::Error)->show();
                }
                this->refreshBot();
            });
            p.v = i;
            m_modePills.push_back(p);
        }

        this->addText("Replays", -108.f, 50.f, .72f, WHITE);
        this->addPill("<", 18.f, 50.f, 30.f, [this]() { this->moveBotSel(-1); });
        m_botName = CCLabelBMFont::create("", "chatFont.fnt");
        m_botName->setScale(.75f);
        m_botName->setPosition({sz.width / 2.f + 102.f, sz.height / 2.f + 50.f});
        m_mainLayer->addChild(m_botName);
        m_dyn.push_back(m_botName);
        this->addPill(">", 186.f, 50.f, 30.f, [this]() { this->moveBotSel(1); });

        this->addToggle("bot-ignore", "Ignorar entradas", "Mientras reproduces un replay, tus toques no cuentan.", 0, 20.f);

        this->addPill("Nuevo", -50.f, -12.f, 96.f, [this]() {
            botNew();
            Notification::create("Replay nuevo: " + g_botName, NotificationIcon::Success)->show();
            this->refreshBot();
        });
        this->addPill("Guardar", 52.f, -12.f, 96.f, [this]() {
            if (g_botInputs.empty()) {
                Notification::create("No hay nada que guardar", NotificationIcon::Error)->show();
            } else if (botSave()) {
                Notification::create("Guardado: " + g_botName, NotificationIcon::Success)->show();
            } else {
                Notification::create("No se pudo guardar", NotificationIcon::Error)->show();
            }
            this->refreshBot();
        });
        this->addPill("Cargar", 154.f, -12.f, 96.f, [this]() {
            auto names = botList();
            if (names.empty()) {
                Notification::create("No hay replays guardados", NotificationIcon::Error)->show();
            } else if (botLoad(names[g_botSel])) {
                Notification::create("Cargado: " + names[g_botSel], NotificationIcon::Success)->show();
            } else {
                Notification::create("No se pudo cargar", NotificationIcon::Error)->show();
            }
            this->refreshBot();
        });
        this->addPill("Borrar", -50.f, -42.f, 96.f, [this]() {
            auto names = botList();
            if (names.empty()) {
                Notification::create("No hay replays guardados", NotificationIcon::Error)->show();
            } else if (botDelete(names[g_botSel])) {
                Notification::create("Borrado: " + names[g_botSel], NotificationIcon::Success)->show();
            } else {
                Notification::create("No se pudo borrar", NotificationIcon::Error)->show();
            }
            this->refreshBot();
        });
        this->addPill("Carpeta", 52.f, -42.f, 96.f, [this]() {
            FLAlertLayer::create("Carpeta de replays", botDirPath(), "OK")->show();
        });

        m_botStatus = CCLabelBMFont::create("", "chatFont.fnt");
        m_botStatus->setScale(.55f);
        m_botStatus->setColor(GRAY);
        m_botStatus->setAnchorPoint({0.f, .5f});
        m_botStatus->setPosition({sz.width / 2.f - 108.f, sz.height / 2.f - 72.f});
        m_mainLayer->addChild(m_botStatus);
        m_dyn.push_back(m_botStatus);

        this->addNote("Funciona mejor sin puntos de control. Cada reinicio borra lo grabado.", -96.f);
        this->refreshBot();
    }

    void resetBotUi() {
        m_botName = nullptr;
        m_botStatus = nullptr;
        m_modePills.clear();
    }
};