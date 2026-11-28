#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

constexpr float PW = 170.f;
constexpr float SPEEDHACK_MULT = 1.25f;

static CCMenuItemToggler* makeGDToggle(const char* key, CCObject* target, SEL_MenuHandler sel) {
    bool on = Mod::get()->getSavedValue<bool>(key, false);

    auto offSpr = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
    auto onSpr = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");

    auto toggler = CCMenuItemToggler::create(offSpr, onSpr, target, sel);
    toggler->toggle(on);
    toggler->setScale(0.75f);
    return toggler;
}

static void syncAllToggles(const char* key, bool state) {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) return;

    std::function<void(CCNode*)> walk = [&](CCNode* node) {
        if (!node) return;
        if (auto toggler = typeinfo_cast<CCMenuItemToggler*>(node)) {
            if (toggler->getUserObject("toggle-key")) {
                auto strObj = static_cast<CCString*>(toggler->getUserObject("toggle-key"));
                if (strObj && strObj->getCString() == std::string(key)) {
                    toggler->toggle(state);
                }
            }
        }
        auto children = node->getChildren();
        if (!children) return;
        for (unsigned int i = 0; i < children->count(); ++i) {
            walk(static_cast<CCNode*>(children->objectAtIndex(i)));
        }
    };

    walk(scene);
}

static void handleGDToggle(CCObject* sender, const char* key) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    // O CCMenuItemToggler alterna o seu estado visual antes de disparar o callback
    bool now = !toggler->isToggled();
    Mod::get()->setSavedValue(key, now);
    syncAllToggles(key, now);
}

static void addGDRow(
    CCMenu* menu,
    const char* label,
    const char* key,
    CCObject* target,
    SEL_MenuHandler sel,
    float labelX,
    float toggleX,
    float y
) {
    auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
    lbl->setScale(0.45f);
    lbl->setAnchorPoint({0.f, 0.5f});
    lbl->setPosition({labelX, y});
    menu->addChild(lbl);

    auto toggler = makeGDToggle(key, target, sel);
    toggler->setUserObject("toggle-key", CCString::create(key));
    toggler->setPosition({toggleX, y});
    menu->addChild(toggler);
}

class ModMenuPopup : public Popup {
protected:
    bool init() override {
        if (!Popup::init(320.f, 240.f)) return false;
        this->setTitle("Lunar Menu");

        auto menu = CCMenu::create();
        menu->setPosition({160.f, 120.f});
        m_mainLayer->addChild(menu);

        addGDRow(menu, "Noclip", "noclip",
            this, menu_selector(ModMenuPopup::onNoclip),
            -110.f, 90.f, 45.f);
        addGDRow(menu, "Speedhack", "speedhack",
            this, menu_selector(ModMenuPopup::onSpeed),
            -110.f, 90.f, 5.f);
        addGDRow(menu, "Hitboxes", "hitboxes",
            this, menu_selector(ModMenuPopup::onHitbox),
            -110.f, 90.f, -35.f);

        return true;
    }

    void onNoclip(CCObject* s) { handleGDToggle(s, "noclip"); }
    void onSpeed(CCObject* s) { handleGDToggle(s, "speedhack"); }
    void onHitbox(CCObject* s) { handleGDToggle(s, "hitboxes"); }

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

        // Painel que desliza para abrir e fechar
        auto panel = CCNode::create();
        panel->setPosition({-PW, win.height / 2.f});

        auto bg = CCScale9Sprite::create("square02_001.png");
        bg->setContentSize({PW, H});
        bg->setOpacity(190);
        bg->setPosition({PW / 2.f, 0.f});
        panel->addChild(bg);

        auto panelMenu = CCMenu::create();
        panelMenu->setContentSize({PW, H});
        panelMenu->setAnchorPoint({0.5f, 0.5f});
        panelMenu->setPosition({PW / 2.f, 0.f});
        panel->addChild(panelMenu);

        addGDRow(panelMenu, "Noclip", "noclip",
            this, menu_selector(LunarPause::onNoclip),
            12.f, PW - 34.f, H / 2.f + 40.f);
        addGDRow(panelMenu, "Speedhack", "speedhack",
            this, menu_selector(LunarPause::onSpeed),
            12.f, PW - 34.f, H / 2.f);
        addGDRow(panelMenu, "Hitboxes", "hitboxes",
            this, menu_selector(LunarPause::onHitbox),
            12.f, PW - 34.f, H / 2.f - 40.f);

        // Único botão para abrir/fechar o panel
        auto tab = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(">", "bigFont.fnt", "GJ_button_02.png", 0.5f),
            this, menu_selector(LunarPause::onTogglePanel)
        );
        tab->setPosition({PW + 16.f, H / 2.f});
        panelMenu->addChild(tab);

        m_fields->panel = panel;
        m_fields->tab = tab;
        this->addChild(panel, 100);
    }

    void onNoclip(CCObject* s) { handleGDToggle(s, "noclip"); }
    void onSpeed(CCObject* s) { handleGDToggle(s, "speedhack"); }
    void onHitbox(CCObject* s) { handleGDToggle(s, "hitboxes"); }

    void onTogglePanel(CCObject*) {
        m_fields->open = !m_fields->open;
        float targetX = m_fields->open ? 10.f : -PW;
        float y = m_fields->panel->getPositionY();

        m_fields->panel->stopAllActions();
        m_fields->panel->runAction(
            CCEaseExponentialOut::create(CCMoveTo::create(0.3f, ccp(targetX, y)))
        );

        if (auto spr = static_cast<ButtonSprite*>(m_fields->tab->getNormalImage())) {
            spr->setString(m_fields->open ? "<" : ">");
        }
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
            if (m_debugDrawNode) {
                m_debugDrawNode->clear();
                m_debugDrawNode->setVisible(false);
            }
        }
        m_fields->wasOn = on;
    }
};

class $modify(LunarScheduler, CCScheduler) {
    void update(float dt) {
        bool speedOn = Mod::get()->getSavedValue<bool>("speedhack", false);
        float mult = speedOn ? SPEEDHACK_MULT : 1.f;
        CCScheduler::update(dt * mult);
    }
};
