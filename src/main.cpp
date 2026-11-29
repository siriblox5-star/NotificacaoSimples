
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <algorithm>
#include <cmath>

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

    static inline float buttonX = -1.f;
    static inline float buttonY = -1.f;
};

// =====================================================
// DRAGGABLE FLOAT BUTTON
// =====================================================

class LunarDragButton :
    public CCNode,
    public CCTargetedTouchDelegate {

protected:
    CCSprite* m_sprite = nullptr;
    CCObject* m_target = nullptr;
    SEL_MenuHandler m_callback = nullptr;

    CCPoint m_offset = CCPointZero;
    bool m_dragging = false;
    bool m_moved = false;

public:

    static LunarDragButton* create(
        CCObject* target,
        SEL_MenuHandler callback
    ) {
        auto ret = new LunarDragButton();

        if (ret && ret->initButton(target, callback)) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool initButton(
        CCObject* target,
        SEL_MenuHandler callback
    ) {
        if (!CCNode::init())
            return false;

        m_target = target;
        m_callback = callback;

        m_sprite = CCSprite::createWithSpriteFrameName(
            "GJ_optionsBtn_001.png"
        );

        if (!m_sprite) {
            m_sprite = CCSprite::createWithSpriteFrameName(
                "GJ_plusBtn_001.png"
            );
        }

        if (!m_sprite)
            return false;

        m_sprite->setScale(0.8f);
        this->addChild(m_sprite);

        this->setContentSize(m_sprite->getContentSize());

        return true;
    }

    void onEnter() override {
        CCNode::onEnter();

        CCDirector::sharedDirector()
            ->getTouchDispatcher()
            ->addTargetedDelegate(this, -128, true);
    }

    void onExit() override {
        CCDirector::sharedDirector()
            ->getTouchDispatcher()
            ->removeDelegate(this);

        CCNode::onExit();
    }

    bool ccTouchBegan(
        CCTouch* touch,
        CCEvent* event
    ) override {

        if (!isVisible() || !m_sprite)
            return false;

        auto location = convertToNodeSpace(
            touch->getLocation()
        );

        if (!m_sprite->boundingBox().containsPoint(location))
            return false;

        auto parentPosition =
            getParent()->convertToNodeSpace(
                touch->getLocation()
            );

        m_offset = ccp(
            parentPosition.x - getPositionX(),
            parentPosition.y - getPositionY()
        );

        m_dragging = true;
        m_moved = false;

        return true;
    }

    void ccTouchMoved(
        CCTouch* touch,
        CCEvent* event
    ) override {

        if (!m_dragging)
            return;

        auto location =
            getParent()->convertToNodeSpace(
                touch->getLocation()
            );

        float x = location.x - m_offset.x;
        float y = location.y - m_offset.y;

        auto win = CCDirector::sharedDirector()->getWinSize();

        float halfW = m_sprite->getContentSize().width * 0.4f;
        float halfH = m_sprite->getContentSize().height * 0.4f;

        x = std::clamp(x, halfW, win.width - halfW);
        y = std::clamp(y, halfH, win.height - halfH);

        if (std::abs(x - getPositionX()) > 2.f ||
            std::abs(y - getPositionY()) > 2.f) {
            m_moved = true;
        }

        setPosition({x, y});

        LunarState::buttonX = x;
        LunarState::buttonY = y;
    }

    void ccTouchEnded(
        CCTouch* touch,
        CCEvent* event
    ) override {

        if (!m_dragging)
            return;

        m_dragging = false;

        if (!m_moved && m_target && m_callback) {
            (m_target->*m_callback)(m_target);
        }
    }

    void ccTouchCancelled(
        CCTouch* touch,
        CCEvent* event
    ) override {
        m_dragging = false;
    }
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

        auto items = CCMenu::create();
        if (!items) return root;

        items->setPosition({0.f, 0.f});
        root->addChild(items);

        // Noclip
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

        // Speed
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

        // Auto Play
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

        // Speed slider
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

        auto button = LunarDragButton::create(
            parent,
            callback
        );

        if (!button) return;

        float x = LunarState::buttonX;
        float y = LunarState::buttonY;

        if (x < 0.f || y < 0.f) {
            x = win.width - 40.f;
            y = win.height - 40.f;
        }

        button->setPosition({x, y});

        parent->addChild(button, 999);
    }
};

// =====================================================
// PLAY LAYER
// =====================================================

class $modify(LunarPlayLayer, PlayLayer) {

    struct Fields {
        CCNode* menuRoot = nullptr;
        bool autoJumpHeld = false;
    };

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

            addChild(m_fields->menuRoot, 100);
        }

        LunarUI::createFloatButton(
            this,
            menu_selector(LunarPlayLayer::onToggleMenu)
        );

        return true;
    }

    // =================================================
    // BUTTONS
    // =================================================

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

        m_fields->autoJumpHeld = false;

        if (m_player1) {
            m_player1->releaseButton(PlayerButton::Jump);
        }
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
            0.5f + value * 4.5f;
    }

    // =================================================
    // AUTO PLAY AI
    // =================================================

    bool shouldJump(PlayerObject* player) {

        if (!player || !m_objects)
            return false;

        if (!player->m_isOnGround)
            return false;

        CCRect playerRect = player->getObjectRect();

        float playerRight = playerRect.getMaxX();

        float speed = std::max(
            player->m_speedMultiplier,
            0.5f
        );

        // Distância de reação ajustada pela velocidade.
        float reactionDistance =
            std::clamp(65.f * speed, 55.f, 180.f);

        for (GameObject* obj :
            geode::cocos::CCArrayExt<GameObject*>(m_objects)) {

            if (!obj || !obj->m_isActivated)
                continue;

            // Detecta perigos.
            if (obj->m_objectType != GameObjectType::Hazard)
                continue;

            CCRect hazardRect = obj->getObjectRect();

            float distance =
                hazardRect.getMinX() - playerRight;

            // Perigo já passou.
            if (distance < -10.f)
                continue;

            // Fora do alcance de reação.
            if (distance > reactionDistance)
                continue;

            // Verifica se o obstáculo está na altura
            // em que o jogador pode colidir.
            bool sameLane =
                playerRect.getMinY() < hazardRect.getMaxY() &&
                playerRect.getMaxY() > hazardRect.getMinY();

            if (!sameLane)
                continue;

            return true;
        }

        return false;
    }

    void update(float dt) {
        PlayLayer::update(dt);

        if (!LunarState::autoPlay) {
            if (m_fields->autoJumpHeld && m_player1) {
                m_player1->releaseButton(PlayerButton::Jump);
                m_fields->autoJumpHeld = false;
            }

            return;
        }

        auto player = m_player1;

        if (!player || player->m_isDead) {
            m_fields->autoJumpHeld = false;
            return;
        }

        bool danger = shouldJump(player);

        if (danger && !m_fields->autoJumpHeld) {
            player->pushButton(PlayerButton::Jump);
            m_fields->autoJumpHeld = true;
        }

        // Libera o botão quando sair do chão.
        if (!player->m_isOnGround &&
            m_fields->autoJumpHeld) {

            player->releaseButton(PlayerButton::Jump);
            m_fields->autoJumpHeld = false;
        }

        // Libera quando não existe mais perigo.
        if (!danger && m_fields->autoJumpHeld) {
            player->releaseButton(PlayerButton::Jump);
            m_fields->autoJumpHeld = false;
        }
    }
};

// =====================================================
// PLAYER OBJECT / SPEED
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

            addChild(m_fields->menuRoot, 100);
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
            0.5f + value * 4.5f;
    }
};
