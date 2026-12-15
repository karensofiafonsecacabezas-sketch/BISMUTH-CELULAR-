#include <Geode/Geode.hpp>
#include <Geode/modify/CCParticleSystem.hpp>
#include <unordered_set>
#include "flags.hpp"

using namespace geode::prelude;

// Particulas que ocultamos nosotros. Antes el ajuste solo sabia esconder:
// al apagarlo las particulas se quedaban invisibles hasta reiniciar el juego.
// Guardando las que tocamos podemos devolverlas a su estado original.
static std::unordered_set<CCParticleSystem*> g_suppressed;

class $modify(NoParticles, CCParticleSystem) {
    void update(float dt) {
        if (g_noParticles) {
            if (this->isVisible()) {
                g_suppressed.insert(this);
                this->setVisible(false);
            }
            return;
        }
        if (g_suppressed.erase(this)) {
            this->setVisible(true);
        }
        CCParticleSystem::update(dt);
    }

    void onExit() {
        g_suppressed.erase(this);
        CCParticleSystem::onExit();
    }
};