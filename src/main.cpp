#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

class ModMenuPopup : public Popup {
protected:
    bool init() override {
        if (!Popup::init(320.f, 240.f))
            return false;

        this->setTitle("Lunar Menu");

        auto menu = CCMenu::create();
        menu->setPosition({160.f, 120.f});
        m_mainLayer->addChild(menu);

        auto mkToggle = [&](const char* label, const char* key, SEL_MenuHandler sel, float y) {
            bool on = Mod::get()->getSavedValue<bool>(key, false);
            auto text = std::string(label) + (on ? ": ON" : ": OFF");
            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(text.c_str(), "bigFont.fnt", "GJ_button_01.png", 0.6f),
                this,
                sel
            );
            btn->setPosition({0.f, y});
            btn->setID(std::string("toggle-") + key);
            menu->addChild(btn);
        };

        mkToggle("Noclip",    "noclip",    menu_selector(ModMenuPopup::onToggleNoclip),  40.f);
        mkToggle("Speedhack", "speedhack", menu_selector(ModMenuPopup::onToggleSpeed),  -20.f);

        return true;
    }

    void flipButton(CCMenuItemSpriteExtra* btn, const char* label, bool nowOn) {
        auto spr = static_cast<ButtonSprite*>(btn->getNormalImage());
        spr->setString((std::string(label) + (nowOn ? ": ON" : ": OFF")).c_str());
    }

    void onToggleNoclip(CCObject* sender) {
        bool cur = Mod::get()->getSavedValue<bool>("noclip", false);
        Mod::get()->setSavedValue("noclip", !cur);
        flipButton(static_cast<CCMenuItemSpriteExtra*>(sender), "Noclip", !cur);
    }

    void onToggleSpeed(CCObject* sender) {
        bool cur = Mod::get()->getSavedValue<bool>("speedhack", false);
        Mod::get()->setSavedValue("speedhack", !cur);
        flipButton(static_cast<CCMenuItemSpriteExtra*>(sender), "Speedhack", !cur);
    }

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
        if (!MenuLayer::init())
            return false;

        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("LM", "bigFont.fnt", "GJ_button_02.png", 0.5f),
            this,
            menu_selector(LunarMenuLayer::onOpenMenu)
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

    void onOpenMenu(CCObject*) {
        ModMenuPopup::create()->show();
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
