#pragma once
#include <Geode/Geode.hpp>

inline bool g_noParticles = false;
inline bool g_noDeathFx = false;
inline bool g_autoLdm = false;
inline bool g_speedGameplayOnly = false;
inline bool g_noShake = false;
inline bool g_noTrail = false;
inline bool g_noEndShake = false;
inline bool g_lightMode = false;
inline bool g_hideHud = false;
inline bool g_accPct = false;
inline bool g_hudVersion = false;
inline bool g_notifyChange = false;

inline void refreshFlags() {
    auto m = geode::Mod::get();
    g_noParticles = m->getSavedValue<bool>("perf-particles", false);
    g_noDeathFx = m->getSavedValue<bool>("perf-death", false);
    g_autoLdm = m->getSavedValue<bool>("perf-ldm", false);
    g_speedGameplayOnly = m->getSavedValue<bool>("speed-gameplay", false);
    g_noShake = m->getSavedValue<bool>("perf-shake", false);
    g_noTrail = m->getSavedValue<bool>("perf-trail", false);
    g_noEndShake = m->getSavedValue<bool>("no-end-shake", false);
    g_hideHud = m->getSavedValue<bool>("hide-hud", false);
    g_accPct = m->getSavedValue<bool>("acc-pct", false);
    g_hudVersion = m->getSavedValue<bool>("hud-version", false);
    g_notifyChange = m->getSavedValue<bool>("notify-change", false);

    g_lightMode = m->getSavedValue<bool>("light-mode", false);
    if (g_lightMode) {
        g_noParticles = true;
        g_noDeathFx = true;
        g_noShake = true;
        g_noTrail = true;
    }
}