// language: C++, file: main.cpp, target: Geode SDK 1.9.1 / GD 2.2091 Android
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

// Estado global simples
struct LunarState {
    static inline bool menu_open = false;
    static inline bool noclip = false;
    static inline bool speed_toggle = false;
    static inline float speed_val = 1.0f;
};

class $modify(ModMenuLayer, MenuLayer) {
    struct Fields {
        CCNode* m_menu_root = nullptr;
    };

    bool init() {
        if (!MenuLayer::init()) return false;

        auto win = CCDirector::sharedDirector()->getWinSize();

        // --- Painel Compacto ---
        m_fields->m_menu_root = CCNode::create();
        m_fields->m_menu_root->setPosition({ win.width / 2, win.height / 2 });
        m_fields->m_menu_root->setVisible(LunarState::menu_open);
        this->addChild(m_fields->m_menu_root, 100);

        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 260.f, 160.f });
        bg->setPosition({ 0, 0 });
        m_fields->m_menu_root->addChild(bg);

        auto title = CCLabelBMFont::create("LUNAR", "goldFont.fnt");
        title->setScale(0.7f);
        title->setPosition({ 0, 60.f });
        m_fields->m_menu_root->addChild(title);

        auto line = CCSprite::createWithSpriteFrameName("GJ_line_001.png");
        if (line) {
            line->setScaleX(0.7f);
            line->setPosition({ 0, 45.f });
            m_fields->m_menu_root->addChild(line);
        }

        // --- Menu de Itens ---
        auto items_menu = CCMenu::create();
        items_menu->setPosition({ 0, 0 });
        m_fields->m_menu_root->addChild(items_menu);

        // 1. Noclip Toggle
        auto noclip_lbl = CCLabelBMFont::create("Noclip", "bigFont.fnt");
        noclip_lbl->setScale(0.5f);
        noclip_lbl->setAnchorPoint({ 0.f, 0.5f });
        noclip_lbl->setPosition({ -110.f, 20.f });
        m_fields->m_menu_root->addChild(noclip_lbl);

        auto toggle_noclip = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(ModMenuLayer::onToggleNoclip), 0.7f);
        toggle_noclip->toggle(LunarState::noclip);
        toggle_noclip->setPosition({ 80.f, 20.f });
        items_menu->addChild(toggle_noclip);

        // 2. Speed Toggle
        auto speed_lbl = CCLabelBMFont::create("Speed", "bigFont.fnt");
        speed_lbl->setScale(0.5f);
        speed_lbl->setAnchorPoint({ 0.f, 0.5f });
        speed_lbl->setPosition({ -110.f, -10.f });
        m_fields->m_menu_root->addChild(speed_lbl);

        auto toggle_speed = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(ModMenuLayer::onToggleSpeed), 0.7f);
        toggle_speed->toggle(LunarState::speed_toggle);
        toggle_speed->setPosition({ 80.f, -10.f });
        items_menu->addChild(toggle_speed);

        // 3. Speed Slider
        auto slider_bg = CCScale9Sprite::create("GJ_sliderBar.png");
        slider_bg->setContentSize({ 180.f, 10.f });
        slider_bg->setPosition({ 0, -40.f });
        slider_bg->setColor({ 50, 50, 50 });
        m_fields->m_menu_root->addChild(slider_bg);

        auto slider = Slider::create(this, menu_selector(ModMenuLayer::onSpeedSlide), 0.5f);
        slider->setPosition({ 0, -40.f });
        slider->setValue((LunarState::speed_val - 0.5f) / 4.5f); // de 0.5 a 5.0
        m_fields->m_menu_root->addChild(slider);

        // --- Botão Flutuante ---
        auto floatBtnSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!floatBtnSpr) floatBtnSpr = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");

        auto floatBtn = CCMenuItemSpriteExtra::create(
            floatBtnSpr, this, menu_selector(ModMenuLayer::onToggleMenu));
        
        floatBtn->setScale(0.8f);
        floatBtn->setPosition({ win.width - 40.f, win.height - 40.f });

        auto floatMenu = CCMenu::create();
        floatMenu->addChild(floatBtn);
        floatMenu->setPosition({ 0, 0 });
        this->addChild(floatMenu, 200);

        return true;
    }

    void onToggleMenu(CCObject*) {
        LunarState::menu_open = !LunarState::menu_open;
        m_fields->m_menu_root->setVisible(LunarState::menu_open);
    }

    void onToggleNoclip(CCObject* sender) {
        LunarState::noclip = !LunarState::noclip;
    }

    void onToggleSpeed(CCObject* sender) {
        LunarState::speed_toggle = !LunarState::speed_toggle;
    }

    void onSpeedSlide(CCObject* sender) {
        auto slider = static_cast<Slider*>(sender);
        float val = slider->getValue();
        LunarState::speed_val = 0.5f + (val * 4.5f); // Mapeia de 0 a 1 pra 0.5 a 5.0
    }
};
