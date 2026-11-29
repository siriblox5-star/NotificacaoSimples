
// Language: C++17, file: src/main.cpp
// Target: Android / Geode 1.9.1 / Geometry Dash 2.2091

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <unordered_map>

using namespace geode::prelude;

// ============================================================
// LUNAR STATE
// ============================================================

struct LunarState {
    static inline bool menuOpen = false;

    static inline bool noclip = false;
    static inline bool speedEnabled = false;
    static inline bool jumpEnabled = false;
    static inline bool invisible = false;
    static inline bool autoClick = false;

    static inline float speed = 1.f;
    static inline float jumpPower = 1.f;
    static inline float cps = 10.f;

    static inline int currentTab = 0;

    static inline CCNode* panel = nullptr;
    static inline CCNode* content = nullptr;
    static inline CCNode* floatingButton = nullptr;
};

// ============================================================
// LABELS AND BUTTON CALLBACKS
// ============================================================

static std::unordered_map<
    CCMenuItemSpriteExtra*,
    CCLabelBMFont*
> lunarButtonLabels;

static CCLabelBMFont* lunarLabel(
    const char* text,
    float scale = 0.45f
) {
    auto label = CCLabelBMFont::create(
        text,
        "bigFont.fnt"
    );

    if (label) {
        label->setScale(scale);
    }

    return label;
}

static void lunarSetButtonText(
    CCMenuItemSpriteExtra* item,
    const char* text
) {
    auto it = lunarButtonLabels.find(item);

    if (it != lunarButtonLabels.end() && it->second) {
        it->second->setString(text);
    }
}

class LunarCallback : public CCNode {
public:
    std::function<void(CCMenuItemSpriteExtra*)> callback;

    void activate(CCObject* sender) {
        if (callback) {
            callback(
                static_cast<CCMenuItemSpriteExtra*>(sender)
            );
        }
    }
};

static CCMenuItemSpriteExtra* lunarButton(
    const std::string& text,
    std::function<void(CCMenuItemSpriteExtra*)> callback
) {
    auto bg = CCLayerColor::create(
        {45, 65, 105, 255},
        145.f,
        27.f
    );

    auto label = lunarLabel(text.c_str(), 0.38f);

    if (!bg || !label) return nullptr;

    label->setPosition({72.5f, 13.5f});
    bg->addChild(label);

    auto bridge = new LunarCallback();
    bridge->callback = std::move(callback);
    bridge->autorelease();

    auto item = CCMenuItemSpriteExtra::create(
        bg,
        nullptr,
        bridge,
        menu_selector(LunarCallback::activate)
    );

    if (!item) return nullptr;

    item->addChild(bridge);

    lunarButtonLabels[item] = label;

    return item;
}

static void lunarAddButton(
    CCNode* parent,
    const std::string& text,
    float x,
    float y,
    std::function<void(CCMenuItemSpriteExtra*)> callback
) {
    auto menu = CCMenu::create();

    if (!menu) return;

    menu->setPosition({0.f, 0.f});

    auto button = lunarButton(text, std::move(callback));

    if (!button) return;

    button->setPosition({x, y});

    menu->addChild(button);
    parent->addChild(menu);
}

static void lunarAddText(
    CCNode* parent,
    const std::string& text,
    float x,
    float y,
    float scale = 0.38f
) {
    auto label = lunarLabel(text.c_str(), scale);

    if (!label) return;

    label->setAnchorPoint({0.f, 0.5f});
    label->setPosition({x, y});

    parent->addChild(label);
}

// ============================================================
// SLIDER
// ============================================================

class LunarSlider : public CCLayer {
protected:
    float m_value = 1.f;
    float m_min = 0.f;
    float m_max = 10.f;

    CCNode* m_fill = nullptr;
    CCNode* m_thumb = nullptr;

    std::function<void(float)> m_callback;

public:
    static LunarSlider* create(
        float minValue,
        float maxValue,
        float initialValue,
        std::function<void(float)> callback
    ) {
        auto ret = new LunarSlider();

        if (ret && ret->init(
            minValue,
            maxValue,
            initialValue,
            std::move(callback)
        )) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init(
        float minValue,
        float maxValue,
        float initialValue,
        std::function<void(float)> callback
    ) {
        if (!CCLayer::init()) return false;

        m_min = minValue;
        m_max = maxValue;

        m_value = std::clamp(
            initialValue,
            m_min,
            m_max
        );

        m_callback = std::move(callback);

        setContentSize({145.f, 22.f});

        auto track = CCLayerColor::create(
            {30, 35, 48, 255},
            145.f,
            6.f
        );

        track->setPosition({0.f, 8.f});
        addChild(track);

        m_fill = CCLayerColor::create(
            {65, 170, 255, 255},
            145.f,
            6.f
        );

        m_fill->setAnchorPoint({0.f, 0.5f});
        m_fill->setPosition({0.f, 8.f});
        addChild(m_fill);

        m_thumb = CCLayerColor::create(
            {235, 245, 255, 255},
            12.f,
            16.f
        );

        addChild(m_thumb);

        updateVisual();

        return true;
    }

    void updateVisual() {
        float ratio = (m_value - m_min) / (m_max - m_min);
        float x = ratio * 145.f;

        m_fill->setContentSize({
            std::max(1.f, x),
            6.f
        });

        m_thumb->setPosition({x, 11.f});
    }

    void setValue(float value) {
        m_value = std::clamp(value, m_min, m_max);

        updateVisual();

        if (m_callback) {
            m_callback(m_value);
        }
    }

    void updateFromTouch(float x) {
        float ratio = std::clamp(
            x / 145.f,
            0.f,
            1.f
        );

        setValue(
            m_min + ratio * (m_max - m_min)
        );
    }

    bool ccTouchBegan(
        CCTouch* touch,
        CCEvent*
    ) override {
        auto pos = convertToNodeSpace(
            touch->getLocation()
        );

        if (pos.x < -10.f || pos.x > 155.f ||
            pos.y < -10.f || pos.y > 32.f) {
            return false;
        }

        updateFromTouch(pos.x);
        return true;
    }

    void ccTouchMoved(
        CCTouch* touch,
        CCEvent*
    ) override {
        auto pos = convertToNodeSpace(
            touch->getLocation()
        );

        updateFromTouch(pos.x);
    }

    void ccTouchEnded(
        CCTouch*,
        CCEvent*
    ) override {}

    void onEnter() override {
        CCLayer::onEnter();

        CCDirector::sharedDirector()
            ->getTouchDispatcher()
            ->addTargetedDelegate(this, -500, true);
    }

    void onExit() override {
        CCDirector::sharedDirector()
            ->getTouchDispatcher()
            ->removeDelegate(this);

        CCLayer::onExit();
    }
};

// ============================================================
// PLAYER TAB
// ============================================================

static void lunarBuildPlayerTab(CCNode* parent) {

    lunarAddText(
        parent,
        "PLAYER SETTINGS",
        15.f,
        235.f,
        0.55f
    );

    // NOCLIP

    lunarAddButton(
        parent,
        "NOCLIP: OFF",
        235.f,
        205.f,
        [](CCMenuItemSpriteExtra* item) {
            LunarState::noclip = !LunarState::noclip;

            lunarSetButtonText(
                item,
                LunarState::noclip
                    ? "NOCLIP: ON"
                    : "NOCLIP: OFF"
            );
        }
    );

    // SPEED

    lunarAddText(
        parent,
        "SPEED",
        15.f,
        168.f
    );

    lunarAddButton(
        parent,
        "SPEED: OFF",
        235.f,
        168.f,
        [](CCMenuItemSpriteExtra* item) {
            LunarState::speedEnabled =
                !LunarState::speedEnabled;

            lunarSetButtonText(
                item,
                LunarState::speedEnabled
                    ? "SPEED: ON"
                    : "SPEED: OFF"
            );
        }
    );

    auto speedSlider = LunarSlider::create(
        0.5f,
        3.f,
        1.f,
        [](float value) {
            LunarState::speed = value;
        }
    );

    speedSlider->setPosition({15.f, 140.f});
    parent->addChild(speedSlider);

    // JUMP POWER

    lunarAddText(
        parent,
        "JUMP POWER",
        15.f,
        108.f
    );

    lunarAddButton(
        parent,
        "JUMP: OFF",
        235.f,
        108.f,
        [](CCMenuItemSpriteExtra* item) {
            LunarState::jumpEnabled =
                !LunarState::jumpEnabled;

            lunarSetButtonText(
                item,
                LunarState::jumpEnabled
                    ? "JUMP: ON"
                    : "JUMP: OFF"
            );
        }
    );

    auto jumpSlider = LunarSlider::create(
        0.5f,
        3.f,
        1.f,
        [](float value) {
            LunarState::jumpPower = value;
        }
    );

    jumpSlider->setPosition({15.f, 80.f});
    parent->addChild(jumpSlider);

    // INVISIBLE FAKE

    lunarAddButton(
        parent,
        "INVISIBLE: OFF",
        235.f,
        48.f,
        [](CCMenuItemSpriteExtra* item) {
            LunarState::invisible =
                !LunarState::invisible;

            lunarSetButtonText(
                item,
                LunarState::invisible
                    ? "INVISIBLE: ON"
                    : "INVISIBLE: OFF"
            );
        }
    );

    // AUTOCLICK

    lunarAddButton(
        parent,
        "AUTOCLICK: OFF",
        235.f,
        12.f,
        [](CCMenuItemSpriteExtra* item) {
            LunarState::autoClick =
                !LunarState::autoClick;

            lunarSetButtonText(
                item,
                LunarState::autoClick
                    ? "AUTOCLICK: ON"
                    : "AUTOCLICK: OFF"
            );
        }
    );

    lunarAddText(
        parent,
        "CPS",
        15.f,
        12.f
    );

    auto cpsSlider = LunarSlider::create(
        1.f,
        30.f,
        10.f,
        [](float value) {
            LunarState::cps = value;
        }
    );

    cpsSlider->setPosition({15.f, -15.f});
    parent->addChild(cpsSlider);
}

// ============================================================
// MENU TABS
// ============================================================

static void lunarOpenTab(int tab);

static void lunarClose() {
    LunarState::menuOpen = false;

    if (LunarState::panel) {
        LunarState::panel->removeFromParentAndCleanup(true);

        LunarState::panel = nullptr;
        LunarState::content = nullptr;
    }
}

static void lunarOpen() {
    if (LunarState::menuOpen) return;

    auto scene = CCDirector::sharedDirector()
        ->getRunningScene();

    if (!scene) return;

    LunarState::menuOpen = true;

    auto winSize = CCDirector::sharedDirector()
        ->getWinSize();

    auto panel = CCLayerColor::create(
        {12, 16, 27, 245},
        440.f,
        300.f
    );

    if (!panel) {
        LunarState::menuOpen = false;
        return;
    }

    panel->setPosition({
        (winSize.width - 440.f) / 2.f,
        (winSize.height - 300.f) / 2.f
    });

    scene->addChild(panel, 999);

    LunarState::panel = panel;

    // HEADER

    auto header = CCLayerColor::create(
        {35, 65, 115, 255},
        440.f,
        38.f
    );

    header->setPosition({0.f, 262.f});
    panel->addChild(header);

    auto title = lunarLabel("LUNAR MENU", 0.55f);

    title->setPosition({220.f, 19.f});
    header->addChild(title);

    // CLOSE BUTTON

    lunarAddButton(
        panel,
        "X",
        420.f,
        280.f,
        [](CCMenuItemSpriteExtra*) {
            lunarClose();
        }
    );

    // LEFT SIDEBAR

    auto sidebar = CCLayerColor::create(
        {20, 27, 43, 255},
        105.f,
        260.f
    );

    sidebar->setPosition({0.f, 0.f});
    panel->addChild(sidebar);

    lunarAddButton(
        sidebar,
        "PLAYER",
        52.f,
        220.f,
        [](CCMenuItemSpriteExtra*) {
            lunarOpenTab(0);
        }
    );

    lunarAddButton(
        sidebar,
        "VISUAL",
        52.f,
        175.f,
        [](CCMenuItemSpriteExtra*) {
            lunarOpenTab(1);
        }
    );

    lunarAddButton(
        sidebar,
        "MISC",
        52.f,
        130.f,
        [](CCMenuItemSpriteExtra*) {
            lunarOpenTab(2);
        }
    );

    // CONTENT

    auto content = CCNode::create();

    content->setPosition({105.f, 0.f});
    panel->addChild(content);

    LunarState::content = content;

    lunarOpenTab(0);
}

static void lunarOpenTab(int tab) {
    LunarState::currentTab = tab;

    if (!LunarState::content) return;

    LunarState::content
        ->removeAllChildrenWithCleanup(true);

    if (tab == 0) {
        lunarBuildPlayerTab(
            LunarState::content
        );
    }

    else if (tab == 1) {
        lunarAddText(
            LunarState::content,
            "VISUAL SETTINGS",
            15.f,
            230.f,
            0.55f
        );

        lunarAddText(
            LunarState::content,
            "Lunar Visual",
            15.f,
            195.f
        );
    }

    else {
        lunarAddText(
            LunarState::content,
            "MISC SETTINGS",
            15.f,
            230.f,
            0.55f
        );

        lunarAddText(
            LunarState::content,
            "Lunar Misc",
            15.f,
            195.f
        );
    }
}

// ============================================================
// FLOATING BUTTON
// ============================================================

class LunarFloatingLayer : public CCLayer {
protected:
    CCNode* m_button = nullptr;

    CCPoint m_touchStart;
    CCPoint m_buttonStart;

    bool m_dragging = false;

public:
    static LunarFloatingLayer* create() {
        auto ret = new LunarFloatingLayer();

        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        auto bg = CCLayerColor::create(
            {30, 105, 220, 255},
            48.f,
            48.f
        );

        if (!bg) return false;

        auto label = lunarLabel("L", 0.8f);

        label->setPosition({24.f, 24.f});
        bg->addChild(label);

        m_button = bg;
        m_button->setPosition({35.f, 120.f});

        addChild(m_button);

        LunarState::floatingButton = m_button;

        return true;
    }

    bool ccTouchBegan(
        CCTouch* touch,
        CCEvent*
    ) override {
        auto pos = m_button->convertToNodeSpace(
            touch->getLocation()
        );

        if (pos.x < 0.f || pos.x > 48.f ||
            pos.y < 0.f || pos.y > 48.f) {
            return false;
        }

        m_touchStart = touch->getLocation();
        m_buttonStart = m_button->getPosition();

        m_dragging = false;

        return true;
    }

    void ccTouchMoved(
        CCTouch* touch,
        CCEvent*
    ) override {
        auto current = touch->getLocation();

        float dx = current.x - m_touchStart.x;
        float dy = current.y - m_touchStart.y;

        if (std::abs(dx) > 5.f || std::abs(dy) > 5.f) {
            m_dragging = true;
        }

        if (!m_dragging) return;

        auto size = CCDirector::sharedDirector()
            ->getWinSize();

        float x = std::clamp(
            m_buttonStart.x + dx,
            24.f,
            size.width - 24.f
        );

        float y = std::clamp(
            m_buttonStart.y + dy,
            24.f,
            size.height - 24.f
        );

        m_button->setPosition({x, y});
    }

    void ccTouchEnded(
        CCTouch*,
        CCEvent*
    ) override {
        if (m_dragging) return;

        if (LunarState::menuOpen) {
            lunarClose();
        }
        else {
            lunarOpen();
        }
    }

    void onEnter() override {
        CCLayer::onEnter();

        CCDirector::sharedDirector()
            ->getTouchDispatcher()
            ->addTargetedDelegate(this, -600, true);
    }

    void onExit() override {
        CCDirector::sharedDirector()
            ->getTouchDispatcher()
            ->removeDelegate(this);

        CCLayer::onExit();
    }
};

// ============================================================
// RUNTIME
// ============================================================

class LunarRuntime {
public:
    static inline bool installed = false;

    static void install(CCNode* scene) {
        if (!scene || installed) return;

        auto floating = LunarFloatingLayer::create();

        if (!floating) return;

        scene->addChild(floating, 1000);

        installed = true;
    }

    static void reset() {
        installed = false;
    }
};

// ============================================================
// MENU LAYER HOOK
// ============================================================

class $modify(LunarMenuLayer, MenuLayer) {
    bool init() override {
        if (!MenuLayer::init()) {
            return false;
        }

        LunarRuntime::reset();
        LunarRuntime::install(this);

        return true;
    }
};

// ============================================================
// PLAY LAYER HOOK
// ============================================================

class $modify(LunarPlayLayer, PlayLayer) {
    bool init(
        GJGameLevel* level,
        bool dontCreateObjects
    ) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        LunarRuntime::reset();
        LunarRuntime::install(this);

        return true;
    }
};

// ============================================================
// PLAYER HOOK
// ============================================================

class $modify(LunarPlayerObject, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);

        // Fake Invisible

        if (LunarState::invisible) {
            this->setVisible(false);
        }
        else {
            this->setVisible(true);
        }
    }
};
