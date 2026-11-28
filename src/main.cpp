#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

static CCMenuItemSpriteExtra* makeToggleBtn(const char* label, const char* key, CCObject* target, SEL_MenuHandler sel) {
    bool on = Mod::get()->getSavedValue<bool>(key, false);
    auto text = std::string(label) + (on ? ": ON" : ": OFF");
    return CCMenuItemSpriteExtra::create(
        ButtonSprite::create(text.c_str(), "bigFont.fnt", "GJ_button_01.png", 0.6f),
        target, sel
    );
}

static void flipToggle(CCObject* sender, const char* label, const char* key) {
    bool now = !Mod::get()->getSavedValue<bool>(key, false);
    Mod::get()->setSavedValue(key, now);
    auto btn = static_cast<CCMenuItemSpriteExtra*>(sender);
    auto spr = static_cast<ButtonSprite*>(btn->getNormalImage());
    spr->setString((std::string(label) + (now ? ": ON" : ": OFF")).c_str());
}

class ModMenuPopup : public Popup {
protected:
    bool init() override {
        if (!Popup::init(320.f, 240.f)) return false;
        this->setTitle("Lunar Menu");

        auto menu = CCMenu::create();
        menu->setPosition({160.f, 120.f});
        m_mainLayer->addChild(menu);

        auto n = makeToggleBtn("Noclip", "noclip", this, menu_selector(ModMenuPopup::onNoclip));
        n->setPosition({0.f, 40.f});
        menu->addChild(n);

        auto s = makeToggleBtn("Speedhack", "speedhack", this, menu_selector(ModMenuPopup::onSpeed));
        s->setPosition({0.f, -20.f});
        menu->addChild(s);
        return true;
    }
    void onNoclip(CCObject* sender) { flipToggle(sender, "Noclip", "noclip"); }
    void onSpeed(CCObject* sender) { flipToggle(sender, "Speedhack", "speedhack"); }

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
        constexpr float W = 150.f, H = 110.f;

        auto panel = CCNode::create();
        panel->setPosition({-W, win.height / 2});

        auto bg = CCScale9Sprite::create("square02_001.png");
        bg->setContentSize({W, H});
        bg->setOpacity(190);
        bg->setPosition({W / 2, 0.f});
        panel->addChild(bg);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        panel->addChild(menu);

        auto n = makeToggleBtn("Noclip", "noclip", this, menu_selector(LunarPause::onNoclip));
        n->setPosition({W / 2, 25.f});
        menu->addChild(n);

        auto s = makeToggleBtn("Speedhack", "speedhack", this, menu_selector(LunarPause::onSpeed));
        s->setPosition({W / 2, -25.f});
        menu->addChild(s);

        auto tab = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(">", "bigFont.fnt", "GJ_button_02.png", 0.5f),
            this, menu_selector(LunarPause::onTab)
        );
        tab->setPosition({W + 16.f, 0.f});
        menu->addChild(tab);

        m_fields->panel = panel;
        m_fields->tab = tab;
        this->addChild(panel, 100);
    }

    void onNoclip(CCObject* sender) { flipToggle(sender, "Noclip", "noclip"); }
    void onSpeed(CCObject* sender) { flipToggle(sender, "Speedhack", "speedhack"); }

    void onTab(CCObject*) {
        m_fields->open = !m_fields->open;
        float x = m_fields->open ? 10.f : -150.f;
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
    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (Mod::get()->getSavedValue<bool>("noclip", false)) return;
        PlayLayer::destroyPlayer(player, obj);
    }
};

class $modify(LunarScheduler, CCScheduler) {
    void update(float dt) {
        float s = Mod::get()->getSavedValue<bool>("speedhack", false) ? 0.5f : 1.f;
        CCScheduler::update(dt * s);
    }
};
