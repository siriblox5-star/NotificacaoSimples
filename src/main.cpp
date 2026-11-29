
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <algorithm>
#include <cmath>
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

    static void load() {
        if (loaded) return;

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
// =====================================================

class LunarUI : public CCLayer {
protected:
    CCLayerColor* m_panel = nullptr;
    CCMenu* m_contentMenu = nullptr;
    CCMenu* m_tabMenu = nullptr;

    bool init() {
        if (!CCLayer::init())
            return false;

        LunarState::load();

        m_panel = CCLayerColor::create(
            ccc4(18, 18, 30, 235),
            320.f,
            220.f
        );

        if (!m_panel)
            return false;

        m_panel->setAnchorPoint(ccp(0.f, 0.f));
        m_panel->setPosition(ccp(0.f, 0.f));
        this->addChild(m_panel);

        auto title = CCLabelBMFont::create(
            "LUNAR MENU",
            "bigFont.fnt"
        );

        if (title) {
            title->setScale(0.65f);
            title->setPosition(ccp(160.f, 200.f));
            m_panel->addChild(title);
        }

        buildTabs();
        refreshContent();

        auto closeLabel = CCLabelBMFont::create(
            "X",
            "bigFont.fnt"
        );

        if (closeLabel) {
            auto closeButton = CCMenuItemLabel::create(
                closeLabel,
                this,
                menu_selector(LunarUI::onClose)
            );

            auto closeMenu = CCMenu::create();

            closeMenu->addChild(closeButton);
            closeMenu->setPosition(ccp(300.f, 202.f));

            m_panel->addChild(closeMenu);
        }

        return true;
    }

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
            auto label = CCLabelBMFont::create(
                names[i],
                "bigFont.fnt"
            );

            if (!label)
                continue;

            label->setScale(0.42f);

            auto item = CCMenuItemLabel::create(
                label,
                this,
                menu_selector(LunarUI::onTab)
            );

            if (!item)
                continue;

            item->setTag(i);
            item->setPosition(
                ccp(48.f, 165.f - (i * 48.f))
            );

            m_tabMenu->addChild(item);
        }

        m_panel->addChild(m_tabMenu);
    }

    void addOption(
        const std::string& text,
        SEL_MenuHandler callback,
        int tag,
        float y
    ) {
        auto label = CCLabelBMFont::create(
            text.c_str(),
            "bigFont.fnt"
        );

        if (!label)
            return;

        label->setScale(0.43f);

        auto item = CCMenuItemLabel::create(
            label,
            this,
            callback
        );

        if (!item)
            return;

        item->setTag(tag);
        item->setPosition(ccp(195.f, y));

        m_contentMenu->addChild(item);
    }

    void refreshContent() {
        if (m_contentMenu) {
            m_contentMenu->removeFromParent();
            m_contentMenu = nullptr;
        }

        m_contentMenu = CCMenu::create();
        m_contentMenu->setPosition(ccp(0.f, 0.f));

        if (LunarState::currentTab == 0) {
            addOption(
                std::string("Noclip: ") +
                    (LunarState::noclip ? "ON" : "OFF"),
                menu_selector(LunarUI::onNoclip),
                0,
                165.f
            );

            addOption(
                std::string("Speed: ") +
                    (LunarState::speed ? "ON" : "OFF"),
                menu_selector(LunarUI::onSpeed),
                0,
                135.f
            );

            addOption(
                "Speed -",
                menu_selector(LunarUI::onSpeedMinus),
                0,
                105.f
            );

            addOption(
                "Speed +",
                menu_selector(LunarUI::onSpeedPlus),
                0,
                80.f
            );

            addOption(
                std::string("Infinite Jump: ") +
                    (LunarState::infiniteJump ? "ON" : "OFF"),
                menu_selector(LunarUI::onInfiniteJump),
                0,
                50.f
            );

            addOption(
                std::string("Jump Power: ") +
                    (LunarState::jumpPower ? "ON" : "OFF"),
                menu_selector(LunarUI::onJumpPower),
                0,
                20.f
            );
        }
        else if (LunarState::currentTab == 1) {
            addOption(
                std::string("Invisible Fake: ") +
                    (LunarState::invisible ? "ON" : "OFF"),
                menu_selector(LunarUI::onInvisible),
                0,
                155.f
            );

            addOption(
                std::string("Auto Click: ") +
                    (LunarState::autoClick ? "ON" : "OFF"),
                menu_selector(LunarUI::onAutoClick),
                0,
                115.f
            );

            addOption(
                std::string("FPS & CPS: ") +
                    (LunarState::showStats ? "ON" : "OFF"),
                menu_selector(LunarUI::onStats),
                0,
                75.f
            );
        }
        else {
            addOption(
                "Lunar Menu",
                menu_selector(LunarUI::onAbout),
                0,
                145.f
            );

            addOption(
                "Suggestions / Bugs",
                menu_selector(LunarUI::onAbout),
                0,
                105.f
            );
        }

        m_panel->addChild(m_contentMenu);
    }

    void updateAndRefresh() {
        LunarState::save();
        refreshContent();
    }

    void onClose(CCObject*) {
        this->setVisible(false);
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

        float autoClickTimer = 0.f;
    };

    bool init(GJGameLevel* level, bool useReplay) {
        if (!PlayLayer::init(level, useReplay))
            return false;

        LunarState::load();

        auto ui = LunarUI::create();

        if (ui) {
            ui->setPosition(ccp(12.f, 12.f));
            this->addChild(ui, 999);
            m_fields->ui = ui;
        }

        auto stats = CCLabelBMFont::create(
            "FPS: 0",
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

        if (m_fields->fpsTimer >= 1.f) {
            m_fields->fps = m_fields->frameCount;
            m_fields->frameCount = 0;
            m_fields->fpsTimer = 0.f;
        }

        if (m_fields->statsLabel) {
            m_fields->statsLabel->setVisible(
                LunarState::showStats
            );

            if (LunarState::showStats) {
                auto text = fmt::format(
                    "FPS: {}",
                    m_fields->fps
                );

                m_fields->statsLabel->setString(
                    text.c_str()
                );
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
            ui->setPosition(ccp(12.f, 12.f));
            this->addChild(ui, 999);
        }

        return true;
    }
};
