
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <algorithm>
#include <string>

using namespace geode::prelude;

// =====================================================
// LUNAR STATE
// =====================================================

struct LunarState {
    static inline bool loaded = false;

    static inline int currentTab = 0;

    static inline bool noclip = false;
    static inline bool speed = false;
    static inline bool infiniteJump = false;
    static inline bool jumpPower = false;
    static inline bool invisible = false;
    static inline bool autoClick = false;
    static inline bool showStats = false;

    static inline float speedValue = 1.5f;
    static inline float jumpValue = 1.5f;

    static inline int cps = 0;

    static void load() {
        if (loaded)
            return;

        auto mod = Mod::get();

        noclip = mod->getSavedValue<bool>("noclip", false);
        speed = mod->getSavedValue<bool>("speed", false);
        infiniteJump = mod->getSavedValue<bool>("infinite-jump", false);
        jumpPower = mod->getSavedValue<bool>("jump-power", false);
        invisible = mod->getSavedValue<bool>("invisible", false);
        autoClick = mod->getSavedValue<bool>("auto-click", false);
        showStats = mod->getSavedValue<bool>("show-stats", false);

        speedValue = mod->getSavedValue<float>("speed-value", 1.5f);
        jumpValue = mod->getSavedValue<float>("jump-value", 1.5f);

        speedValue = std::clamp(speedValue, 0.5f, 5.f);
        jumpValue = std::clamp(jumpValue, 1.f, 3.f);

        loaded = true;
    }

    static void save() {
        auto mod = Mod::get();

        mod->setSavedValue("noclip", noclip);
        mod->setSavedValue("speed", speed);
        mod->setSavedValue("infinite-jump", infiniteJump);
        mod->setSavedValue("jump-power", jumpPower);
        mod->setSavedValue("invisible", invisible);
        mod->setSavedValue("auto-click", autoClick);
        mod->setSavedValue("show-stats", showStats);

        mod->setSavedValue("speed-value", speedValue);
        mod->setSavedValue("jump-value", jumpValue);
    }
};

// =====================================================
// LUNAR UI
// Native Geometry Dash button style
// =====================================================

class LunarUI : public CCLayer {
protected:
    CCSprite* m_panel = nullptr;
    CCMenu* m_contentMenu = nullptr;
    CCMenu* m_tabMenu = nullptr;

    bool init() {
        if (!CCLayer::init())
            return false;

        LunarState::load();

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // ---------------------------------------------
        // PANEL BACKGROUND
        // ---------------------------------------------

        m_panel = CCSprite::createWithSpriteFrameName(
            "GJ_square01.png"
        );

        if (!m_panel)
            return false;

        m_panel->setPosition(
            ccp(winSize.width / 2.f, winSize.height / 2.f)
        );

        m_panel->setScaleX(1.75f);
        m_panel->setScaleY(1.35f);

        this->addChild(m_panel);

        // ---------------------------------------------
        // TITLE
        // ---------------------------------------------

        auto title = CCLabelBMFont::create(
            "LUNAR MENU",
            "goldFont.fnt"
        );

        if (title) {
            title->setScale(0.75f);
            title->setPosition(ccp(0.f, 105.f));
            m_panel->addChild(title);
        }

        // ---------------------------------------------
        // CLOSE BUTTON
        // ---------------------------------------------

        auto closeSprite = CCSprite::createWithSpriteFrameName(
            "GJ_closeBtn_001.png"
        );

        if (closeSprite) {
            auto closeButton = CCMenuItemSpriteExtra::create(
                closeSprite,
                this,
                menu_selector(LunarUI::onClose)
            );

            auto closeMenu = CCMenu::create();
            closeMenu->addChild(closeButton);
            closeMenu->setPosition(ccp(145.f, 95.f));

            m_panel->addChild(closeMenu);
        }

        // ---------------------------------------------
        // TABS
        // ---------------------------------------------

        buildTabs();
        refreshContent();

        // Panel starts closed
        m_panel->setVisible(false);

        // ---------------------------------------------
        // OPEN BUTTON
        // ---------------------------------------------

        auto openSprite = ButtonSprite::create(
            "LUNAR",
            "goldFont.fnt",
            "GJ_button_04.png",
            0.7f
        );

        if (openSprite) {
            auto openButton = CCMenuItemSpriteExtra::create(
                openSprite,
                this,
                menu_selector(LunarUI::onOpen)
            );

            auto openMenu = CCMenu::create();
            openMenu->addChild(openButton);
            openMenu->setPosition(ccp(65.f, 45.f));

            this->addChild(openMenu, 100);
        }

        return true;
    }

    // =================================================
    // CREATE GD BUTTON
    // =================================================

    CCMenuItemSpriteExtra* createButton(
        const std::string& text,
        SEL_MenuHandler callback,
        int tag,
        const char* texture = "GJ_button_05.png"
    ) {
        auto sprite = ButtonSprite::create(
            text.c_str(),
            "goldFont.fnt",
            texture,
            0.65f
        );

        if (!sprite)
            return nullptr;

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            callback
        );

        if (!button)
            return nullptr;

        button->setTag(tag);

        return button;
    }

    // =================================================
    // TABS
    // =================================================

    void buildTabs() {
        if (m_tabMenu) {
            m_tabMenu->removeFromParent();
            m_tabMenu = nullptr;
        }

        m_tabMenu = CCMenu::create();
        m_tabMenu->setPosition(ccp(0.f, 0.f));

        const char* names[] = {
            "PLAYER",
            "VISUAL",
            "SUPPORT"
        };

        for (int i = 0; i < 3; i++) {
            auto button = createButton(
                names[i],
                menu_selector(LunarUI::onTab),
                i,
                i == LunarState::currentTab
                    ? "GJ_button_01.png"
                    : "GJ_button_05.png"
            );

            if (!button)
                continue;

            button->setPosition(
                ccp(-105.f, 55.f - (i * 48.f))
            );

            m_tabMenu->addChild(button);
        }

        m_panel->addChild(m_tabMenu);
    }

    // =================================================
    // OPTIONS
    // =================================================

    void addOption(
        const std::string& text,
        SEL_MenuHandler callback,
        int tag,
        float y,
        bool enabled
    ) {
        auto button = createButton(
            text,
            callback,
            tag,
            enabled
                ? "GJ_button_01.png"
                : "GJ_button_05.png"
        );

        if (!button)
            return;

        button->setPosition(ccp(55.f, y));

        m_contentMenu->addChild(button);
    }

    void addAction(
        const std::string& text,
        SEL_MenuHandler callback,
        float y
    ) {
        auto button = createButton(
            text,
            callback,
            0,
            "GJ_button_02.png"
        );

        if (!button)
            return;

        button->setPosition(ccp(55.f, y));

        m_contentMenu->addChild(button);
    }

    // =================================================
    // REFRESH
    // =================================================

    void refreshContent() {
        if (m_contentMenu) {
            m_contentMenu->removeFromParent();
            m_contentMenu = nullptr;
        }

        if (m_tabMenu) {
            m_tabMenu->removeFromParent();
            m_tabMenu = nullptr;
        }

        buildTabs();

        m_contentMenu = CCMenu::create();
        m_contentMenu->setPosition(ccp(0.f, 0.f));

        // =============================================
        // PLAYER
        // =============================================

        if (LunarState::currentTab == 0) {
            addOption(
                std::string("Noclip: ") +
                    (LunarState::noclip ? "ON" : "OFF"),
                menu_selector(LunarUI::onNoclip),
                0,
                65.f,
                LunarState::noclip
            );

            addOption(
                std::string("Speed: ") +
                    (LunarState::speed ? "ON" : "OFF"),
                menu_selector(LunarUI::onSpeed),
                0,
                30.f,
                LunarState::speed
            );

            addAction(
                "Speed -",
                menu_selector(LunarUI::onSpeedMinus),
                -5.f
            );

            addAction(
                "Speed +",
                menu_selector(LunarUI::onSpeedPlus),
                -35.f
            );

            addOption(
                std::string("Infinite Jump: ") +
                    (LunarState::infiniteJump ? "ON" : "OFF"),
                menu_selector(LunarUI::onInfiniteJump),
                0,
                -65.f,
                LunarState::infiniteJump
            );

            addOption(
                std::string("Jump Power: ") +
                    (LunarState::jumpPower ? "ON" : "OFF"),
                menu_selector(LunarUI::onJumpPower),
                0,
                -95.f,
                LunarState::jumpPower
            );
        }

        // =============================================
        // VISUAL
        // =============================================

        else if (LunarState::currentTab == 1) {
            addOption(
                std::string("Invisible: ") +
                    (LunarState::invisible ? "ON" : "OFF"),
                menu_selector(LunarUI::onInvisible),
                0,
                55.f,
                LunarState::invisible
            );

            addOption(
                std::string("Auto Click: ") +
                    (LunarState::autoClick ? "ON" : "OFF"),
                menu_selector(LunarUI::onAutoClick),
                0,
                15.f,
                LunarState::autoClick
            );

            addOption(
                std::string("FPS / CPS: ") +
                    (LunarState::showStats ? "ON" : "OFF"),
                menu_selector(LunarUI::onStats),
                0,
                -25.f,
                LunarState::showStats
            );
        }

        // =============================================
        // SUPPORT
        // =============================================

        else {
            addAction(
                "Lunar Menu",
                menu_selector(LunarUI::onAbout),
                40.f
            );

            addAction(
                "Suggestions",
                menu_selector(LunarUI::onAbout),
                0.f
            );

            addAction(
                "Report Bugs",
                menu_selector(LunarUI::onAbout),
                -40.f
            );
        }

        m_panel->addChild(m_contentMenu);
    }

    void updateAndRefresh() {
        LunarState::save();
        refreshContent();
    }

    // =================================================
    // CALLBACKS
    // =================================================

    void onOpen(CCObject*) {
        m_panel->setVisible(true);
        refreshContent();
    }

    void onClose(CCObject*) {
        m_panel->setVisible(false);
    }

    void onTab(CCObject* sender) {
        auto item = static_cast<CCMenuItem*>(sender);

        LunarState::currentTab = item->getTag();

        refreshContent();
    }

    void onNoclip(CCObject*) {
        LunarState::noclip = !LunarState::noclip;
        updateAndRefresh();
    }

    void onSpeed(CCObject*) {
        LunarState::speed = !LunarState::speed;
        updateAndRefresh();
    }

    void onSpeedMinus(CCObject*) {
        LunarState::speedValue = std::max(
            0.5f,
            LunarState::speedValue - 0.25f
        );

        updateAndRefresh();
    }

    void onSpeedPlus(CCObject*) {
        LunarState::speedValue = std::min(
            5.f,
            LunarState::speedValue + 0.25f
        );

        updateAndRefresh();
    }

    void onInfiniteJump(CCObject*) {
        LunarState::infiniteJump = !LunarState::infiniteJump;
        updateAndRefresh();
    }

    void onJumpPower(CCObject*) {
        LunarState::jumpPower = !LunarState::jumpPower;
        updateAndRefresh();
    }

    void onInvisible(CCObject*) {
        LunarState::invisible = !LunarState::invisible;
        updateAndRefresh();
    }

    void onAutoClick(CCObject*) {
        LunarState::autoClick = !LunarState::autoClick;
        updateAndRefresh();
    }

    void onStats(CCObject*) {
        LunarState::showStats = !LunarState::showStats;
        updateAndRefresh();
    }

    void onAbout(CCObject*) {
        FLAlertLayer::create(
            "Lunar Menu",
            "Lunar Menu for Geometry Dash.",
            "OK"
        )->show();
    }

public:
    static LunarUI* create() {
        auto ret = new LunarUI();

        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// =====================================================
// PLAY LAYER
// =====================================================

class $modify(LunarPlayLayer, PlayLayer) {
    struct Fields {
        LunarUI* ui = nullptr;

        CCLabelBMFont* statsLabel = nullptr;

        float fpsTimer = 0.f;
        int frameCount = 0;
        int fps = 0;

        float cpsTimer = 0.f;
        int cpsCount = 0;

        float autoClickTimer = 0.f;
    };

    bool init(GJGameLevel* level, bool useReplay) {
        if (!PlayLayer::init(level, useReplay))
            return false;

        LunarState::load();

        auto ui = LunarUI::create();

        if (ui) {
            this->addChild(ui, 999);
            m_fields->ui = ui;
        }

        auto stats = CCLabelBMFont::create(
            "FPS: 0 | CPS: 0",
            "bigFont.fnt"
        );

        if (stats) {
            stats->setScale(0.35f);
            stats->setAnchorPoint(ccp(0.f, 1.f));

            stats->setPosition(
                ccp(
                    10.f,
                    CCDirector::sharedDirector()
                        ->getWinSize().height - 10.f
                )
            );

            this->addChild(stats, 1000);
            m_fields->statsLabel = stats;
        }

        if (m_fields->statsLabel) {
            m_fields->statsLabel->setVisible(
                LunarState::showStats
            );
        }

        return true;
    }

    void destroyPlayer(
        PlayerObject* player,
        GameObject* object
    ) {
        if (LunarState::noclip)
            return;

        PlayLayer::destroyPlayer(player, object);
    }

    void update(float dt) {
        PlayLayer::update(dt);

        // FPS
        m_fields->fpsTimer += dt;
        m_fields->frameCount++;

        // CPS
        m_fields->cpsTimer += dt;

        if (m_fields->fpsTimer >= 1.f) {
            m_fields->fps = m_fields->frameCount;
            m_fields->frameCount = 0;
            m_fields->fpsTimer = 0.f;
        }

        if (m_fields->cpsTimer >= 1.f) {
            LunarState::cps = m_fields->cpsCount;
            m_fields->cpsCount = 0;
            m_fields->cpsTimer = 0.f;
        }

        if (m_fields->statsLabel) {
            m_fields->statsLabel->setVisible(
                LunarState::showStats
            );

            if (LunarState::showStats) {
                auto text =
                    "FPS: " + std::to_string(m_fields->fps) +
                    " | CPS: " + std::to_string(LunarState::cps);

                m_fields->statsLabel->setString(text.c_str());
            }
        }

        // AUTO CLICK
        if (LunarState::autoClick) {
            m_fields->autoClickTimer += dt;

            if (m_fields->autoClickTimer >= 0.12f) {
                m_fields->autoClickTimer = 0.f;

                if (m_player1) {
                    m_player1->pushButton(
                        PlayerButton::Jump
                    );

                    m_player1->releaseButton(
                        PlayerButton::Jump
                    );
                }
            }
        }
        else {
            m_fields->autoClickTimer = 0.f;
        }
    }

    void countClick() {
        m_fields->cpsCount++;
    }
};

// =====================================================
// PLAYER OBJECT
// =====================================================

class $modify(LunarPlayer, PlayerObject) {
    struct Fields {
        bool speedCaptured = false;
        bool opacityCaptured = false;

        float originalSpeed = 1.f;
        GLubyte originalOpacity = 255;
    };

    void update(float dt) {
        PlayerObject::update(dt);

        // SPEED
        if (LunarState::speed) {
            if (!m_fields->speedCaptured) {
                m_fields->originalSpeed = m_speedMultiplier;
                m_fields->speedCaptured = true;
            }

            m_speedMultiplier =
                m_fields->originalSpeed *
                LunarState::speedValue;
        }
        else if (m_fields->speedCaptured) {
            m_speedMultiplier = m_fields->originalSpeed;
            m_fields->speedCaptured = false;
        }

        // FAKE INVISIBLE
        if (LunarState::invisible) {
            if (!m_fields->opacityCaptured) {
                m_fields->originalOpacity = this->getOpacity();
                m_fields->opacityCaptured = true;
            }

            this->setOpacity(0);
        }
        else if (m_fields->opacityCaptured) {
            this->setOpacity(m_fields->originalOpacity);
            m_fields->opacityCaptured = false;
        }
    }

    bool pushButton(PlayerButton button) {
        bool result = PlayerObject::pushButton(button);

        if (button != PlayerButton::Jump)
            return result;

        // INFINITE JUMP
        if (LunarState::infiniteJump) {
            m_yVelocity = std::max<double>(
                m_yVelocity,
                10.0
            );
        }

        // JUMP POWER
        if (LunarState::jumpPower) {
            m_yVelocity *= static_cast<double>(
                LunarState::jumpValue
            );
        }

        return result;
    }
};

// =====================================================
// MAIN MENU
// =====================================================

class $modify(LunarMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init())
            return false;

        LunarState::load();

        auto ui = LunarUI::create();

        if (ui) {
            this->addChild(ui, 999);
        }

        return true;
    }
};
