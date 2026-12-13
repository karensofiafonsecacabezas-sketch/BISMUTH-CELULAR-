#include <Geode/Geode.hpp>
using namespace geode::prelude;

$on_mod(Loaded) {
    auto m = Mod::get();
    bool batching = m->getSettingValue<bool>("batching");
    int scale = m->getSettingValue<int>("scale");
    log::info("batching={} scale={}", batching, scale);
}