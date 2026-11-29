
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

struct LunarState {
    static inline bool menuOpen = false;
    static inline bool noclip = false;
    static inline bool speedEnabled = false;
    static inline float speedValue = 1.0f;
};

class $modify(LunarMenuLayer, MenuLayer) {
    struct Fields {
        CCNode* root = nullptr;
        CCMenuItemToggler* noclipToggle = nullptr;
        CCMenuItemToggler* speedToggle = nullptr;
        Slider* speedSlider = nullptr;
    };

    bool init() {
        if (!MenuLayer::init())
            return false;

        auto win = CCDirector::sharedDirector()->getWinSize();

        // Painel principal
        auto root = CCNode::create();
        if (!root)
            return true;

        m_fields->root = root;
        root->setPosition({
            win.width / 2.f,
            win.height / 2.f
        });
        root->setVisible(LunarState::menuOpen);

        this->addChild(root, 100);

        // Fundo
        auto bg = CCScale9Sprite::create("GJ_square01.png");

        if (bg) {
            bg->setContentSize({260.f, 160.f});
            bg->setPosition({0.f, 0.f});
            root->addChild(bg);
        }

        // Título
        auto title = CCLabelBMFont::create(
            "LUNAR",
            "goldFont.fnt"
        );

        if (title) {
            title->setScale(0.7f);
            title->setPosition({0.f, 60.f});
            root->addChild(title);
        }

        // Linha
        auto line = CCSprite::createWithSpriteFrameName(
            "GJ_line_001.png"
        );

        if (line) {
            line->setScaleX(0.7f);
            line->setPosition({0.f, 45.f});
            root->addChild(line);
        }

        // Menu de controles
        auto items = CCMenu::create();

        if (items) {
            items->setPosition({0.f, 0.f});
            root->addChild(items);
        }

        // Noclip
        auto noclipLabel = CCLabelBMFont::create(
            "Noclip",
            "bigFont.fnt"
        );

        if (noclipLabel) {
            noclipLabel->setScale(0.5f);
            noclipLabel->setAnchorPoint({0.f, 0.5f});
            noclipLabel->setPosition({-110.f, 20.f});
            root->addChild(noclipLabel);
        }

        auto noclipToggle =
            CCMenuItemToggler::createWithStandardSprites(
                this,
                menu_selector(LunarMenuLayer::onToggleNoclip),
                0.7f
            );

        if (noclipToggle && items) {
            noclipToggle->toggle(LunarState::noclip);
            noclipToggle->setPosition({80.f, 20.f});
            items->addChild(noclipToggle);
            m_fields->noclipToggle = noclipToggle;
        }

        // Speed
        auto speedLabel = CCLabelBMFont::create(
            "Speed",
            "bigFont.fnt"
        );

        if (speedLabel) {
            speedLabel->setScale(0.5f);
            speedLabel->setAnchorPoint({0.f, 0.5f});
            speedLabel->setPosition({-110.f, -10.f});
            root->addChild(speedLabel);
        }

        auto speedToggle =
            CCMenuItemToggler::createWithStandardSprites(
                this,
                menu_selector(LunarMenuLayer::onToggleSpeed),
                0.7f
            );

        if (speedToggle && items) {
            speedToggle->toggle(LunarState::speedEnabled);
            speedToggle->setPosition({80.f, -10.f});
            items->addChild(speedToggle);
            m_fields->speedToggle = speedToggle;
        }

        // Slider
        auto sliderBg = CCScale9Sprite::create(
            "GJ_sliderBar.png"
        );

        if (sliderBg) {
            sliderBg->setContentSize({180.f, 10.f});
            sliderBg->setPosition({0.f, -40.f});
            sliderBg->setColor({50, 50, 50});
            root->addChild(sliderBg);
        }

        auto slider = Slider::create(
            this,
            menu_selector(LunarMenuLayer::onSpeedSlide)
        );

        if (slider) {
            slider->setPosition({0.f, -40.f});

            float normalized =
                (LunarState::speedValue - 0.5f) / 4.5f;

            normalized = std::clamp(
                normalized,
                0.f,
                1.f
            );

            slider->setValue(normalized);

            root->addChild(slider);
            m_fields->speedSlider = slider;
        }

        // Botão flutuante
        auto floatSprite =
            CCSprite::createWithSpriteFrameName(
                "GJ_optionsBtn_001.png"
            );

        if (!floatSprite) {
            floatSprite =
                CCSprite::createWithSpriteFrameName(
                    "GJ_plusBtn_001.png"
                );
        }

        // Fallback seguro
        if (!floatSprite) {
            floatSprite = CCSprite::create(
                "GJ_button_01.png"
            );
        }

        if (floatSprite) {
            auto floatButton =
                CCMenuItemSpriteExtra::create(
                    floatSprite,
                    this,
                    menu_selector(
                        LunarMenuLayer::onToggleMenu
                    )
                );

            if (floatButton) {
                floatButton->setScale(0.8f);
                floatButton->setPosition({
                    win.width - 40.f,
                    win.height - 40.f
                });

                auto floatMenu = CCMenu::create();

                if (floatMenu) {
                    floatMenu->setPosition({0.f, 0.f});
                    floatMenu->addChild(floatButton);
                    this->addChild(floatMenu, 200);
                }
            }
        }

        return true;
    }

    void onToggleMenu(CCObject*) {
        LunarState::menuOpen = !LunarState::menuOpen;

        if (m_fields->root) {
            m_fields->root->setVisible(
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

    void onSpeedSlide(CCObject* sender) {
        auto slider = typeinfo_cast<Slider*>(sender);

        if (!slider)
            return;

        float value = slider->getValue();

        value = std::clamp(value, 0.f, 1.f);

        LunarState::speedValue =
            0.5f + (value * 4.5f);
    }
};
