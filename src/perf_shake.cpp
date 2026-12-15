#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include "flags.hpp"

using namespace geode::prelude;

class $modify(NoShake, GJBaseGameLayer) {
    void shakeCamera(float duration, float strength, float interval) {
        if (g_noShake) return;
        // "Sin sacudida al terminar": el temblor del 100% es el que mas
        // molesta, asi que se puede quitar solo para ese momento.
        if (g_noEndShake) {
            if (auto p = PlayLayer::get()) {
                if (p->getCurrentPercent() >= 100.f) return;
            }
        }
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }
};