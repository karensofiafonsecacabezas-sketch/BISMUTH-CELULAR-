#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

static void applyFps(int64_t fps) {
    if (fps < 30) fps = 30;
    CCDirector::get()->setAnimationInterval(1.0 / static_cast<double>(fps));
}

class BismuthPopup : public Popup {
protected:
    CCLabelBMFont* m_info = nullptr;

    void refresh() {
        auto fps = Mod::get()->getSettingValue<int64_t>("fps-cap");
        m_info->setString(fmt::format("FPS actual: {}", fps).c_str());
    }

    bool init() {
        if (!Popup::init(320.f, 190.f, "square02b_001.png")) return false;
        m_bgSprite->setColor({255, 140, 0});
        this->setTitle("Bismuth - FPS");

        m_info = CCLabelBMFont::create("", "bigFont.fnt");
        m_info->setScale(.6f);
        m_mainLayer->addChildAtPosition(m_info, Anchor::Center, {0.f, 20.f});

        int caps[] = {60, 90, 120, 144, 240};
        float x = -112.f;
        for (int c : caps) {
            auto spr = ButtonSprite::create(fmt::format("{}", c).c_str());
            spr->setScale(.7f);
            auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, c](CCMenuItemSpriteExtra*) {
                Mod::get()->setSettingValue<int64_t>("fps-cap", c);
                applyFps(c);
                this->refresh();
            });
            m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {x, -30.f});
            x += 56.f;
        }

        this->refresh();
        return true;
    }

public:
    static BismuthPopup* create() {
        auto ret = new BismuthPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(BismuthMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto bottom = this->getChildByID("bottom-menu");
        if (!bottom) return true;

        auto label = CCLabelBMFont::create("FPS", "bigFont.fnt");
        auto spr = CircleButtonSprite::create(label, CircleBaseColor::Gray, CircleBaseSize::Medium);
        spr->setColor({255, 140, 0});

        auto btn = CCMenuItemExt::createSpriteExtra(spr, [](CCMenuItemSpriteExtra*) {
            BismuthPopup::create()->show();
        });
        bottom->addChild(btn);
        bottom->updateLayout();
        return true;
    }
};

$on_mod(Loaded) {
    applyFps(Mod::get()->getSettingValue<int64_t>("fps-cap"));
}