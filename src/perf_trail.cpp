#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <unordered_set>
#include "flags.hpp"

using namespace geode::prelude;

static std::unordered_set<PlayerObject*> g_hidden;

class $modify(NoTrail, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);
        if (!m_regularTrail) return;
        if (g_noTrail) {
            if (m_regularTrail->isVisible()) {
                g_hidden.insert(this);
                m_regularTrail->setVisible(false);
            }
        } else if (g_hidden.erase(this)) {
            m_regularTrail->setVisible(true);
        }
    }
};