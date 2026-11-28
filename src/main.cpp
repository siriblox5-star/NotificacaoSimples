#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

constexpr float PW = 170.f;

static ccColor3B switchColor(bool on) {
    return on ? ccc3(80, 220, 80) : ccc3(110, 110, 110);
}

static CCMenuItemSpriteExtra* makeSwitch(const char* key, CCObject* target, SEL_MenuHandler sel) {
    bool on = Mod::get()->getSavedValue<bool>(key, false);
    auto node = CCNode::create();
    node->setContentSize({46.f, 22.f});
    node->setAnchorPoint({0.5f, 0.5f});

    auto track = CCScale9Sprite::create("square02_001.png");
    track->setContentSize({46.f, 22.f});
    track->setPosition({23.f, 11.f});
    track->setColor(switchColor(on));
    track->setTag(1);
    node->addChild(track);

    auto knob = CCScale9Sprite::create("square02_001.png");
    knob->setContentSize({18.f, 18.f});
    knob->setPosition({on ? 35.f : 11.f, 11.f});
    knob->setTag(2);
    node->addChild(knob);

    return CCMenuItemSpriteExtra::create(node, target, sel);
}

static void flipSwitch(CCObject* sender, const char* key) {
    bool now = !Mod::get()->getSavedValue<bool>(key, false);
    Mod::get()->setSavedValue(key, now);
    auto btn = static_cast<CCMenuItemSpriteExtra*>(sender);
    auto node = btn->getNormalImage();
    if (auto track = static_cast<CCScale9Sprite*>(node->getChildByTag(1))) {
        track->setColor(switchColor(now));
    }
    if (auto knob = node->getChildByTag(2)) {
        knob->stopAllActions();
        knob->runAction(CCEaseExponentialOut::create(
            CCMoveTo::create(0.15f, ccp(now ? 35.f : 11.f, 11.f))
        ));
    }
}

static void addRow(CCMenu* menu, const char* label, CCMenuItemSpriteExtra* sw, float labelX, float swX, float y) {
    auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
    lbl->setScale(0.45f);
    lbl->setAnchorPoint({0.f, 0.5f});
    lbl->setPosition({labelX, y});
    menu->addChild(lbl);
    sw->setPosition({swX, y});
    menu->addChild(sw);
}

class ModMenuPopup : public Popup {
protected:
    bool init() override {
        if (!Popup::init(320.f, 240.f)) return false;
        this->setTitle("Lunar Menu");

        auto menu = CCMenu::create();
        menu->setPosition({160.f, 120.f});
        m_mainLayer->addChild(menu);

        addRow(menu, "Noclip",
            makeSwitch("noclip", this, menu_selector(ModMenuPopup::onNoclip)),
            -110.f, 85.f, 45.f);
        addRow(menu, "Speedhack",
            makeSwitch("speedhack", this, menu_selector(ModMenuPopup::onSpeed)),
            -110.f, 85.f, 5.f);
        addRow(menu, "Hitboxes",
            makeSwitch("hitboxes", this, menu_selector(ModMenuPopup::onHitbox)),
            -110.f, 85.f, -35.f);
        return true;
    }
    void onNoclip(CCObject* s) { flipSwitch(s, "noclip"); }
    void onSpeed(CCObject* s) { flipSwitch(s, "speedhack"); }
    void onHitbox(CCObject* s) { flipSwitch(s, "hitboxes"); }

public:
    static ModMenuPopup* create() {
        auto ret = new ModMenuPopup();
        if (ret->init()) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
};

class $modify(LunarMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("LM", "bigFont.fnt", "GJ_button_02.png", 0.5f),
            this, menu_selector(LunarMenuLayer::onOpenMenu)
        );
        btn->setID("lunar-menu-btn"_spr);

        if (auto bottomMenu = this->getChildByID("bottom-menu")) {
            bottomMenu->addChild(btn);
            bottomMenu->updateLayout();
        } else {
            auto menu = CCMenu::create();
            menu->setPosition({30.f, 30.f});
            menu->addChild(btn);
            this->addChild(menu);
        }
        return true;
    }
    void onOpenMenu(CCObject*) { ModMenuPopup::create()->show(); }
};

class $modify(LunarPause, PauseLayer) {
    struct Fields {
        CCNode* panel = nullptr;
        CCMenuItemSpriteExtra* tab = nullptr;
        bool open = false;
    };

    void customSetup() {
        PauseLayer::customSetup();
        auto win = CCDirector::get()->getWinSize();
        constexpr float H = 140.f;

        auto panel = CCNode::create();
        panel->setPosition({-PW, win.height / 2});

        auto bg = CCScale9Sprite::create("square02_001.png");
        bg->setContentSize({PW, H});
        bg->setOpacity(190);
        bg->setPosition({PW / 2, 0.f});
        panel->addChild(bg);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        panel->addChild(menu);

        addRow(menu, "Noclip",
            makeSwitch("noclip", this, menu_selector(LunarPause::onNoclip)),
            12.f, PW - 36.f, 40.f);
        addRow(menu, "Speedhack",
            makeSwitch("speedhack", this, menu_selector(LunarPause::onSpeed)),
            12.f, PW - 36.f, 0.f);
        addRow(menu, "Hitboxes",
            makeSwitch("hitboxes", this, menu_selector(LunarPause::onHitbox)),
            12.f, PW - 36.f, -40.f);

        auto tab = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(">", "bigFont.fnt", "GJ_button_02.png", 0.5f),
            this, menu_selector(LunarPause::onTab)
        );
        tab->setPosition({PW + 16.f, 0.f});
        menu->addChild(tab);

        m_fields->panel = panel;
        m_fields->tab = tab;
        this->addChild(panel, 100);
    }

    void onNoclip(CCObject* s) { flipSwitch(s, "noclip"); }
    void onSpeed(CCObject* s) { flipSwitch(s, "speedhack"); }
    void onHitbox(CCObject* s) { flipSwitch(s, "hitboxes"); }

    void onTab(CCObject*) {
        m_fields->open = !m_fields->open;
        float x = m_fields->open ? 10.f : -PW;
        float y = m_fields->panel->getPositionY();
        m_fields->panel->stopAllActions();
        m_fields->panel->runAction(
            CCEaseExponentialOut::create(CCMoveTo::create(0.3f, ccp(x, y)))
        );
        auto spr = static_cast<ButtonSprite*>(m_fields->tab->getNormalImage());
        spr->setString(m_fields->open ? "<" : ">");
    }
};

class $modify(LunarPlayLayer, PlayLayer) {
    struct Fields {
        bool wasOn = false;
    };

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (Mod::get()->getSavedValue<bool>("noclip", false)) return;
        PlayLayer::destroyPlayer(player, obj);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        bool on = Mod::get()->getSavedValue<bool>("hitboxes", false);
        if (on) {
            m_isDebugDrawEnabled = true;
            if (m_debugDrawNode) m_debugDrawNode->setVisible(true);
            this->updateDebugDraw();
        } else if (m_fields->wasOn) {
            m_isDebugDrawEnabled = false;
            if (m_debugDrawNode) m_debugDrawNode->setVisible(false);
        }
        m_fields->wasOn = on;
    }
};

class $modify(LunarScheduler, CCScheduler) {
    void update(float dt) {
        float s = Mod::get()->getSavedValue<bool>("speedhack", false) ? 0.5f : 1.f;
        CCScheduler::update(dt * s);
    }
};
