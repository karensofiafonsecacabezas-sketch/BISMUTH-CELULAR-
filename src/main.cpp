#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;

static float g_speed = 1.f;
static bool g_showFps = false;
static CCLabelBMFont* g_fpsLabel = nullptr;
static float g_acc = 0.f;
static int g_frames = 0;

static void applyFps(int64_t fps) {
    if (fps < 30) fps = 30;
    CCDirector::get()->setAnimationInterval(1.0 / static_cast<double>(fps));
}

static void refreshFpsLabel(float fps) {
    if (!g_showFps) {
        if (g_fpsLabel) g_fpsLabel->setVisible(false);
        return;
    }
    if (!g_fpsLabel) {
        g_fpsLabel = CCLabelBMFont::create("", "bigFont.fnt");
        g_fpsLabel->retain();
        g_fpsLabel->setScale(.4f);
        g_fpsLabel->setAnchorPoint({0.f, 1.f});
        g_fpsLabel->setColor({255, 140, 0});
        auto win = CCDirector::get()->getWinSize();
        g_fpsLabel->setPosition({8.f, win.height - 6.f});
    }
    auto scene = CCDirector::get()->getRunningScene();
    if (scene && g_fpsLabel->getParent() != scene) {
        g_fpsLabel->removeFromParentAndCleanup(false);
        scene->addChild(g_fpsLabel, 10000);
    }
    g_fpsLabel->setVisible(true);
    g_fpsLabel->setString(fmt::format("{} FPS", static_cast<int>(fps + .5f)).c_str());
}

class $modify(BismuthScheduler, CCScheduler) {
    void update(float dt) {
        g_acc += dt;
        g_frames++;
        if (g_acc >= 0.5f) {
            refreshFpsLabel(static_cast<float>(g_frames) / g_acc);
            g_acc = 0.f;
            g_frames = 0;
        }
        CCScheduler::update(dt * g_speed);
    }
};

class BismuthPopup : public Popup {
protected:
    CCLabelBMFont* m_info = nullptr;

    void refresh() {
        auto fps = Mod::get()->getSettingValue<int64_t>("fps-cap");
        m_info->setString(fmt::format("Limite: {} FPS   Velocidad: {:.2f}x", fps, g_speed).c_str());
    }

    void addLabel(char const* text, float x, float y) {
        auto l = CCLabelBMFont::create(text, "bigFont.fnt");
        l->setScale(.45f);
        m_mainLayer->addChildAtPosition(l, Anchor::Center, {x, y});
    }

    bool init() {
        if (!Popup::init(340.f, 230.f, "square02b_001.png")) return false;
        m_bgSprite->setColor({255, 140, 0});
        this->setTitle("Bismuth");

        this->addLabel("Limite de FPS", 0.f, 72.f);
        int caps[] = {30, 60, 90, 120};
        float x = -90.f;
        for (int c : caps) {
            auto spr = ButtonSprite::create(fmt::format("{}", c).c_str());
            spr->setScale(.7f);
            auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, c](CCMenuItemSpriteExtra*) {
                Mod::get()->setSettingValue<int64_t>("fps-cap", c);
                applyFps(c);
                this->refresh();
            });
            m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {x, 50.f});
            x += 60.f;
        }

        this->addLabel("Velocidad del juego", 0.f, 22.f);
        int speeds[] = {50, 75, 100, 125, 150};
        x = -100.f;
        for (int s : speeds) {
            auto spr = ButtonSprite::create(fmt::format("{}%", s).c_str());
            spr->setScale(.6f);
            auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, s](CCMenuItemSpriteExtra*) {
                g_speed = static_cast<float>(s) / 100.f;
                Mod::get()->setSavedValue<int>("speed100", s);
                this->refresh();
            });
            m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {x, 0.f});
            x += 50.f;
        }

        auto on = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
        auto off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        auto tog = CCMenuItemExt::createToggler(on, off, [](CCMenuItemToggler* t) {
            g_showFps = !t->isToggled();
            Mod::get()->setSavedValue<bool>("show-fps", g_showFps);
        });
        tog->toggle(g_showFps);
        tog->setScale(.7f);
        m_buttonMenu->addChildAtPosition(tog, Anchor::Center, {-100.f, -35.f});
        this->addLabel("Contador de FPS real", 30.f, -35.f);

        m_info = CCLabelBMFont::create("", "bigFont.fnt");
        m_info->setScale(.4f);
        m_mainLayer->addChildAtPosition(m_info, Anchor::Center, {0.f, -80.f});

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
    auto m = Mod::get();
    g_speed = static_cast<float>(m->getSavedValue<int>("speed100", 100)) / 100.f;
    g_showFps = m->getSavedValue<bool>("show-fps", false);
    applyFps(m->getSettingValue<int64_t>("fps-cap"));
}