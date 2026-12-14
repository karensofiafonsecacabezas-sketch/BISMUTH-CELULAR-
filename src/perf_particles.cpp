#include <Geode/Geode.hpp>
#include <Geode/modify/CCParticleSystem.hpp>
#include "flags.hpp"

using namespace geode::prelude;

class $modify(NoParticles, CCParticleSystem) {
    void update(float dt) {
        if (g_noParticles) {
            this->setVisible(false);
            return;
        }
        CCParticleSystem::update(dt);
    }
};