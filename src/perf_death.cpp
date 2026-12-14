#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include "flags.hpp"

using namespace geode::prelude;

class $modify(NoDeathFx, PlayerObject) {
    void playDeathEffect() {
        if (g_noDeathFx) return;
        PlayerObject::playDeathEffect();
    }
};