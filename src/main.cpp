#include <Geode/Geode.hpp>

using namespace geode::prelude;

static void applyFps(int64_t fps) {
    if (fps < 30) fps = 30;
    CCDirector::get()->setAnimationInterval(1.0 / static_cast<double>(fps));
    log::info("Límite de FPS: {}", fps);
}

$on_mod(Loaded) {
    auto m = Mod::get();
    applyFps(m->getSettingValue<int64_t>("fps-cap"));
    listenForSettingChanges<int64_t>("fps-cap", [](int64_t v) {
        applyFps(v);
    });
}