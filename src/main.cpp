
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/ui/Popup.hpp>

#include <cmath>
#include <string>
#include <unordered_map>

using namespace geode::prelude;

// ==========================================
// CONFIGURATION
// ==========================================

static constexpr float SPEEDHACK_MULT = 1.25f;
static constexpr float AUTOPLAY_LOOKAHEAD_X = 68.f;
static constexpr float AUTOPLAY_LEDGE_DROP_Y = 24.f;
static constexpr float AUTOPLAY_MIN_HOLD_TIME = 0.05f;

static constexpr ccColor3B GD_NATIVE_COLOR = {
    255, 255, 255
};

// ==========================================
// TOGGLE STORAGE
// ==========================================

static std::unordered_map<std::string, bool>& sessionToggleMap() {
    static std::unordered_map<std::string, bool> map;
    return map;
}

static bool getToggleState(const char* key) {
    auto& map = sessionToggleMap();

    auto it = map.find(key);
    if (it != map.end()) {
        return it->second;
    }

    bool value = Mod::get()->getSavedValue<bool>(key, false);
    map.emplace(key, value);

    return value;
}

static void setToggleState(const char* key, bool value) {
    sessionToggleMap()[key] = value;
    Mod::get()->setSavedValue<bool>(key, value);
}

// ==========================================
// CREATE TOGGLE
// ==========================================

static CCMenuItemToggler* makeGDToggle(
    const char* key,
    CCObject* target,
    SEL_MenuHandler selector
) {
    auto offSprite =
        CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");

    auto onSprite =
        CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");

    if (!offSprite || !onSprite) {
        return nullptr;
    }

    auto toggler = CCMenuItemToggler::create(
        offSprite,
        onSprite,
        target,
        selector
    );

    if (!toggler) {
        return nullptr;
    }

    toggler->toggle(getToggleState(key));
    toggler->setScale(0.75f);

    return toggler;
}

// ==========================================
// FIND PLAYLAYER
// ==========================================

static PlayLayer* findPlayLayer(CCNode* node) {
    if (!node) {
        return nullptr;
    }

    if (auto pl = typeinfo_cast<PlayLayer*>(node)) {
        return pl;
    }

    auto children = node->getChildren();

    if (!children) {
        return nullptr;
    }

    for (unsigned int i = 0; i < children->count(); i++) {
        auto child = static_cast<CCNode*>(
            children->objectAtIndex(i)
        );

        if (auto found = findPlayLayer(child)) {
            return found;
        }
    }

    return nullptr;
}

// ==========================================
// APPLY TOGGLE EFFECT
// ==========================================

static void applyToggleEffectNow(
    const char* key,
    bool enabled
) {
    auto director = CCDirector::get();

    if (!director) {
        return;
    }

    auto scene = director->getRunningScene();

    if (!scene) {
        return;
    }

    if (std::string(key) == "hitboxes") {
        auto pl = findPlayLayer(scene);

        if (!pl) {
            return;
        }

        pl->m_isDebugDrawEnabled = enabled;

        if (pl->m_debugDrawNode) {
            pl->m_debugDrawNode->setVisible(enabled);

            if (!enabled) {
                pl->m_debugDrawNode->clear();
            }
        }

        if (enabled) {
            pl->updateDebugDraw();
        }
    }
}

// ==========================================
// TOGGLE CALLBACK
// ==========================================

static void handleGDToggle(
    CCObject* sender,
    const char* key
) {
    auto toggler = typeinfo_cast<CCMenuItemToggler*>(sender);

    if (!toggler) {
        return;
    }

    // Read the state after the game toggles the button.
    bool newState = toggler->isToggled();

    setToggleState(key, newState);
    applyToggleEffectNow(key, newState);
}

// ==========================================
// ADD MENU ROW
// ==========================================

static void addGDRow(
    CCMenu* menu,
    const char* label,
    const char* key,
    CCObject* target,
    SEL_MenuHandler selector,
    float labelX,
    float toggleX,
    float y
) {
    if (!menu) {
        return;
    }

    auto lbl = CCLabelBMFont::create(
        label,
        "bigFont.fnt"
    );

    if (lbl) {
        lbl->setScale(0.45f);
        lbl->setAnchorPoint({0.f, 0.5f});
        lbl->setPosition({labelX, y});

        menu->addChild(lbl);
    }

    auto toggler = makeGDToggle(
        key,
        target,
        selector
    );

    if (!toggler) {
        return;
    }

    toggler->setPosition({toggleX, y});
    menu->addChild(toggler);
}

// ==========================================
// TAB HINT
// ==========================================

static void addTabHint(
    CCNode* parent,
    const char* title,
    const char* subtitle,
    float x,
    float y
) {
    if (!parent) {
        return;
    }

    auto titleLabel = CCLabelBMFont::create(
        title,
        "bigFont.fnt"
    );

    if (titleLabel) {
        titleLabel->setScale(0.52f);
        titleLabel->setAnchorPoint({0.f, 0.5f});
        titleLabel->setPosition({x, y + 18.f});

        parent->addChild(titleLabel);
    }

    auto subtitleLabel = CCLabelBMFont::create(
        subtitle,
        "chatFont.fnt"
    );

    if (subtitleLabel) {
        subtitleLabel->setScale(0.75f);
        subtitleLabel->setAnchorPoint({0.f, 0.5f});
        subtitleLabel->setPosition({x, y - 10.f});

        parent->addChild(subtitleLabel);
    }
}

// ==========================================
// LUNAR MENU POPUP
// ==========================================

class ModMenuPopup : public Popup {
protected:
    static constexpr int TAB_COUNT = 3;

    const char* m_tabNames[TAB_COUNT] = {
        "LEVEL",
        "UNIVERSAL",
        "BOT"
    };

    CCNode* m_pages[TAB_COUNT] = {
        nullptr, nullptr, nullptr
    };

    CCScale9Sprite* m_tabBgs[TAB_COUNT] = {
        nullptr, nullptr, nullptr
    };

    CCScale9Sprite* m_tabBorders[TAB_COUNT] = {
        nullptr, nullptr, nullptr
    };

    int m_selectedTab = 0;

    bool init() override {
        if (!Popup::init(380.f, 220.f)) {
            return false;
        }

        this->setTitle("Lunar Menu");

        constexpr float SIDE_W = 116.f;
        constexpr float LIST_H = 156.f;
        constexpr float ROW_H = 44.f;
        constexpr float SIDE_X = 14.f;
        constexpr float SIDE_Y = 20.f;

        // SIDE BACKGROUND

        auto sideBg = CCScale9Sprite::create(
            "square02_001.png"
        );

        if (sideBg) {
            sideBg->setContentSize({
                SIDE_W,
                LIST_H
            });

            sideBg->setColor(GD_NATIVE_COLOR);
            sideBg->setOpacity(175);
            sideBg->setAnchorPoint({0.f, 0.f});
            sideBg->setPosition({SIDE_X, SIDE_Y});

            m_mainLayer->addChild(sideBg, 1);
        }

        // CONTENT BACKGROUND

        auto contentBg = CCScale9Sprite::create(
            "square02_001.png"
        );

        if (contentBg) {
            contentBg->setContentSize({
                224.f,
                LIST_H
            });

            contentBg->setColor(GD_NATIVE_COLOR);
            contentBg->setOpacity(175);
            contentBg->setAnchorPoint({0.f, 0.f});
            contentBg->setPosition({138.f, SIDE_Y});

            m_mainLayer->addChild(contentBg, 1);
        }

        // TAB MENU

        auto tabMenu = CCMenu::create();

        tabMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(tabMenu, 6);

        for (int i = 0; i < TAB_COUNT; i++) {
            float rowY =
                SIDE_Y + LIST_H - (i + 0.5f) * ROW_H - 12.f;

            float centerX = SIDE_X + SIDE_W / 2.f;

            // TAB BORDER

            auto border = CCScale9Sprite::create(
                "square02_001.png"
            );

            if (border) {
                border->setContentSize({
                    SIDE_W - 4.f,
                    38.f
                });

                border->setColor({255, 255, 255});
                border->setOpacity(240);
                border->setPosition({centerX, rowY});

                m_mainLayer->addChild(border, 2);
                m_tabBorders[i] = border;
            }

            // TAB BACKGROUND

            auto bg = CCScale9Sprite::create(
                "square02_001.png"
            );

            if (bg) {
                bg->setContentSize({
                    SIDE_W - 8.f,
                    34.f
                });

                bg->setColor({255, 255, 255});
                bg->setOpacity(190);
                bg->setPosition({centerX, rowY});

                m_mainLayer->addChild(bg, 3);
                m_tabBgs[i] = bg;
            }

            // TAB CLICK AREA

            auto hitLayer = CCNode::create();

            hitLayer->setContentSize({
                SIDE_W - 8.f,
                34.f
            });

            auto btn = CCMenuItemSpriteExtra::create(
                hitLayer,
                this,
                menu_selector(ModMenuPopup::onSelectTab)
            );

            if (btn) {
                btn->setTag(i);
                btn->setPosition({centerX, rowY});
                tabMenu->addChild(btn);
            }

            // TAB LABEL

            auto lbl = CCLabelBMFont::create(
                m_tabNames[i],
                "bigFont.fnt"
            );

            if (lbl) {
                lbl->setScale(0.38f);
                lbl->setAnchorPoint({0.f, 0.5f});
                lbl->setPosition({
                    SIDE_X + 18.f,
                    rowY
                });

                m_mainLayer->addChild(lbl, 5);
            }

            // TAB PAGE

            auto page = CCNode::create();

            page->setPosition({
                146.f,
                SIDE_Y + LIST_H / 2.f
            });

            m_mainLayer->addChild(page, 4);
            m_pages[i] = page;
        }

        // ======================================
        // LEVEL PAGE
        // ======================================

        auto levelMenu = CCMenu::create();

        levelMenu->setPosition({104.f, 0.f});
        m_pages[0]->addChild(levelMenu);

        addGDRow(
            levelMenu,
            "Noclip",
            "noclip",
            this,
            menu_selector(ModMenuPopup::onNoclip),
            -96.f, 84.f, 40.f
        );

        addGDRow(
            levelMenu,
            "Speedhack",
            "speedhack",
            this,
            menu_selector(ModMenuPopup::onSpeed),
            -96.f, 84.f, 0.f
        );

        addGDRow(
            levelMenu,
            "Hitboxes",
            "hitboxes",
            this,
            menu_selector(ModMenuPopup::onHitbox),
            -96.f, 84.f, -40.f
        );

        // ======================================
        // UNIVERSAL PAGE
        // ======================================

        addTabHint(
            m_pages[1],
            "UNIVERSAL",
            "Opcoes gerais do jogo.",
            8.f,
            6.f
        );

        // ======================================
        // BOT PAGE
        // ======================================

        auto botMenu = CCMenu::create();

        botMenu->setPosition({104.f, 0.f});
        m_pages[2]->addChild(botMenu);

        addGDRow(
            botMenu,
            "Auto Play",
            "autoplay",
            this,
            menu_selector(ModMenuPopup::onAutoPlay),
            -96.f, 84.f, 20.f
        );

        addTabHint(
            m_pages[2],
            "AUTO BOT",
            "Salta espinhos, degraus e quedas.",
            -96.f,
            -26.f
        );

        setActiveTab(0);

        return true;
    }

    // ======================================
    // TAB SELECTION
    // ======================================

    void setActiveTab(int idx) {
        if (idx < 0 || idx >= TAB_COUNT) {
            return;
        }

        m_selectedTab = idx;

        for (int i = 0; i < TAB_COUNT; i++) {
            bool active = (i == idx);

            if (m_pages[i]) {
                m_pages[i]->setVisible(active);
            }

            if (m_tabBgs[i]) {
                m_tabBgs[i]->setColor({
                    255, 255, 255
                });

                m_tabBgs[i]->setOpacity(
                    active ? 255 : 190
                );
            }

            if (m_tabBorders[i]) {
                m_tabBorders[i]->setColor({
                    255, 255, 255
                });

                m_tabBorders[i]->setOpacity(
                    active ? 240 : 150
                );

                m_tabBorders[i]->setVisible(true);
            }
        }
    }

    void onSelectTab(CCObject* sender) {
        if (!sender) {
            return;
        }

        setActiveTab(sender->getTag());
    }

    // ======================================
    // TOGGLE CALLBACKS
    // ======================================

    void onNoclip(CCObject* sender) {
        handleGDToggle(sender, "noclip");
    }

    void onSpeed(CCObject* sender) {
        handleGDToggle(sender, "speedhack");
    }

    void onHitbox(CCObject* sender) {
        handleGDToggle(sender, "hitboxes");
    }

    void onAutoPlay(CCObject* sender) {
        handleGDToggle(sender, "autoplay");
    }

public:
    static ModMenuPopup* create() {
        auto ret = new ModMenuPopup();

        if (ret->init()) {
            ret->autorelease();
            return ret;
        }

        delete ret;
        return nullptr;
    }
};

// ==========================================
// MAIN MENU BUTTON
// ==========================================

class $modify(LunarMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(
                "LM",
                "bigFont.fnt",
                "GJ_button_02.png",
                0.5f
            ),
            this,
            menu_selector(LunarMenuLayer::onOpenMenu)
        );

        if (!btn) {
            return true;
        }

        btn->setID("lunar-menu-btn"_spr);

        if (auto bottomMenu = this->getChildByID("bottom-menu")) {
            bottomMenu->addChild(btn);
            bottomMenu->updateLayout();
        }
        else {
            auto menu = CCMenu::create();

            menu->setPosition({30.f, 30.f});
            menu->addChild(btn);

            this->addChild(menu);
        }

        return true;
    }

    void onOpenMenu(CCObject*) {
        ModMenuPopup::create()->show();
    }
};

// ==========================================
// PAUSE MENU BUTTON
// ==========================================

class $modify(LunarPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto win = CCDirector::get()->getWinSize();

        auto menu = CCMenu::create();

        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 100);

        auto openBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(
                "LM",
                "bigFont.fnt",
                "GJ_button_02.png",
                0.5f
            ),
            this,
            menu_selector(LunarPause::onOpenMenuPopup)
        );

        if (!openBtn) {
            return;
        }

        openBtn->setPosition({
            win.width - 36.f,
            win.height / 2.f - 28.f
        });

        menu->addChild(openBtn);
    }

    void onOpenMenuPopup(CCObject*) {
        ModMenuPopup::create()->show();
    }
};

// ==========================================
// PLAYLAYER
// ==========================================

class $modify(LunarPlayLayer, PlayLayer) {
    struct Fields {
        bool wasOn = false;
        bool holdingJump = false;
        float holdTimer = 0.f;
    };

    // ======================================
    // RELEASE BOT INPUT
    // ======================================

    void releaseBotInput() {
        if (!m_fields->holdingJump) {
            return;
        }

        this->releaseButton(
            static_cast<PlayerButton>(1),
            true
        );

        this->releaseButton(
            static_cast<PlayerButton>(1),
            false
        );

        m_fields->holdingJump = false;
        m_fields->holdTimer = 0.f;
    }

    // ======================================
    // PRESS BOT INPUT
    // ======================================

    void pressBotInput(float holdDuration) {
        if (!m_fields->holdingJump) {
            this->pushButton(
                static_cast<PlayerButton>(1),
                true
            );

            this->pushButton(
                static_cast<PlayerButton>(1),
                false
            );

            m_fields->holdingJump = true;
        }

        if (holdDuration > m_fields->holdTimer) {
            m_fields->holdTimer = holdDuration;
        }
    }

    // ======================================
    // AUTOPLAY DETECTION
    // ======================================

    bool shouldAutoJump(PlayerObject* p1) {
        if (!p1 || !m_objects) {
            return false;
        }

        auto pPos = p1->getPosition();

        bool onGround = p1->m_isOnGround;

        bool hazardAhead = false;
        bool stepUpAhead = false;
        bool floorAhead = false;

        float nearestHazardDx = 999999.f;

        for (unsigned int i = 0; i < m_objects->count(); i++) {
            auto obj = static_cast<GameObject*>(
                m_objects->objectAtIndex(i)
            );

            if (!obj) {
                continue;
            }

            auto oPos = obj->getPosition();

            float dx = oPos.x - pPos.x;

            if (dx < -12.f || dx > AUTOPLAY_LOOKAHEAD_X) {
                continue;
            }

            float dy = oPos.y - pPos.y;

            bool isHazard =
                obj->m_objectType == GameObjectType::Hazard;

            if (isHazard) {
                if (std::abs(dy) <= 46.f && dx >= 6.f) {
                    hazardAhead = true;

                    if (dx < nearestHazardDx) {
                        nearestHazardDx = dx;
                    }
                }
            }
            else {
                if (dx > 8.f && dx <= 44.f) {
                    floorAhead = true;

                    if (dy >= 14.f && dy <= 64.f) {
                        stepUpAhead = true;
                    }
                }
            }
        }

        // HAZARD

        if (
            hazardAhead &&
            nearestHazardDx <= 46.f &&
            (onGround || p1->m_yVelocity <= 2.5f)
        ) {
            return true;
        }

        // STEP

        if (
            stepUpAhead &&
            (onGround || p1->m_yVelocity <= 1.5f)
        ) {
            return true;
        }

        // LEDGE

        if (onGround && !floorAhead && pPos.y > 25.f) {
            return true;
        }

        if (
            !onGround &&
            !floorAhead &&
            p1->m_yVelocity < -AUTOPLAY_LEDGE_DROP_Y &&
            hazardAhead
        ) {
            return true;
        }

        return false;
    }

    // ======================================
    // AUTOPLAY UPDATE
    // ======================================

    void updateAutoPlay(float dt) {
        bool botOn = getToggleState("autoplay");

        if (!botOn || !m_player1) {
            releaseBotInput();
            return;
        }

        if (m_fields->holdingJump) {
            m_fields->holdTimer -= dt;

            if (
                m_fields->holdTimer <= 0.f &&
                m_player1->m_isOnGround
            ) {
                releaseBotInput();
            }
            else if (m_fields->holdTimer <= -0.18f) {
                releaseBotInput();
            }
        }

        if (shouldAutoJump(m_player1)) {
            float holdTime =
                m_player1->m_isOnGround
                ? 0.14f
                : AUTOPLAY_MIN_HOLD_TIME;

            pressBotInput(holdTime);
        }
    }

    // ======================================
    // POST UPDATE
    // ======================================

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        updateAutoPlay(dt);

        bool enabled = getToggleState("hitboxes");

        if (enabled) {
            m_isDebugDrawEnabled = true;

            if (m_debugDrawNode) {
                m_debugDrawNode->setVisible(true);
            }

            updateDebugDraw();
        }
        else if (m_fields->wasOn) {
            m_isDebugDrawEnabled = false;

            if (m_debugDrawNode) {
                m_debugDrawNode->clear();
                m_debugDrawNode->setVisible(false);
            }
        }

        m_fields->wasOn = enabled;
    }

    // ======================================
    // NOCLIP
    // ======================================

    void destroyPlayer(
        PlayerObject* player,
        GameObject* obj
    ) {
        if (getToggleState("noclip")) {
            return;
        }

        PlayLayer::destroyPlayer(player, obj);
    }
};

// ==========================================
// SPEEDHACK
// ==========================================

class $modify(LunarScheduler, CCScheduler) {
    void update(float dt) {
        bool enabled = getToggleState("speedhack");

        float multiplier = enabled
            ? SPEEDHACK_MULT
            : 1.f;

        CCScheduler::update(dt * multiplier);
    }
};
