#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include "flags.hpp"

using namespace geode::prelude;

class $modify(NoTrail, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);
        if (g_noTrail && m_regularTrail) {
            m_regularTrail->setVisible(false);
        }
    }
};