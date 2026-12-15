#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include "flags.hpp"

using namespace geode::prelude;

class $modify(NoTrail, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);
        // Antes solo se ocultaba: al apagar el ajuste la estela no volvia.
        if (m_regularTrail) {
            m_regularTrail->setVisible(!g_noTrail);
        }
    }
};