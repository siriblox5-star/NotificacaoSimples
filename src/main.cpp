
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

class LunarPopup : public Popup<> {
protected:
    bool setup() override {
        this->setTitle("Lunar Mod Menu");

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu);

        auto title = CCLabelBMFont::create(
            "LUNAR MENU", "bigFont.fnt"
        );
        title->setPosition({150, 160});
        title->setScale(0.65f);
        this->addChild(title);

        addToggle(menu, "Show FPS", 1, 110);
        addToggle(menu, "Auto Retry", 2, 65);
        addToggle(menu, "Mod Enabled", 3, 20);

        return true;
    }

    void addToggle(CCMenu* menu, const char* name, int tag, float y) {
        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(0.45f);
        label->setAnchorPoint({0, 0.5f});
        label->setPosition({65, y});
        this->addChild(label);

        auto toggle = CCMenuItemToggler::createWithStandardSprites(
            this,
            menu_selector(LunarPopup::onToggle),
            0.8f
        );

        toggle->setTag(tag);
        toggle->setPosition({230, y});

        bool enabled = false;

        if (tag == 1)
            enabled = Mod::get()->getSettingValue<bool>("show-fps");
        else if (tag == 2)
            enabled = Mod::get()->getSettingValue<bool>("auto-retry");
        else if (tag == 3)
            enabled = Mod::get()->getSettingValue<bool>("mod-enabled");

        toggle->toggle(enabled);
        menu->addChild(toggle);
    }

    void onToggle(CCObject* sender) {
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

public:
    static LunarPopup* create() {
        auto ret = new LunarPopup();

        if (ret->init(300.f, 200.f)) {
            ret->autorelease();
            return ret;
        }

        delete ret;
        return nullptr;
    }
};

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
        LunarPopup::create()->show();
    }
};
