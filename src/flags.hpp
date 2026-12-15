#pragma once
#include <Geode/Geode.hpp>

inline bool g_noParticles = false;
inline bool g_noDeathFx = false;
inline bool g_autoLdm = false;
inline bool g_speedGameplayOnly = false;
inline bool g_noShake = false;
inline bool g_noTrail = false;

inline void refreshFlags() {
    auto m = geode::Mod::get();
    g_noParticles = m->getSavedValue<bool>("perf-particles", false);
    g_noDeathFx = m->getSavedValue<bool>("perf-death", false);
    g_autoLdm = m->getSavedValue<bool>("perf-ldm", false);
    g_speedGameplayOnly = m->getSavedValue<bool>("speed-gameplay", false);
    g_noShake = m->getSavedValue<bool>("perf-shake", false);
    g_noTrail = m->getSavedValue<bool>("perf-trail", false);
}