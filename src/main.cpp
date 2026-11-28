#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/ui/Popup.hpp>
#include <functional>
#include <string>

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
            if (auto strObj = typeinfo_cast<CCString*>(toggler->getUserObject("toggle-key"))) {
                if (strObj->getCString() == std::string(key)) {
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

static void addTabHint(CCNode* parent, const char* title, const char* subtitle, float x, float y) {
    auto tLbl = CCLabelBMFont::create(title, "bigFont.fnt");
    tLbl->setScale(0.52f);
    tLbl->setAnchorPoint({0.f, 0.5f});
    tLbl->setPosition({x, y + 18.f});
    parent->addChild(tLbl);

    auto sLbl = CCLabelBMFont::create(subtitle, "chatFont.fnt");
    sLbl->setScale(0.75f);
    sLbl->setAnchorPoint({0.f, 0.5f});
    sLbl->setPosition({x, y - 10.f});
    parent->addChild(sLbl);
}

class ModMenuPopup : public Popup {
protected:
    static constexpr int TAB_COUNT = 3;

    const char* m_tabNames[TAB_COUNT] = {
        "LEVEL",
        "UNIVERSAL",
        "BOT"
    };

    CCNode* m_pages[TAB_COUNT] = { nullptr };
    CCScale9Sprite* m_tabBgs[TAB_COUNT] = { nullptr };
    CCScale9Sprite* m_tabBorders[TAB_COUNT] = { nullptr };
    int m_selectedTab = 0;

    bool init() override {
        if (!Popup::init(380.f, 220.f)) return false;
        this->setTitle("Lunar Menu");

        constexpr float SIDE_W = 116.f;
        constexpr float LIST_H = 156.f;
        constexpr float ROW_H = 44.f;
        constexpr float SIDE_X = 14.f;
        constexpr float SIDE_Y = 20.f;

        auto sideBg = CCScale9Sprite::create("square02_001.png");
        sideBg->setContentSize({SIDE_W, LIST_H});
        sideBg->setOpacity(255);
        sideBg->setAnchorPoint({0.f, 0.f});
        sideBg->setPosition({SIDE_X, SIDE_Y});
        m_mainLayer->addChild(sideBg);

        auto contentBg = CCScale9Sprite::create("square02_001.png");
        contentBg->setContentSize({224.f, LIST_H});
        contentBg->setOpacity(255);
        contentBg->setAnchorPoint({0.f, 0.f});
        contentBg->setPosition({138.f, SIDE_Y});
        m_mainLayer->addChild(contentBg);

        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(tabMenu, 5);

        for (int i = 0; i < TAB_COUNT; ++i) {
            float rowY = SIDE_Y + LIST_H - (i + 0.5f) * ROW_H - 12.f;
            float rowCenterX = SIDE_X + SIDE_W / 2.f;

            auto rowBg = CCScale9Sprite::create("square02_001.png");
            rowBg->setContentSize({SIDE_W - 8.f, 34.f});
            rowBg->setPosition({rowCenterX, rowY});
            m_mainLayer->addChild(rowBg, 2);
            m_tabBgs[i] = rowBg;

            auto rowBorder = CCScale9Sprite::create("square02_001.png");
            rowBorder->setContentSize({SIDE_W - 4.f, 38.f});
            rowBorder->setColor({255, 255, 255});
            rowBorder->setPosition({rowCenterX, rowY});
            m_mainLayer->addChild(rowBorder, 1);
            m_tabBorders[i] = rowBorder;

            auto hitLayer = CCNode::create();
            hitLayer->setContentSize({SIDE_W - 8.f, 34.f});

            auto btn = CCMenuItemSpriteExtra::create(
                hitLayer,
                this,
                menu_selector(ModMenuPopup::onSelectTab)
            );
            btn->setTag(i);
            btn->setPosition({rowCenterX, rowY});
            tabMenu->addChild(btn);

            auto lbl = CCLabelBMFont::create(m_tabNames[i], "bigFont.fnt");
            lbl->setScale(0.38f);
            lbl->setAnchorPoint({0.f, 0.5f});
            lbl->setPosition({SIDE_X + 18.f, rowY});
            m_mainLayer->addChild(lbl, 4);

            auto page = CCNode::create();
            page->setPosition({146.f, SIDE_Y + LIST_H / 2.f});
            m_mainLayer->addChild(page, 3);
            m_pages[i] = page;
        }

        auto levelMenu = CCMenu::create();
        levelMenu->setPosition({104.f, 0.f});
        m_pages[0]->addChild(levelMenu);

        addGDRow(levelMenu, "Noclip", "noclip",
            this, menu_selector(ModMenuPopup::onNoclip),
            -96.f, 84.f, 40.f);
        addGDRow(levelMenu, "Speedhack", "speedhack",
            this, menu_selector(ModMenuPopup::onSpeed),
            -96.f, 84.f, 0.f);
        addGDRow(levelMenu, "Hitboxes", "hitboxes",
            this, menu_selector(ModMenuPopup::onHitbox),
            -96.f, 84.f, -40.f);

        addTabHint(m_pages[1], "UNIVERSAL", "Opcoes gerais do jogo.", 8.f, 6.f);
        addTabHint(m_pages[2], "BOT", "Opcoes de bot e automacao.", 8.f, 6.f);

        setActiveTab(0);
        return true;
    }

    void setActiveTab(int idx) {
        if (idx < 0 || idx >= TAB_COUNT) return;
        m_selectedTab = idx;

        for (int i = 0; i < TAB_COUNT; ++i) {
            bool active = (i == idx);
            if (m_pages[i]) m_pages[i]->setVisible(active);
            if (m_tabBgs[i]) {
                m_tabBgs[i]->setColor({255, 255, 255});
                m_tabBgs[i]->setOpacity(active ? 255 : 140);
            }
            if (m_tabBorders[i]) {
                m_tabBorders[i]->setVisible(active);
                m_tabBorders[i]->setOpacity(active ? 240 : 0);
            }
        }
    }

    void onSelectTab(CCObject* sender) {
        if (!sender) return;
        setActiveTab(sender->getTag());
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

        auto panel = CCNode::create();
        panel->setPosition({-PW, win.height / 2.f});

        auto bg = CCScale9Sprite::create("square02_001.png");
        bg->setContentSize({PW, H});
        bg->setOpacity(255);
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
