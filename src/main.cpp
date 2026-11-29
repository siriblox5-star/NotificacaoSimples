
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <algorithm>
#include <string>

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
    static inline int cps = 10;
};

// ============================================================
// LUNAR POPUP - NATIVE GEODE / GD STYLE
// ============================================================

class LunarPopup : public geode::Popup {
protected:
    CCNode* m_content = nullptr;

    bool init(float width, float height) {
        if (!Popup::init(width, height))
            return false;

        this->setTitle("Lunar Menu");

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
        menu->setPosition({0.f, 0.f});

        item->setPosition({x, y});
        menu->addChild(item);

        parent->addChild(menu);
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

        if (m_content) {
            m_mainLayer->addChild(m_content);
        }
    }

    void showTab(int tab) {
        clearContent();

        if (!m_content)
            return;

        if (tab == 0)
            buildPlayer();

        if (tab == 1)
            buildVisual();

        if (tab == 2)
            buildMisc();
    }

    // --------------------------------------------------------
    // PLAYER
    // --------------------------------------------------------

    void buildPlayer() {
        addLabel(
            m_content,
            "PLAYER",
            135.f,
            170.f,
            0.55f
        );

        addButton(
            m_content,
            LunarState::noclip ? "Noclip: ON" : "Noclip: OFF",
            220.f,
            140.f,
            menu_selector(LunarPopup::onNoclip)
        );

        addButton(
            m_content,
            LunarState::speedEnabled ? "Speed: ON" : "Speed: OFF",
            220.f,
            105.f,
            menu_selector(LunarPopup::onSpeed)
        );

        addLabel(
            m_content,
            ("Speed: " + std::to_string(LunarState::speed)).c_str(),
            135.f,
            78.f
        );

        addButton(
            m_content,
            "-",
            285.f,
            78.f,
            menu_selector(LunarPopup::onSpeedMinus)
        );

        addButton(
            m_content,
            "+",
            330.f,
            78.f,
            menu_selector(LunarPopup::onSpeedPlus)
        );

        addButton(
            m_content,
            LunarState::jumpEnabled ? "Jump Power: ON" : "Jump Power: OFF",
            220.f,
            43.f,
            menu_selector(LunarPopup::onJump)
        );

        addLabel(
            m_content,
            ("Power: " + std::to_string(LunarState::jumpPower)).c_str(),
            135.f,
            15.f
        );

        addButton(
            m_content,
            "-",
            285.f,
            15.f,
            menu_selector(LunarPopup::onJumpMinus)
        );

        addButton(
            m_content,
            "+",
            330.f,
            15.f,
            menu_selector(LunarPopup::onJumpPlus)
        );
    }

    // --------------------------------------------------------
    // VISUAL
    // --------------------------------------------------------

    void buildVisual() {
        addLabel(
            m_content,
            "VISUAL",
            135.f,
            170.f,
            0.55f
        );

        addButton(
            m_content,
            LunarState::invisible
                ? "Invisible: ON"
                : "Invisible: OFF",
            220.f,
            130.f,
            menu_selector(LunarPopup::onInvisible)
        );
    }

    // --------------------------------------------------------
    // MISC
    // --------------------------------------------------------

    void buildMisc() {
        addLabel(
            m_content,
            "MISC",
            135.f,
            170.f,
            0.55f
        );

        addButton(
            m_content,
            LunarState::autoClick
                ? "AutoClick: ON"
                : "AutoClick: OFF",
            220.f,
            125.f,
            menu_selector(LunarPopup::onAutoClick)
        );

        addLabel(
            m_content,
            ("CPS: " + std::to_string(LunarState::cps)).c_str(),
            135.f,
            80.f
        );

        addButton(
            m_content,
            "-",
            285.f,
            80.f,
            menu_selector(LunarPopup::onCPSMinus)
        );

        addButton(
            m_content,
            "+",
            330.f,
            80.f,
            menu_selector(LunarPopup::onCPSPlus)
        );
    }

    // --------------------------------------------------------
    // TAB CALLBACKS
    // --------------------------------------------------------

    void onPlayer(CCObject*) {
        showTab(0);
    }

    void onVisual(CCObject*) {
        showTab(1);
    }

    void onMisc(CCObject*) {
        showTab(2);
    }

    // --------------------------------------------------------
    // PLAYER CALLBACKS
    // --------------------------------------------------------

    void onNoclip(CCObject*) {
        LunarState::noclip = !LunarState::noclip;
        showTab(0);
    }

    void onSpeed(CCObject*) {
        LunarState::speedEnabled =
            !LunarState::speedEnabled;

        showTab(0);
    }

    void onSpeedMinus(CCObject*) {
        LunarState::speed = std::max(
            0.5f,
            LunarState::speed - 0.1f
        );

        showTab(0);
    }

    void onSpeedPlus(CCObject*) {
        LunarState::speed = std::min(
            3.0f,
            LunarState::speed + 0.1f
        );

        showTab(0);
    }

    void onJump(CCObject*) {
        LunarState::jumpEnabled =
            !LunarState::jumpEnabled;

        showTab(0);
    }

    void onJumpMinus(CCObject*) {
        LunarState::jumpPower = std::max(
            0.5f,
            LunarState::jumpPower - 0.1f
        );

        showTab(0);
    }

    void onJumpPlus(CCObject*) {
        LunarState::jumpPower = std::min(
            3.0f,
            LunarState::jumpPower + 0.1f
        );

        showTab(0);
    }

    // --------------------------------------------------------
    // VISUAL CALLBACKS
    // --------------------------------------------------------

    void onInvisible(CCObject*) {
        LunarState::invisible =
            !LunarState::invisible;

        showTab(1);
    }

    // --------------------------------------------------------
    // MISC CALLBACKS
    // --------------------------------------------------------

    void onAutoClick(CCObject*) {
        LunarState::autoClick =
            !LunarState::autoClick;

        showTab(2);
    }

    void onCPSMinus(CCObject*) {
        LunarState::cps = std::max(
            1,
            LunarState::cps - 1
        );

        showTab(2);
    }

    void onCPSPlus(CCObject*) {
        LunarState::cps = std::min(
            30,
            LunarState::cps + 1
        );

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
// OPEN MENU BUTTON
// ============================================================

static void lunarOpenMenu() {
    auto popup = LunarPopup::create();

    if (popup)
        popup->show();
}

static void lunarAddFloatingButton(CCNode* layer) {
    if (!layer)
        return;

    auto sprite = ButtonSprite::create("L");

    if (!sprite)
        return;

    auto button = CCMenuItemSpriteExtra::create(
        sprite,
        layer,
        menu_selector(MenuLayer::onMoreGames)
    );

    // The button is attached separately below.
    // Its callback is replaced by the Lunar callback class.
    if (!button)
        return;

    button->setID("lunar-open-button");

    auto menu = CCMenu::create();
    menu->setID("lunar-floating-menu");

    menu->addChild(button);
    menu->setPosition({45.f, 100.f});

    layer->addChild(menu, 1000);
}

// ============================================================
// MENU LAYER
// ============================================================

class $modify(LunarMenuLayer, MenuLayer) {
    bool init() override {
        if (!MenuLayer::init())
            return false;

        return true;
    }

    void onLunarOpen(CCObject*) {
        lunarOpenMenu();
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

        return true;
    }
};

// ============================================================
// PLAYER OBJECT
// ============================================================

class $modify(LunarPlayerObject, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);

        if (LunarState::invisible) {
            this->setVisible(false);
        }
    }
};
