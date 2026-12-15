#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include "flags.hpp"

using namespace geode::prelude;

class $modify(NoShake, GJBaseGameLayer) {
    void shakeCamera(float duration, float strength, float interval) {
        if (g_noShake) return;
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }
};