
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(LunarMenuLayer, MenuLayer) {

    bool init() {
        if (!MenuLayer::init())
            return false;

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});

        auto label = CCLabelBMFont::create(
            "LUNAR", "bigFont.fnt"
        );
        label->setScale(0.55f);

        auto button = CCMenuItemSpriteExtra::create(
            label,
            this,
            menu_selector(LunarMenuLayer::openLunar)
        );

        button->setPosition({48, 45});
        menu->addChild(button);

        this->addChild(menu, 100);

        return true;
    }

    void openLunar(CCObject*) {
        auto alert = FLAlertLayer::create(
            "Lunar Mod Menu",
            "Configure your mod below.",
            "Close"
        );

        if (!alert)
            return;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto menu = CCMenu::create();
        menu->setPosition({
            winSize.width / 2,
            winSize.height / 2
        });

        addToggle(menu, "Show FPS", 1, 35);
        addToggle(menu, "Auto Retry", 2, -10);
        addToggle(menu, "Mod Enabled", 3, -55);

        alert->addChild(menu, 100);
        alert->show();
    }

    void addToggle(CCMenu* menu, const char* name, int tag, float y) {
        auto label = CCLabelBMFont::create(
            name, "bigFont.fnt"
        );

        label->setScale(0.45f);
        label->setAnchorPoint({0, 0.5f});
        label->setPosition({-105, y});
        menu->addChild(label);

        auto toggle = CCMenuItemToggler::createWithStandardSprites(
            this,
            menu_selector(LunarMenuLayer::onLunarToggle),
            0.8f
        );

        toggle->setTag(tag);
        toggle->setPosition({105, y});

        bool enabled = false;

        switch (tag) {
            case 1:
                enabled = Mod::get()->getSettingValue<bool>("show-fps");
                break;

            case 2:
                enabled = Mod::get()->getSettingValue<bool>("auto-retry");
                break;

            case 3:
                enabled = Mod::get()->getSettingValue<bool>("mod-enabled");
                break;
        }

        toggle->toggle(enabled);
        menu->addChild(toggle);
    }

    void onLunarToggle(CCObject* sender) {
        auto toggle = static_cast<CCMenuItemToggler*>(sender);
        bool enabled = toggle->isToggled();

        switch (toggle->getTag()) {
            case 1:
                Mod::get()->setSettingValue("show-fps", enabled);
                break;

            case 2:
                Mod::get()->setSettingValue("auto-retry", enabled);
                break;

            case 3:
                Mod::get()->setSettingValue("mod-enabled", enabled);
                break;
        }
    }
};
