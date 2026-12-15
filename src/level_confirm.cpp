#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

class $modify(ConfirmPause, PauseLayer) {
    void onRestart(CCObject* sender) {
        if (!Mod::get()->getSavedValue<bool>("confirm-restart", false)) {
            PauseLayer::onRestart(sender);
            return;
        }
        createQuickPopup("Reiniciar", "Seguro que quieres reiniciar el nivel?", "No", "Si",
            [this, sender](auto, bool yes) {
                if (yes) PauseLayer::onRestart(sender);
            });
    }

    void onQuit(CCObject* sender) {
        if (!Mod::get()->getSavedValue<bool>("confirm-quit", false)) {
            PauseLayer::onQuit(sender);
            return;
        }
        createQuickPopup("Salir", "Seguro que quieres salir del nivel?", "No", "Si",
            [this, sender](auto, bool yes) {
                if (yes) PauseLayer::onQuit(sender);
            });
    }
};