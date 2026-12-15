#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include "common.hpp"

static CCMenuItemSpriteExtra* makeOrangeButton() {
    auto label = CCLabelBMFont::create("V", "bigFont.fnt");
    auto spr = CircleButtonSprite::create(label, CircleBaseColor::Gray, CircleBaseSize::Medium);
    spr->setColor(ORANGE);
    return CCMenuItemExt::createSpriteExtra(spr, [](CCMenuItemSpriteExtra*) {
        openVerityPopup();
    });
}

class $modify(VerityMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto bottom = this->getChildByID("bottom-menu");
        if (!bottom) return true;
        bottom->addChild(makeOrangeButton());
        bottom->updateLayout();
        return true;
    }
};

class $modify(VerityPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (Mod::get()->getSavedValue<bool>("hide-pause-btn", false)) return;
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        auto btn = makeOrangeButton();
        auto win = CCDirector::get()->getWinSize();
        btn->setPosition({win.width - 30.f, win.height - 30.f});
        menu->addChild(btn);
        this->addChild(menu);
    }
};

$on_mod(Loaded) {
    g_speed = 1.f;
    refreshFlags();
    tickFps();
}