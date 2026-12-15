#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "flags.hpp"

using namespace geode::prelude;

class $modify(AutoLdm, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (g_autoLdm && level && level->m_lowDetailMode) {
            level->m_lowDetailModeToggled = true;
        }
        return PlayLayer::init(level, useReplay, dontCreateObjects);
    }
};