
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <functional>
#include <cstdio>

using namespace geode::prelude;

// ============================================================
// LUNAR STATE
// ============================================================

struct LunarState {
    static inline bool noclip = false;
    static inline bool speedEnabled = false;
    static inline bool jumpEnabled = false;
    static inline bool invisible = false;
    static inline bool autoClick = false;

    static inline float speed = 1.0f;
    static inline float jumpPower = 1.0f;
    static inline float cps = 10.0f;
};

// ============================================================
// CUSTOM SLIDER
// ============================================================

class LunarSlider : public CCLayer {
protected:
    CCLayerColor* m_track = nullptr;
    CCLayerColor* m_fill = nullptr;
    CCLayerColor* m_thumb = nullptr;

    float m_min = 0.f;
    float m_max = 1.f;
    float m_value = 0.f;
    float m_width = 120.f;

    bool m_dragging = false;

    std::function<void(float)> m_callback;

    void updateSlider(float x) {
        x = std::clamp(x, 0.f, m_width);

        float percent = x / m_width;

        m_value = m_min + percent * (m_max - m_min);

        m_fill->setContentSize({
            x,
            5.f
        });

        m_thumb->setPosition({
            x,
            12.f
        });

        if (m_callback)
            m_callback(m_value);
    }

public:
    static LunarSlider* create(
        float min,
        float max,
        float value,
        float width,
        std::function<void(float)> callback
    ) {
        auto ret = new LunarSlider();

        if (ret && ret->init(min, max, value, width, callback)) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init(
        float min,
        float max,
        float value,
        float width,
        std::function<void(float)> callback
    ) {
        if (!CCLayer::init())
            return false;

        m_min = min;
        m_max = max;
        m_width = width;
        m_callback = callback;

        setContentSize({
            width + 16.f,
            26.f
        });

        m_track = CCLayerColor::create(
            ccc4(45, 45, 45, 255),
            width,
            5.f
        );

        m_track->setPosition({0.f, 9.f});
        addChild(m_track);

        m_fill = CCLayerColor::create(
            ccc4(100, 255, 40, 255),
            width,
            5.f
        );

        m_fill->setPosition({0.f, 9.f});
        addChild(m_fill);

        m_thumb = CCLayerColor::create(
            ccc4(255, 220, 60, 255),
            12.f,
            20.f
        );

        m_thumb->setAnchorPoint({0.5f, 0.5f});
        addChild(m_thumb, 2);

        setValue(value);

        return true;
    }

    void setValue(float value) {
        m_value = std::clamp(value, m_min, m_max);

        float percent =
            (m_value - m_min) / (m_max - m_min);

        updateSlider(percent * m_width);
    }

    float getValue() const {
        return m_value;
    }

    bool ccTouchBegan(
        CCTouch* touch,
        CCEvent*
    ) override {
        auto pos = convertToNodeSpace(
            touch->getLocation()
        );

        if (
            pos.x < -8.f ||
            pos.x > m_width + 8.f ||
            pos.y < -5.f ||
            pos.y > 31.f
        ) {
            return false;
        }

        m_dragging = true;

        updateSlider(pos.x);

        return true;
    }

    void ccTouchMoved(
        CCTouch* touch,
        CCEvent*
    ) override {
        if (!m_dragging)
            return;

        auto pos = convertToNodeSpace(
            touch->getLocation()
        );

        updateSlider(pos.x);
    }

    void ccTouchEnded(
        CCTouch*,
        CCEvent*
    ) override {
        m_dragging = false;
    }

    void ccTouchCancelled(
        CCTouch*,
        CCEvent*
    ) override {
        m_dragging = false;
    }

    void onEnter() override {
        CCLayer::onEnter();

        CCDirector::sharedDirector()
            ->getTouchDispatcher()
            ->addTargetedDelegate(
                this,
                -100,
                true
            );
    }

    void onExit() override {
        CCDirector::sharedDirector()
            ->getTouchDispatcher()
            ->removeDelegate(this);

        CCLayer::onExit();
    }
};

// ============================================================
// LUNAR POPUP
// ============================================================

class LunarPopup : public geode::Popup {
protected:
    CCNode* m_content = nullptr;

    bool init(float width, float height) {
        if (!Popup::init(width, height))
            return false;

        setTitle("Lunar Menu");

        buildTabs();
        showTab(0);

        return true;
    }

    void addLabel(
        CCNode* parent,
        const char* text,
        float x,
        float y,
        float scale = 0.45f
    ) {
        auto label = CCLabelBMFont::create(
            text,
            "bigFont.fnt"
        );

        if (!label)
            return;

        label->setScale(scale);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition({x, y});

        parent->addChild(label);
    }

    void addButton(
        CCNode* parent,
        const char* text,
        float x,
        float y,
        SEL_MenuHandler callback
    ) {
        auto sprite = ButtonSprite::create(text);

        if (!sprite)
            return;

        auto item = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            callback
        );

        if (!item)
            return;

        auto menu = CCMenu::create();

        if (!menu)
            return;

        menu->setPosition({0.f, 0.f});
        item->setPosition({x, y});

        menu->addChild(item);
        parent->addChild(menu);
    }

    void addSlider(
        CCNode* parent,
        const char* title,
        float value,
        float min,
        float max,
        float x,
        float y,
        std::function<void(float)> callback
    ) {
        addLabel(
            parent,
            title,
            x - 55.f,
            y + 19.f,
            0.36f
        );

        auto valueLabel = CCLabelBMFont::create(
            "",
            "bigFont.fnt"
        );

        if (!valueLabel)
            return;

        valueLabel->setScale(0.38f);
        valueLabel->setAnchorPoint({1.f, 0.5f});
        valueLabel->setPosition({
            x + 112.f,
            y + 19.f
        });

        parent->addChild(valueLabel);

        auto slider = LunarSlider::create(
            min,
            max,
            value,
            105.f,
            [valueLabel, callback](float newValue) {
                char buffer[32];

                std::snprintf(
                    buffer,
                    sizeof(buffer),
                    "%.2f",
                    newValue
                );

                valueLabel->setString(buffer);

                if (callback)
                    callback(newValue);
            }
        );

        if (!slider)
            return;

        slider->setPosition({x, y});
        parent->addChild(slider);
    }

    void buildTabs() {
        addButton(
            m_mainLayer,
            "Player",
            65.f,
            145.f,
            menu_selector(LunarPopup::onPlayer)
        );

        addButton(
            m_mainLayer,
            "Visual",
            65.f,
            105.f,
            menu_selector(LunarPopup::onVisual)
        );

        addButton(
            m_mainLayer,
            "Misc",
            65.f,
            65.f,
            menu_selector(LunarPopup::onMisc)
        );
    }

    void clearContent() {
        if (m_content) {
            m_content->removeFromParentAndCleanup(true);
            m_content = nullptr;
        }

        m_content = CCNode::create();

        if (m_content)
            m_mainLayer->addChild(m_content);
    }

    void showTab(int tab) {
        clearContent();

        if (!m_content)
            return;

        if (tab == 0)
            buildPlayer();

        else if (tab == 1)
            buildVisual();

        else if (tab == 2)
            buildMisc();
    }

    // ========================================================
    // PLAYER
    // ========================================================

    void buildPlayer() {
        addLabel(
            m_content,
            "PLAYER",
            165.f,
            170.f,
            0.55f
        );

        addButton(
            m_content,
            LunarState::noclip ? "Noclip: ON" : "Noclip: OFF",
            250.f,
            140.f,
            menu_selector(LunarPopup::onNoclip)
        );

        addButton(
            m_content,
            LunarState::speedEnabled ? "Speed: ON" : "Speed: OFF",
            250.f,
            105.f,
            menu_selector(LunarPopup::onSpeed)
        );

        addSlider(
            m_content,
            "SPEED",
            LunarState::speed,
            0.5f,
            3.0f,
            235.f,
            76.f,
            [](float value) {
                LunarState::speed = value;
            }
        );

        addButton(
            m_content,
            LunarState::jumpEnabled
                ? "Jump Power: ON"
                : "Jump Power: OFF",
            250.f,
            39.f,
            menu_selector(LunarPopup::onJump)
        );

        addSlider(
            m_content,
            "JUMP POWER",
            LunarState::jumpPower,
            0.5f,
            3.0f,
            235.f,
            9.f,
            [](float value) {
                LunarState::jumpPower = value;
            }
        );
    }

    // ========================================================
    // VISUAL
    // ========================================================

    void buildVisual() {
        addLabel(
            m_content,
            "VISUAL",
            165.f,
            170.f,
            0.55f
        );

        addButton(
            m_content,
            LunarState::invisible
                ? "Invisible: ON"
                : "Invisible: OFF",
            250.f,
            125.f,
            menu_selector(LunarPopup::onInvisible)
        );
    }

    // ========================================================
    // MISC
    // ========================================================

    void buildMisc() {
        addLabel(
            m_content,
            "MISC",
            165.f,
            170.f,
            0.55f
        );

        addButton(
            m_content,
            LunarState::autoClick
                ? "AutoClick: ON"
                : "AutoClick: OFF",
            250.f,
            125.f,
            menu_selector(LunarPopup::onAutoClick)
        );

        addSlider(
            m_content,
            "CPS",
            LunarState::cps,
            1.f,
            30.f,
            235.f,
            65.f,
            [](float value) {
                LunarState::cps = value;
            }
        );
    }

    // ========================================================
    // TAB CALLBACKS
    // ========================================================

    void onPlayer(CCObject*) {
        showTab(0);
    }

    void onVisual(CCObject*) {
        showTab(1);
    }

    void onMisc(CCObject*) {
        showTab(2);
    }

    // ========================================================
    // PLAYER CALLBACKS
    // ========================================================

    void onNoclip(CCObject*) {
        LunarState::noclip = !LunarState::noclip;
        showTab(0);
    }

    void onSpeed(CCObject*) {
        LunarState::speedEnabled =
            !LunarState::speedEnabled;

        showTab(0);
    }

    void onJump(CCObject*) {
        LunarState::jumpEnabled =
            !LunarState::jumpEnabled;

        showTab(0);
    }

    // ========================================================
    // VISUAL CALLBACKS
    // ========================================================

    void onInvisible(CCObject*) {
        LunarState::invisible =
            !LunarState::invisible;

        showTab(1);
    }

    // ========================================================
    // MISC CALLBACKS
    // ========================================================

    void onAutoClick(CCObject*) {
        LunarState::autoClick =
            !LunarState::autoClick;

        showTab(2);
    }

public:
    static LunarPopup* create() {
        auto ret = new LunarPopup();

        if (ret && ret->init(380.f, 230.f)) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// ============================================================
// FLOATING IMAGE BUTTON
// ============================================================

class LunarFloatingButton : public CCLayer {
protected:
    CCNode* m_button = nullptr;

    CCPoint m_startTouch;
    CCPoint m_startPosition;

    bool m_dragging = false;

public:
    static LunarFloatingButton* create() {
        auto ret = new LunarFloatingButton();

        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init())
            return false;

        auto sprite = CCSprite::createWithSpriteFrameName(
            "GJ_plusBtn_001.png"
        );

        if (!sprite) {
            sprite = CCSprite::createWithSpriteFrameName(
                "GJ_infoIcon_001.png"
            );
        }

        if (!sprite)
            return false;

        sprite->setScale(0.8f);

        m_button = sprite;

        m_button->setPosition({
            55.f,
            140.f
        });

        addChild(m_button);

        return true;
    }

    bool ccTouchBegan(
        CCTouch* touch,
        CCEvent*
    ) override {
        auto location = convertToNodeSpace(
            touch->getLocation()
        );

        if (!m_button->boundingBox().containsPoint(location))
            return false;

        m_startTouch = location;
        m_startPosition = m_button->getPosition();

        m_dragging = false;

        return true;
    }

    void ccTouchMoved(
        CCTouch* touch,
        CCEvent*
    ) override {
        auto current = convertToNodeSpace(
            touch->getLocation()
        );

        float dx = current.x - m_startTouch.x;
        float dy = current.y - m_startTouch.y;

        if (
            std::abs(dx) > 5.f ||
            std::abs(dy) > 5.f
        ) {
            m_dragging = true;
        }

        if (!m_dragging)
            return;

        auto win = CCDirector::sharedDirector()->getWinSize();

        float halfW =
            m_button->getContentSize().width *
            m_button->getScaleX() / 2.f;

        float halfH =
            m_button->getContentSize().height *
            m_button->getScaleY() / 2.f;

        float x = std::clamp(
            m_startPosition.x + dx,
            halfW,
            win.width - halfW
        );

        float y = std::clamp(
            m_startPosition.y + dy,
            halfH,
            win.height - halfH
        );

        m_button->setPosition({x, y});
    }

    void ccTouchEnded(
        CCTouch*,
        CCEvent*
    ) override {
        if (m_dragging)
            return;

        auto popup = LunarPopup::create();

        if (popup)
            popup->show();
    }

    void ccTouchCancelled(
        CCTouch*,
        CCEvent*
    ) override {
        m_dragging = false;
    }

    void onEnter() override {
        CCLayer::onEnter();

        CCDirector::sharedDirector()
            ->getTouchDispatcher()
            ->addTargetedDelegate(
                this,
                -500,
                true
            );
    }

    void onExit() override {
        CCDirector::sharedDirector()
            ->getTouchDispatcher()
            ->removeDelegate(this);

        CCLayer::onExit();
    }
};

// ============================================================
// INSTALL FLOATING BUTTON
// ============================================================

static void lunarInstallFloatingButton(CCNode* scene) {
    if (!scene)
        return;

    if (scene->getChildByID("lunar-floating-button"))
        return;

    auto floating = LunarFloatingButton::create();

    if (!floating)
        return;

    floating->setID("lunar-floating-button");

    scene->addChild(floating, 9999);
}

// ============================================================
// MENU LAYER
// ============================================================

class $modify(LunarMenuLayer, MenuLayer) {
    bool init() override {
        if (!MenuLayer::init())
            return false;

        lunarInstallFloatingButton(this);

        return true;
    }
};

// ============================================================
// PLAY LAYER
// ============================================================

class $modify(LunarPlayLayer, PlayLayer) {
    bool init(
        GJGameLevel* level,
        bool dontCreateObjects
    ) {
        if (!PlayLayer::init(level, dontCreateObjects))
            return false;

        lunarInstallFloatingButton(this);

        return true;
    }
};

// ============================================================
// PLAYER OBJECT
// ============================================================

class $modify(LunarPlayerObject, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);

        this->setVisible(!LunarState::invisible);
    }
};
