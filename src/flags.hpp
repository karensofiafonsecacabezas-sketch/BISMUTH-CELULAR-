#pragma once
#include <Geode/Geode.hpp>

// Estado global del mod. Cada ajuste se lee una vez por frame (o al
// cambiar) y los hooks solo miran estas variables, nunca el disco.
inline bool g_noParticles = false;
inline bool g_noDeathFx = false;
inline bool g_speedGameplayOnly = false;
inline bool g_noShake = false;
inline bool g_noTrail = false;
inline bool g_noEndShake = false;
inline bool g_lightMode = false;
inline bool g_hideHud = false;
inline bool g_accPct = false;
inline bool g_hudVersion = false;
inline bool g_notifyChange = false;
inline bool g_showPct = false;
inline bool g_showFps = false;
inline bool g_clock = false;
inline bool g_showSpeed = false;
inline bool g_session = false;

inline void refreshFlags() {
    auto m = geode::Mod::get();
    g_noParticles = m->getSavedValue<bool>("perf-particles", false);
    g_noDeathFx = m->getSavedValue<bool>("perf-death", false);
    g_speedGameplayOnly = m->getSavedValue<bool>("speed-gameplay", false);
    g_noShake = m->getSavedValue<bool>("perf-shake", false);
    g_noTrail = m->getSavedValue<bool>("perf-trail", false);
    g_noEndShake = m->getSavedValue<bool>("no-end-shake", false);
    g_hideHud = m->getSavedValue<bool>("hide-hud", false);
    g_accPct = m->getSavedValue<bool>("acc-pct", false);
    g_hudVersion = m->getSavedValue<bool>("hud-version", false);
    g_notifyChange = m->getSavedValue<bool>("notify-change", false);
    g_showPct = m->getSavedValue<bool>("lbl-pct", false);
    g_showFps = m->getSavedValue<bool>("lbl-fps", false);
    g_clock = m->getSavedValue<bool>("lbl-clock", false);
    g_showSpeed = m->getSavedValue<bool>("lbl-speed", false);
    g_session = m->getSavedValue<bool>("lbl-session", false);

    // "Modo ligero": activa de golpe las cuatro opciones de rendimiento.
    g_lightMode = m->getSavedValue<bool>("light-mode", false);
    if (g_lightMode) {
        g_noParticles = true;
        g_noDeathFx = true;
        g_noShake = true;
        g_noTrail = true;
    }
}