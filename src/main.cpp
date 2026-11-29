// language: C++, file: main.cpp, target: Geode SDK 1.9.1 / GD 2.2091 Android
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

struct LunarState {
    static inline bool menuOpen = false;
    static inline bool noclip = false;
    static inline bool speedEnabled = false;
    static inline float speedValue = 1.0f;
    static inline bool autoPlay = false;
};

// =========================================================
// UI CONSTRUTORA (Reutilizada no Menu e no PlayLayer)
// =========================================================
class LunarUI {
public:
    static CCNode* createMenuNode(CCLayer* parent, SEL_MenuHandler toggleNoclip, SEL_MenuHandler toggleSpeed, SEL_MenuHandler toggleAuto, SEL_MenuHandler slideSpeed, SEL_MenuHandler toggleMenu) {
        auto root = CCNode::create();
        root->setVisible(LunarState::menuOpen);
        
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 300.f, 200.f });
        bg->setPosition({ 0, 0 });
        root->addChild(bg);

        auto title = CCLabelBMFont::create("LUNAR", "goldFont.fnt");
        title->setScale(0.7f);
        title->setPosition({ 0, 75.f });
        root->addChild(title);

        auto line = CCSprite::createWithSpriteFrameName("GJ_line_001.png");
        if (line) {
            line->setScaleX(0.8f);
            line->setPosition({ 0, 60.f });
            root->addChild(line);
        }

        auto items = CCMenu::create();
        items->setPosition({ 0, 0 });
        root->addChild(items);

        // Noclip
        auto noclip_lbl = CCLabelBMFont::create("Noclip", "bigFont.fnt");
        noclip_lbl->setScale(0.5f);
        noclip_lbl->setAnchorPoint({ 0.f, 0.5f });
        noclip_lbl->setPosition({ -130.f, 30.f });
        root->addChild(noclip_lbl);

        auto toggle_noclip = CCMenuItemToggler::createWithStandardSprites(parent, toggleNoclip, 0.7f);
        toggle_noclip->toggle(LunarState::noclip);
        toggle_noclip->setPosition({ 100.f, 30.f });
        items->addChild(toggle_noclip);

        // Speed
        auto speed_lbl = CCLabelBMFont::create("Speed", "bigFont.fnt");
        speed_lbl->setScale(0.5f);
        speed_lbl->setAnchorPoint({ 0.f, 0.5f });
        speed_lbl->setPosition({ -130.f, 0.f });
        root->addChild(speed_lbl);

        auto toggle_speed = CCMenuItemToggler::createWithStandardSprites(parent, toggleSpeed, 0.7f);
        toggle_speed->toggle(LunarState::speedEnabled);
        toggle_speed->setPosition({ 100.f, 0.f });
        items->addChild(toggle_speed);

        // Auto Play
        auto auto_lbl = CCLabelBMFont::create("Auto Play", "bigFont.fnt");
        auto_lbl->setScale(0.5f);
        auto_lbl->setAnchorPoint({ 0.f, 0.5f });
        auto_lbl->setPosition({ -130.f, -30.f });
        root->addChild(auto_lbl);

        auto toggle_auto = CCMenuItemToggler::createWithStandardSprites(parent, toggleAuto, 0.7f);
        toggle_auto->toggle(LunarState::autoPlay);
        toggle_auto->setPosition({ 100.f, -30.f });
        items->addChild(toggle_auto);

        // Slider
        auto slider = Slider::create(parent, slideSpeed, 0.8f);
        slider->setPosition({ 0, -70.f });
        float norm = (LunarState::speedValue - 0.5f) / 4.5f;
        slider->setValue(std::clamp(norm, 0.f, 1.f));
        root->addChild(slider);

        return root;
    }

    static void createFloatButton(CCLayer* parent, SEL_MenuHandler toggleMenu) {
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto floatBtnSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!floatBtnSpr) floatBtnSpr = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");

        auto floatBtn = CCMenuItemSpriteExtra::create(floatBtnSpr, parent, toggleMenu);
        floatBtn->setScale(0.8f);
        floatBtn->setPosition({ win.width - 40.f, win.height - 40.f });

        auto floatMenu = CCMenu::create();
        floatMenu->addChild(floatBtn);
        floatMenu->setPosition({ 0, 0 });
        parent->addChild(floatMenu, 999); // Sempre no topo
    }
};

// =========================================================
// GAMEPLAY: AUTO PLAY & LÓGICA
// =========================================================
class $modify(LunarPlayLayer, PlayLayer) {
    struct Fields {
        CCNode* m_menu_root = nullptr;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        // Constrói o menu e o botão na gameplay
        m_fields->m_menu_root = LunarUI::createMenuNode(
            this, 
            menu_selector(LunarPlayLayer::onToggleNoclip),
            menu_selector(LunarPlayLayer::onToggleSpeed),
            menu_selector(LunarPlayLayer::onToggleAuto),
            menu_selector(LunarPlayLayer::onSpeedSlide),
            menu_selector(LunarPlayLayer::onToggleMenu)
        );
        auto win = CCDirector::sharedDirector()->getWinSize();
        m_fields->m_menu_root->setPosition({ win.width / 2, win.height / 2 });
        this->addChild(m_fields->m_menu_root, 100);

        LunarUI::createFloatButton(this, menu_selector(LunarPlayLayer::onToggleMenu));
        return true;
    }

    // UI Callbacks
    void onToggleMenu(CCObject*) {
        LunarState::menuOpen = !LunarState::menuOpen;
        if (m_fields->m_menu_root) m_fields->m_menu_root->setVisible(LunarState::menuOpen);
    }
    void onToggleNoclip(CCObject*) { LunarState::noclip = !LunarState::noclip; }
    void onToggleSpeed(CCObject*) { LunarState::speedEnabled = !LunarState::speedEnabled; }
    void onToggleAuto(CCObject*) { LunarState::autoPlay = !LunarState::autoPlay; }
    void onSpeedSlide(CCObject* sender) {
        auto slider = typeinfo_cast<Slider*>(sender);
        if (slider) LunarState::speedValue = 0.5f + (std::clamp(slider->getValue(), 0.f, 1.f) * 4.5f);
    }

    // AUTO PLAY (Simulação de futuro)
    void update(float dt) {
        PlayLayer::update(dt);
        
        if (!LunarState::autoPlay || !this->m_player1 || this->m_player1->m_isDead) return;

        PlayerObject* p = this->m_player1;
        if (!p->m_isOnGround) return;

        if (this->willDie(p)) {
            p->pushButton(PlayerButton::Jump);
        } else {
            p->releaseButton(PlayerButton::Jump);
        }
    }

    bool willDie(PlayerObject* p) {
        if (!this->m_objects) return false;
        
        float pX = p->getPositionX();
        float pY = p->getPositionY();
        float pVel = p->m_yVelocity;

        // Simula até 10 frames à frente (baseado na velocidade)
        for (float t = 0; t < 10.f; t += 1.f) {
            float futureX = pX + (p->m_speedMultiplier * 8.0f * t); 
            float futureY = pY; // Se estiver no chão, Y não muda até pular

            for (GameObject* obj : geode::cocos::CCArrayExt<GameObject*>(this->m_objects)) {
                if (!obj || !obj->m_isActivated) continue;
                
                auto rect = obj->getObjectRect();
                float oX = obj->getPositionX();

                // Se o obstáculo tá na linha do tempo futura simulada
                if (oX > futureX - 15.f && oX < futureX + 15.f) {
                    // Se o objeto for sólido e perigoso
                    if (obj->m_objectType == GameObjectType::Solid || obj->m_objectType == GameObjectType::Hazard) {
                        // Verifica se o Y do player no futuro vai bater
                        if (pY < rect.getMaxY() && pY + 30.f > rect.getMinY()) {
                            return true; // Morre se não pular
                        }
                    }
                }
            }
        }
        return false;
    }
};

// =========================================================
// PLAYER LOGIC (Noclip e Speed)
// =========================================================
class $modify(LunarPlayer, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);

        if (LunarState::noclip) {
            this->m_isDead = false;
            this->m_isHazard = false;
        }

        if (LunarState::speedEnabled && !this->m_isDead) {
            this->m_speedMultiplier = LunarState::speedValue;
        }
    }
};

// =========================================================
// MENU PRINCIPAL
// =========================================================
class $modify(LunarMenuLayer, MenuLayer) {
    struct Fields {
        CCNode* m_menu_root = nullptr;
    };

    bool init() {
        if (!MenuLayer::init()) return false;

        m_fields->m_menu_root = LunarUI::createMenuNode(
            this, 
            menu_selector(LunarMenuLayer::onToggleNoclip),
            menu_selector(LunarMenuLayer::onToggleSpeed),
            menu_selector(LunarMenuLayer::onToggleAuto),
            menu_selector(LunarMenuLayer::onSpeedSlide),
            menu_selector(LunarMenuLayer::onToggleMenu)
        );
        auto win = CCDirector::sharedDirector()->getWinSize();
        m_fields->m_menu_root->setPosition({ win.width / 2, win.height / 2 });
        this->addChild(m_fields->m_menu_root, 100);

        LunarUI::createFloatButton(this, menu_selector(LunarMenuLayer::onToggleMenu));
        return true;
    }

    void onToggleMenu(CCObject*) {
        LunarState::menuOpen = !LunarState::menuOpen;
        if (m_fields->m_menu_root) m_fields->m_menu_root->setVisible(LunarState::menuOpen);
    }
    void onToggleNoclip(CCObject*) { LunarState::noclip = !LunarState::noclip; }
    void onToggleSpeed(CCObject*) { LunarState::speedEnabled = !LunarState::speedEnabled; }
    void onToggleAuto(CCObject*) { LunarState::autoPlay = !LunarState::autoPlay; }
    void onSpeedSlide(CCObject* sender) {
        auto slider = typeinfo_cast<Slider*>(sender);
        if (slider) LunarState::speedValue = 0.5f + (std::clamp(slider->getValue(), 0.f, 1.f) * 4.5f);
    }
};
