
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

// =====================================================
// LUNAR STATE / SAVE
// =====================================================

struct LunarState {
    static inline bool loaded = false;
    static inline bool menuOpen = false;

    // PLAYER
    static inline bool noclip = false;
    static inline bool speed = false;
    static inline bool jumpPower = false;
    static inline bool invisible = false;
    static inline bool autoClick = false;

    // VISUAL
    static inline bool showHitbox = false;
    static inline bool hitboxOnDeath = false;
    static inline bool menuLayout = false;
    static inline bool showStats = false;

    static inline float speedValue = 1.5f;
    static inline float jumpValue = 1.5f;

    static inline int clickCount = 0;

    static void load() {
        if (loaded) return;

        auto mod = Mod::get();

        noclip = mod->getSavedValue<bool>("noclip", false);
        speed = mod->getSavedValue<bool>("speed", false);
        jumpPower = mod->getSavedValue<bool>("jump-power", false);
        invisible = mod->getSavedValue<bool>("invisible", false);
        autoClick = mod->getSavedValue<bool>("auto-click", false);

        showHitbox = mod->getSavedValue<bool>("show-hitbox", false);
        hitboxOnDeath = mod->getSavedValue<bool>("hitbox-death", false);
        menuLayout = mod->getSavedValue<bool>("menu-layout", false);
        showStats = mod->getSavedValue<bool>("show-stats", false);

        speedValue = std::clamp(
            mod->getSavedValue<float>("speed-value", 1.5f),
            0.5f, 5.0f
        );

        jumpValue = std::clamp(
            mod->getSavedValue<float>("jump-value", 1.5f),
            1.0f, 3.0f
        );

        menuOpen = false;
        loaded = true;
    }

    static void save() {
        auto mod = Mod::get();

        mod->setSavedValue("noclip", noclip);
        mod->setSavedValue("speed", speed);
        mod->setSavedValue("jump-power", jumpPower);
        mod->setSavedValue("invisible", invisible);
        mod->setSavedValue("auto-click", autoClick);

        mod->setSavedValue("show-hitbox", showHitbox);
        mod->setSavedValue("hitbox-death", hitboxOnDeath);
        mod->setSavedValue("menu-layout", menuLayout);
        mod->setSavedValue("show-stats", showStats);

        mod->setSavedValue("speed-value", speedValue);
        mod->setSavedValue("jump-value", jumpValue);
    }
};

// =====================================================
// CALLBACKS
// =====================================================

struct LunarCallbacks {
    SEL_MenuHandler playerTab;
    SEL_MenuHandler visualTab;

    SEL_MenuHandler noclip;
    SEL_MenuHandler speed;
    SEL_MenuHandler jumpPower;
    SEL_MenuHandler invisible;
    SEL_MenuHandler autoClick;

    SEL_MenuHandler hitbox;
    SEL_MenuHandler hitboxDeath;
    SEL_MenuHandler menuLayout;
    SEL_MenuHandler stats;
};

// =====================================================
// LUNAR UI
// =====================================================

class LunarUI {
public:

    static CCLabelBMFont* makeLabel(
        const char* text,
        float scale
    ) {
        auto label = CCLabelBMFont::create(
            text, "bigFont.fnt"
        );

        if (label) {
            label->setScale(scale);
            label->setColor({255, 255, 255});
        }

        return label;
    }

    static CCMenuItemToggler* makeToggle(
        CCLayer* target,
        SEL_MenuHandler callback,
        bool enabled,
        CCPoint position,
        CCMenu* menu
    ) {
        auto toggle = CCMenuItemToggler::createWithStandardSprites(
            target, callback, 0.65f
        );

        if (!toggle) return nullptr;

        toggle->toggle(enabled);
        toggle->setPosition(position);
        menu->addChild(toggle);

        return toggle;
    }

    static CCNode* create(
        CCLayer* target,
        LunarCallbacks callbacks,
        CCNode*& playerPageOut,
        CCNode*& visualPageOut
    ) {
        auto root = CCNode::create();
        if (!root) return nullptr;

        root->setContentSize({340.f, 255.f});
        root->setVisible(false);

        // BACKGROUND

        auto bg = CCScale9Sprite::create("GJ_square02.png");

        if (bg) {
            bg->setContentSize({340.f, 255.f});
            bg->setPosition({170.f, 127.5f});
            root->addChild(bg);
        }

        // TITLE

        auto title = makeLabel("LUNAR MENU", 0.65f);

        if (title) {
            title->setPosition({190.f, 232.f});
            root->addChild(title);
        }

        auto separator = CCSprite::createWithSpriteFrameName(
            "GJ_line_001.png"
        );

        if (separator) {
            separator->setScaleX(0.9f);
            separator->setPosition({190.f, 215.f});
            root->addChild(separator);
        }

        // LEFT TABS

        auto tabs = CCMenu::create();
        tabs->setPosition({0.f, 0.f});
        root->addChild(tabs);

        auto playerText = makeLabel("PLAYER", 0.42f);
        auto visualText = makeLabel("VISUAL", 0.42f);

        if (playerText) {
            auto playerTab = CCMenuItemLabel::create(
                playerText,
                target,
                callbacks.playerTab
            );

            if (playerTab) {
                playerTab->setPosition({43.f, 164.f});
                tabs->addChild(playerTab);
            }
        }

        if (visualText) {
            auto visualTab = CCMenuItemLabel::create(
                visualText,
                target,
                callbacks.visualTab
            );

            if (visualTab) {
                visualTab->setPosition({43.f, 126.f});
                tabs->addChild(visualTab);
            }
        }

        // PLAYER PAGE

        auto playerPage = CCNode::create();

        if (!playerPage) return nullptr;

        playerPage->setPosition({0.f, 0.f});
        root->addChild(playerPage, 2);

        auto playerMenu = CCMenu::create();

        if (!playerMenu) return nullptr;

        playerMenu->setPosition({0.f, 0.f});
        playerPage->addChild(playerMenu);

        const char* playerNames[] = {
            "Noclip",
            "Speed",
            "Jump Power",
            "Invisible (Fake)",
            "Auto Click"
        };

        bool playerValues[] = {
            LunarState::noclip,
            LunarState::speed,
            LunarState::jumpPower,
            LunarState::invisible,
            LunarState::autoClick
        };

        SEL_MenuHandler playerCallbacks[] = {
            callbacks.noclip,
            callbacks.speed,
            callbacks.jumpPower,
            callbacks.invisible,
            callbacks.autoClick
        };

        for (int i = 0; i < 5; i++) {
            float y = 181.f - i * 34.f;

            auto label = makeLabel(playerNames[i], 0.42f);

            if (label) {
                label->setAnchorPoint({0.f, 0.5f});
                label->setPosition({100.f, y});
                playerPage->addChild(label);
            }

            makeToggle(
                target,
                playerCallbacks[i],
                playerValues[i],
                {295.f, y},
                playerMenu
            );
        }

        // VISUAL PAGE

        auto visualPage = CCNode::create();

        if (!visualPage) return nullptr;

        visualPage->setPosition({0.f, 0.f});
        visualPage->setVisible(false);
        root->addChild(visualPage, 2);

        auto visualMenu = CCMenu::create();

        if (!visualMenu) return nullptr;

        visualMenu->setPosition({0.f, 0.f});
        visualPage->addChild(visualMenu);

        const char* visualNames[] = {
            "Show Hitbox",
            "Hitbox When Dead",
            "Menu Layout",
            "Show FPS & CPS"
        };

        bool visualValues[] = {
            LunarState::showHitbox,
            LunarState::hitboxOnDeath,
            LunarState::menuLayout,
            LunarState::showStats
        };

        SEL_MenuHandler visualCallbacks[] = {
            callbacks.hitbox,
            callbacks.hitboxDeath,
            callbacks.menuLayout,
            callbacks.stats
        };

        for (int i = 0; i < 4; i++) {
            float y = 181.f - i * 38.f;

            auto label = makeLabel(visualNames[i], 0.39f);

            if (label) {
                label->setAnchorPoint({0.f, 0.5f});
                label->setPosition({100.f, y});
                visualPage->addChild(label);
            }

            makeToggle(
                target,
                visualCallbacks[i],
                visualValues[i],
                {295.f, y},
                visualMenu
            );
        }

        // RETURN PAGES

        playerPageOut = playerPage;
        visualPageOut = visualPage;

        return root;
    }
};

// =====================================================
// PLAY LAYER
// =====================================================

class $modify(LunarPlayLayer, PlayLayer) {

    struct Fields {
        CCNode* menuRoot = nullptr;

        CCNode* playerPage = nullptr;
        CCNode* visualPage = nullptr;

        CCDrawNode* hitboxDraw = nullptr;
        CCLabelBMFont* statsLabel = nullptr;

        bool autoJumpHeld = false;

        float fpsTimer = 0.f;
        int frameCount = 0;
    };

    bool init(
        GJGameLevel* level,
        bool dontCreateObjects
    ) {
        if (!PlayLayer::init(level, dontCreateObjects))
            return false;

        LunarState::load();

        auto win = CCDirector::sharedDirector()->getWinSize();

        // CALLBACKS

        LunarCallbacks callbacks {
            menu_selector(LunarPlayLayer::onPlayerTab),
            menu_selector(LunarPlayLayer::onVisualTab),

            menu_selector(LunarPlayLayer::onNoclip),
            menu_selector(LunarPlayLayer::onSpeed),
            menu_selector(LunarPlayLayer::onJumpPower),
            menu_selector(LunarPlayLayer::onInvisible),
            menu_selector(LunarPlayLayer::onAutoClick),

            menu_selector(LunarPlayLayer::onHitbox),
            menu_selector(LunarPlayLayer::onHitboxDeath),
            menu_selector(LunarPlayLayer::onMenuLayout),
            menu_selector(LunarPlayLayer::onStats)
        };

        // MENU

        m_fields->menuRoot = LunarUI::create(
            this,
            callbacks,
            m_fields->playerPage,
            m_fields->visualPage
        );

        if (m_fields->menuRoot) {
            m_fields->menuRoot->setPosition({
                win.width / 2.f - 170.f,
                win.height / 2.f - 127.f
            });

            m_fields->menuRoot->setScale(
                LunarState::menuLayout ? 0.85f : 1.f
            );

            addChild(m_fields->menuRoot, 1000);
        }

        // FLOAT BUTTON

        auto buttonSprite = CCSprite::createWithSpriteFrameName(
            "GJ_optionsBtn_001.png"
        );

        if (buttonSprite) {
            auto button = CCMenuItemSpriteExtra::create(
                buttonSprite,
                this,
                menu_selector(LunarPlayLayer::onToggleMenu)
            );

            auto menu = CCMenu::create();

            if (menu) {
                menu->setPosition({0.f, 0.f});

                if (button) {
                    button->setPosition({
                        win.width - 38.f,
                        win.height - 38.f
                    });

                    menu->addChild(button);
                    addChild(menu, 2000);
                }
            }
        }

        // HITBOX DRAW

        m_fields->hitboxDraw = CCDrawNode::create();

        if (m_fields->hitboxDraw) {
            addChild(m_fields->hitboxDraw, 900);
        }

        // FPS / CPS

        m_fields->statsLabel = CCLabelBMFont::create(
            "FPS: 0 | CPS: 0",
            "bigFont.fnt"
        );

        if (m_fields->statsLabel) {
            m_fields->statsLabel->setScale(0.4f);
            m_fields->statsLabel->setAnchorPoint({0.f, 1.f});

            m_fields->statsLabel->setPosition({
                8.f, win.height - 8.f
            });

            m_fields->statsLabel->setVisible(
                LunarState::showStats
            );

            addChild(m_fields->statsLabel, 2001);
        }

        return true;
    }

    // =================================================
    // MENU
    // =================================================

    void onToggleMenu(CCObject*) {
        LunarState::menuOpen = !LunarState::menuOpen;

        if (m_fields->menuRoot) {
            m_fields->menuRoot->setVisible(
                LunarState::menuOpen
            );
        }
    }

    void onPlayerTab(CCObject*) {
        if (m_fields->playerPage)
            m_fields->playerPage->setVisible(true);

        if (m_fields->visualPage)
            m_fields->visualPage->setVisible(false);
    }

    void onVisualTab(CCObject*) {
        if (m_fields->playerPage)
            m_fields->playerPage->setVisible(false);

        if (m_fields->visualPage)
            m_fields->visualPage->setVisible(true);
    }

    // =================================================
    // PLAYER TOGGLES
    // =================================================

    void onNoclip(CCObject*) {
        LunarState::noclip = !LunarState::noclip;
        LunarState::save();
    }

    void onSpeed(CCObject*) {
        LunarState::speed = !LunarState::speed;
        LunarState::save();
    }

    void onJumpPower(CCObject*) {
        LunarState::jumpPower = !LunarState::jumpPower;
        LunarState::save();
    }

    void onInvisible(CCObject*) {
        LunarState::invisible = !LunarState::invisible;
        LunarState::save();
    }

    void onAutoClick(CCObject*) {
        LunarState::autoClick = !LunarState::autoClick;

        if (!LunarState::autoClick && m_player1) {
            m_player1->releaseButton(PlayerButton::Jump);
            m_fields->autoJumpHeld = false;
        }

        LunarState::save();
    }

    // =================================================
    // VISUAL TOGGLES
    // =================================================

    void onHitbox(CCObject*) {
        LunarState::showHitbox = !LunarState::showHitbox;
        LunarState::save();
    }

    void onHitboxDeath(CCObject*) {
        LunarState::hitboxOnDeath = !LunarState::hitboxOnDeath;
        LunarState::save();
    }

    void onMenuLayout(CCObject*) {
        LunarState::menuLayout = !LunarState::menuLayout;

        if (m_fields->menuRoot) {
            m_fields->menuRoot->setScale(
                LunarState::menuLayout ? 0.85f : 1.f
            );
        }

        LunarState::save();
    }

    void onStats(CCObject*) {
        LunarState::showStats = !LunarState::showStats;

        if (m_fields->statsLabel) {
            m_fields->statsLabel->setVisible(
                LunarState::showStats
            );
        }

        LunarState::save();
    }

    // =================================================
    // NOCLIP
    // =================================================

    void destroyPlayer(
        PlayerObject* player,
        GameObject* object
    ) {
        if (LunarState::noclip)
            return;

        PlayLayer::destroyPlayer(player, object);
    }

    // =================================================
    // HITBOX
    // =================================================

    void drawHitboxes() {
        auto draw = m_fields->hitboxDraw;

        if (!draw)
            return;

        draw->clear();

        if (!LunarState::showHitbox)
            return;

        if (!m_objects)
            return;

        if (m_player1 && m_player1->m_isDead) {
            if (!LunarState::hitboxOnDeath)
                return;
        }

        ccColor4F color = {
            1.f, 0.f, 0.f, 0.9f
        };

        for (
            GameObject* object :
            geode::cocos::CCArrayExt<GameObject*>(m_objects)
        ) {
            if (!object || !object->m_isActivated)
                continue;

            CCRect rect = object->getObjectRect();

            CCPoint a = {
                rect.getMinX(), rect.getMinY()
            };

            CCPoint b = {
                rect.getMaxX(), rect.getMinY()
            };

            CCPoint c = {
                rect.getMaxX(), rect.getMaxY()
            };

            CCPoint d = {
                rect.getMinX(), rect.getMaxY()
            };

            draw->drawSegment(a, b, 1.f, color);
            draw->drawSegment(b, c, 1.f, color);
            draw->drawSegment(c, d, 1.f, color);
            draw->drawSegment(d, a, 1.f, color);
        }
    }

    // =================================================
    // FPS / CPS
    // =================================================

    void updateStats(float dt) {
        if (!m_fields->statsLabel)
            return;

        if (!LunarState::showStats)
            return;

        m_fields->frameCount++;
        m_fields->fpsTimer += dt;

        if (m_fields->fpsTimer >= 1.f) {
            int fps = static_cast<int>(
                m_fields->frameCount / m_fields->fpsTimer
            );

            int cps = LunarState::clickCount;

            m_fields->statsLabel->setString(
                fmt::format(
                    "FPS: {} | CPS: {}",
                    fps,
                    cps
                ).c_str()
            );

            m_fields->frameCount = 0;
            LunarState::clickCount = 0;
            m_fields->fpsTimer = 0.f;
        }
    }

    // =================================================
    // AUTO CLICK
    // =================================================

    void updateAutoClick() {
        auto player = m_player1;

        if (
            !LunarState::autoClick ||
            !player ||
            player->m_isDead
        ) {
            if (m_fields->autoJumpHeld && player) {
                player->releaseButton(PlayerButton::Jump);
            }

            m_fields->autoJumpHeld = false;
            return;
        }

        if (
            player->m_isOnGround &&
            !m_fields->autoJumpHeld
        ) {
            player->pushButton(PlayerButton::Jump);
            m_fields->autoJumpHeld = true;
        }

        if (
            !player->m_isOnGround &&
            m_fields->autoJumpHeld
        ) {
            player->releaseButton(PlayerButton::Jump);
            m_fields->autoJumpHeld = false;
        }
    }

    // =================================================
    // UPDATE
    // =================================================

    void update(float dt) {
        PlayLayer::update(dt);

        updateAutoClick();
        drawHitboxes();
        updateStats(dt);
    }
};

// =====================================================
// PLAYER OBJECT
// =====================================================

class $modify(LunarPlayer, PlayerObject) {

    struct Fields {
        bool speedCaptured = false;
        bool invisibleApplied = false;

        float originalSpeed = 1.f;
        GLubyte originalOpacity = 255;
    };

    void update(float dt) {
        PlayerObject::update(dt);

        // SPEED

        if (LunarState::speed && !m_isDead) {
            if (!m_fields->speedCaptured) {
                m_fields->originalSpeed = m_speedMultiplier;
                m_fields->speedCaptured = true;
            }

            m_speedMultiplier = LunarState::speedValue;
        }
        else if (m_fields->speedCaptured) {
            m_speedMultiplier = m_fields->originalSpeed;
            m_fields->speedCaptured = false;
        }

        // INVISIBLE FAKE

        if (LunarState::invisible && !m_fields->invisibleApplied) {
            m_fields->originalOpacity = getOpacity();

            setOpacity(0);

            m_fields->invisibleApplied = true;
        }
        else if (
            !LunarState::invisible &&
            m_fields->invisibleApplied
        ) {
            setOpacity(m_fields->originalOpacity);
            m_fields->invisibleApplied = false;
        }
    }

    // =================================================
    // JUMP POWER + CLICK COUNTER
    // =================================================

    bool pushButton(PlayerButton button) {
        bool wasGrounded = m_isOnGround;

        bool result = PlayerObject::pushButton(button);

        LunarState::clickCount++;

        if (
            button == PlayerButton::Jump &&
            wasGrounded &&
            LunarState::jumpPower
        ) {
            m_yVelocity *= LunarState::jumpValue;
        }

        return result;
    }
};
