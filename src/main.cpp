
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <algorithm>

using namespace geode::prelude;

// =====================================================
// LUNAR STATE
// =====================================================

struct LunarState {
    static inline bool menuOpen = false;
    static inline bool noclip = false;
    static inline bool speedEnabled = false;
    static inline bool autoPlay = false;

    static inline float speedValue = 1.0f;
};

// =====================================================
// LUNAR UI
// =====================================================

class LunarUI {
public:

    static CCNode* createMenuNode(
        CCLayer* parent,
        SEL_MenuHandler toggleNoclip,
        SEL_MenuHandler toggleSpeed,
        SEL_MenuHandler toggleAuto,
        SEL_MenuHandler slideSpeed
    ) {
        auto root = CCNode::create();
        if (!root) return nullptr;

        root->setVisible(LunarState::menuOpen);

        // Background
        auto bg = CCScale9Sprite::create("GJ_square01.png");

        if (bg) {
            bg->setContentSize({300.f, 200.f});
            bg->setPosition({0.f, 0.f});
            root->addChild(bg);
        }

        // Title
        auto title = CCLabelBMFont::create(
            "LUNAR",
            "goldFont.fnt"
        );

        if (title) {
            title->setScale(0.7f);
            title->setPosition({0.f, 75.f});
            root->addChild(title);
        }

        // Separator
        auto line = CCSprite::createWithSpriteFrameName(
            "GJ_line_001.png"
        );

        if (line) {
            line->setScaleX(0.8f);
            line->setPosition({0.f, 60.f});
            root->addChild(line);
        }

        // Items menu
        auto items = CCMenu::create();
        if (!items) return root;

        items->setPosition({0.f, 0.f});
        root->addChild(items);

        // Noclip label
        auto noclipLabel = CCLabelBMFont::create(
            "Noclip",
            "bigFont.fnt"
        );

        if (noclipLabel) {
            noclipLabel->setScale(0.5f);
            noclipLabel->setAnchorPoint({0.f, 0.5f});
            noclipLabel->setPosition({-130.f, 30.f});
            root->addChild(noclipLabel);
        }

        // Noclip toggle
        auto noclipToggle =
            CCMenuItemToggler::createWithStandardSprites(
                parent,
                toggleNoclip,
                0.7f
            );

        if (noclipToggle) {
            noclipToggle->toggle(LunarState::noclip);
            noclipToggle->setPosition({100.f, 30.f});
            items->addChild(noclipToggle);
        }

        // Speed label
        auto speedLabel = CCLabelBMFont::create(
            "Speed",
            "bigFont.fnt"
        );

        if (speedLabel) {
            speedLabel->setScale(0.5f);
            speedLabel->setAnchorPoint({0.f, 0.5f});
            speedLabel->setPosition({-130.f, 0.f});
            root->addChild(speedLabel);
        }

        // Speed toggle
        auto speedToggle =
            CCMenuItemToggler::createWithStandardSprites(
                parent,
                toggleSpeed,
                0.7f
            );

        if (speedToggle) {
            speedToggle->toggle(LunarState::speedEnabled);
            speedToggle->setPosition({100.f, 0.f});
            items->addChild(speedToggle);
        }

        // Auto Play label
        auto autoLabel = CCLabelBMFont::create(
            "Auto Play",
            "bigFont.fnt"
        );

        if (autoLabel) {
            autoLabel->setScale(0.5f);
            autoLabel->setAnchorPoint({0.f, 0.5f});
            autoLabel->setPosition({-130.f, -30.f});
            root->addChild(autoLabel);
        }

        // Auto Play toggle
        auto autoToggle =
            CCMenuItemToggler::createWithStandardSprites(
                parent,
                toggleAuto,
                0.7f
            );

        if (autoToggle) {
            autoToggle->toggle(LunarState::autoPlay);
            autoToggle->setPosition({100.f, -30.f});
            items->addChild(autoToggle);
        }

        // Slider
        auto slider = Slider::create(
            parent,
            slideSpeed,
            0.8f
        );

        if (slider) {
            slider->setPosition({0.f, -70.f});

            float normalized =
                (LunarState::speedValue - 0.5f) / 4.5f;

            slider->setValue(
                std::clamp(normalized, 0.f, 1.f)
            );

            root->addChild(slider);
        }

        return root;
    }

    static void createFloatButton(
        CCLayer* parent,
        SEL_MenuHandler callback
    ) {
        if (!parent) return;

        auto win = CCDirector::sharedDirector()->getWinSize();

        auto sprite = CCSprite::createWithSpriteFrameName(
            "GJ_optionsBtn_001.png"
        );

        if (!sprite) {
            sprite = CCSprite::createWithSpriteFrameName(
                "GJ_plusBtn_001.png"
            );
        }

        if (!sprite) return;

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            parent,
            callback
        );

        if (!button) return;

        button->setScale(0.8f);

        button->setPosition({
            win.width - 40.f,
            win.height - 40.f
        });

        auto menu = CCMenu::create();
        if (!menu) return;

        menu->setPosition({0.f, 0.f});
        menu->addChild(button);

        parent->addChild(menu, 999);
    }
};

// =====================================================
// PLAY LAYER
// =====================================================

class $modify(LunarPlayLayer, PlayLayer) {

    struct Fields {
        CCNode* menuRoot = nullptr;
    };

    // GD 2.2091: init possui somente DOIS argumentos.
    bool init(
        GJGameLevel* level,
        bool dontCreateObjects
    ) {
        if (!PlayLayer::init(level, dontCreateObjects))
            return false;

        auto win = CCDirector::sharedDirector()->getWinSize();

        m_fields->menuRoot = LunarUI::createMenuNode(
            this,
            menu_selector(LunarPlayLayer::onToggleNoclip),
            menu_selector(LunarPlayLayer::onToggleSpeed),
            menu_selector(LunarPlayLayer::onToggleAuto),
            menu_selector(LunarPlayLayer::onSpeedSlide)
        );

        if (m_fields->menuRoot) {
            m_fields->menuRoot->setPosition({
                win.width / 2.f,
                win.height / 2.f
            });

            this->addChild(m_fields->menuRoot, 100);
        }

        LunarUI::createFloatButton(
            this,
            menu_selector(LunarPlayLayer::onToggleMenu)
        );

        return true;
    }

    // Menu
    void onToggleMenu(CCObject*) {
        LunarState::menuOpen = !LunarState::menuOpen;

        if (m_fields->menuRoot) {
            m_fields->menuRoot->setVisible(
                LunarState::menuOpen
            );
        }
    }

    // Noclip
    void onToggleNoclip(CCObject*) {
        LunarState::noclip = !LunarState::noclip;
    }

    // Speed
    void onToggleSpeed(CCObject*) {
        LunarState::speedEnabled =
            !LunarState::speedEnabled;
    }

    // Auto Play
    void onToggleAuto(CCObject*) {
        LunarState::autoPlay =
            !LunarState::autoPlay;
    }

    // Slider
    void onSpeedSlide(CCObject* sender) {
        auto slider = typeinfo_cast<Slider*>(sender);

        if (!slider) return;

        float value = std::clamp(
            slider->getValue(),
            0.f,
            1.f
        );

        LunarState::speedValue =
            0.5f + (value * 4.5f);
    }
};

// =====================================================
// PLAYER OBJECT
// =====================================================

class $modify(LunarPlayer, PlayerObject) {

    void update(float dt) {
        PlayerObject::update(dt);

        if (LunarState::speedEnabled && !m_isDead) {
            m_speedMultiplier = LunarState::speedValue;
        }
    }
};

// =====================================================
// MAIN MENU
// =====================================================

class $modify(LunarMenuLayer, MenuLayer) {

    struct Fields {
        CCNode* menuRoot = nullptr;
    };

    bool init() {
        if (!MenuLayer::init())
            return false;

        auto win = CCDirector::sharedDirector()->getWinSize();

        m_fields->menuRoot = LunarUI::createMenuNode(
            this,
            menu_selector(LunarMenuLayer::onToggleNoclip),
            menu_selector(LunarMenuLayer::onToggleSpeed),
            menu_selector(LunarMenuLayer::onToggleAuto),
            menu_selector(LunarMenuLayer::onSpeedSlide)
        );

        if (m_fields->menuRoot) {
            m_fields->menuRoot->setPosition({
                win.width / 2.f,
                win.height / 2.f
            });

            this->addChild(m_fields->menuRoot, 100);
        }

        LunarUI::createFloatButton(
            this,
            menu_selector(LunarMenuLayer::onToggleMenu)
        );

        return true;
    }

    void onToggleMenu(CCObject*) {
        LunarState::menuOpen = !LunarState::menuOpen;

        if (m_fields->menuRoot) {
            m_fields->menuRoot->setVisible(
                LunarState::menuOpen
            );
        }
    }

    void onToggleNoclip(CCObject*) {
        LunarState::noclip = !LunarState::noclip;
    }

    void onToggleSpeed(CCObject*) {
        LunarState::speedEnabled =
            !LunarState::speedEnabled;
    }

    void onToggleAuto(CCObject*) {
        LunarState::autoPlay =
            !LunarState::autoPlay;
    }

    void onSpeedSlide(CCObject* sender) {
        auto slider = typeinfo_cast<Slider*>(sender);

        if (!slider) return;

        float value = std::clamp(
            slider->getValue(),
            0.f,
            1.f
        );

        LunarState::speedValue =
            0.5f + (value * 4.5f);
    }
};
