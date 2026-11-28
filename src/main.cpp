#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

constexpr float SPEEDHACK_MULT = 1.25f;

static bool isOn(const char* key) {
    return Mod::get()->getSavedValue<bool>(key, false);
}

static void updateHitboxes(PlayLayer* pl, bool on) {
    pl->m_isDebugDrawEnabled = on;
    if (pl->m_debugDrawNode) {
        pl->m_debugDrawNode->setVisible(on);
        if (!on) pl->m_debugDrawNode->clear();
    }
    if (on) pl->updateDebugDraw();
}

class ModMenuPopup : public Popup {
protected:
    CCNode* m_pages[3] = {};
    CCScale9Sprite* m_tabs[3] = {};

    bool init() override {
        if (!Popup::init(380.f, 220.f)) return false;
        this->setTitle("Lunar Menu");

        auto content = CCScale9Sprite::create("square02_001.png");
        content->setContentSize({224.f, 156.f});
        content->setOpacity(175);
        content->setPosition({250.f, 98.f});
        m_mainLayer->addChild(content, 1);

        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(tabMenu, 3);

        const char* names[3] = {"LEVEL", "UNIVERSAL", "BOT"};

        for (int i = 0; i < 3; i++) {
            float y = 142.f - i * 44.f;

            auto bg = CCScale9Sprite::create("square02b_001.png");
            bg->setContentSize({112.f, 36.f});
            bg->setPosition({72.f, y});
            m_mainLayer->addChild(bg, 2);
            m_tabs[i] = bg;

            auto area = CCNode::create();
            area->setContentSize({112.f, 36.f});
            auto btn = CCMenuItemSpriteExtra::create(
                area, this, menu_selector(ModMenuPopup::onTab));
            btn->setTag(i);
            btn->setPosition({72.f, y});
            tabMenu->addChild(btn);

            auto lbl = CCLabelBMFont::create(names[i], "bigFont.fnt");
            lbl->setScale(0.38f);
            lbl->setColor({0, 0, 0});
            lbl->setPosition({72.f, y});
            m_mainLayer->addChild(lbl, 4);

            m_pages[i] = CCNode::create();
            m_mainLayer->addChild(m_pages[i], 4);
        }

        auto menu = CCMenu::create();
        menu->setPosition({250.f, 98.f});
        m_pages[0]->addChild(menu);

        addRow(menu, "Noclip", "noclip", 40.f,
            menu_selector(ModMenuPopup::onNoclip));
        addRow(menu, "Speedhack", "speedhack", 0.f,
            menu_selector(ModMenuPopup::onSpeed));
        addRow(menu, "Hitboxes", "hitboxes", -40.f,
            menu_selector(ModMenuPopup::onHitbox));

        addHint(m_pages[1], "Opcoes gerais do jogo.");
        addHint(m_pages[2], "Opcoes de bot e automacao.");

        showTab(0);
        return true;
    }

    void addRow(CCMenu* menu, const char* text, const char* key,
                float y, SEL_MenuHandler sel) {
        auto lbl = CCLabelBMFont::create(text, "bigFont.fnt");
        lbl->setScale(0.45f);
        lbl->setAnchorPoint({0.f, 0.5f});
        lbl->setPosition({-96.f, y});
        menu->addChild(lbl);

        auto toggle = CCMenuItemToggler::create(
            CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png"),
            CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png"),
            this, sel);
        toggle->toggle(isOn(key));
        toggle->setScale(0.75f);
        toggle->setPosition({84.f, y});
        menu->addChild(toggle);
    }

    void addHint(CCNode* page, const char* text) {
        auto lbl = CCLabelBMFont::create(text, "chatFont.fnt");
        lbl->setScale(0.75f);
        lbl->setPosition({250.f, 98.f});
        page->addChild(lbl);
    }

    void showTab(int index) {
        for (int i = 0; i < 3; i++) {
            m_pages[i]->setVisible(i == index);
            m_tabs[i]->setOpacity(i == index ? 255 : 160);
        }
    }

    void onTab(CCObject* sender) {
        showTab(static_cast<CCNode*>(sender)->getTag());
    }

    // O estado visual muda depois do callback
    bool save(CCObject* sender, const char* key) {
        bool on = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
        Mod::get()->setSavedValue<bool>(key, on);
        return on;
    }

    void onNoclip(CCObject* s) { save(s, "noclip"); }
    void onSpeed(CCObject* s) { save(s, "speedhack"); }
    void onHitbox(CCObject* s) {
        bool on = save(s, "hitboxes");
        if (auto pl = PlayLayer::get()) updateHitboxes(pl, on);
    }

public:
    static ModMenuPopup* create() {
        auto ret = new ModMenuPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(LunarMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("LM", "bigFont.fnt", "GJ_button_02.png", 0.5f),
            this, menu_selector(LunarMenuLayer::onOpenMenu));
        btn->setID("lunar-menu-btn"_spr);

        if (auto bottom = this->getChildByID("bottom-menu")) {
            bottom->addChild(btn);
            bottom->updateLayout();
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
    void customSetup() {
        PauseLayer::customSetup();
        auto win = CCDirector::get()->getWinSize();

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 100);

        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("LM", "bigFont.fnt", "GJ_button_02.png", 0.5f),
            this, menu_selector(LunarPause::onOpenMenu));
        btn->setPosition({win.width - 36.f, win.height / 2.f - 28.f});
        menu->addChild(btn);
    }

    void onOpenMenu(CCObject*) { ModMenuPopup::create()->show(); }
};

class $modify(LunarPlayLayer, PlayLayer) {
    struct Fields {
        bool wasOn = false;
    };

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        // O spike do anticheat precisa passar
        if (isOn("noclip") && obj != m_anticheatSpike) return;
        PlayLayer::destroyPlayer(player, obj);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        bool on = isOn("hitboxes");
        if (on || m_fields->wasOn) updateHitboxes(this, on);
        m_fields->wasOn = on;
    }
};

class $modify(LunarScheduler, CCScheduler) {
    void update(float dt) {
        CCScheduler::update(isOn("speedhack") ? dt * SPEEDHACK_MULT : dt);
    }
};
