
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/ui/Popup.hpp>

#include <functional>
#include <string>
#include <unordered_map>

using namespace geode::prelude;

// ==========================================
// CONFIGURAÇÕES
// ==========================================

constexpr float SPEEDHACK_MULT = 1.25f;

static constexpr ccColor3B GD_NATIVE_COLOR = {
    255, 255, 255
};

static constexpr float MENU_WIDTH = 380.f;
static constexpr float MENU_HEIGHT = 220.f;

// ==========================================
// SISTEMA DE TOGGLES
// ==========================================

static std::unordered_map<std::string, bool>&
sessionToggleMap() {
    static std::unordered_map<std::string, bool> map;
    return map;
}

static bool getToggleState(const char* key) {
    auto& map = sessionToggleMap();

    auto it = map.find(key);

    if (it != map.end()) {
        return it->second;
    }

    bool saved = Mod::get()->getSavedValue<bool>(
        key, false
    );

    map[key] = saved;

    return saved;
}

static void setToggleState(
    const char* key,
    bool value
) {
    sessionToggleMap()[key] = value;

    Mod::get()->setSavedValue<bool>(
        key, value
    );
}

// ==========================================
// CRIAÇÃO DOS TOGGLES
// ==========================================

static CCMenuItemToggler* makeGDToggle(
    const char* key,
    CCObject* target,
    SEL_MenuHandler selector
) {
    bool enabled = getToggleState(key);

    auto offSprite = CCSprite::createWithSpriteFrameName(
        "GJ_checkOff_001.png"
    );

    auto onSprite = CCSprite::createWithSpriteFrameName(
        "GJ_checkOn_001.png"
    );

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

    toggler->toggle(enabled);
    toggler->setScale(0.75f);

    return toggler;
}

// ==========================================
// SINCRONIZAÇÃO DOS TOGGLES
// ==========================================

static void syncAllToggles(
    const char* key,
    bool state
) {
    auto scene = CCDirector::get()->getRunningScene();

    if (!scene) return;

    std::function<void(CCNode*)> walk =
        [&](CCNode* node) {
            if (!node) return;

            if (auto toggler =
                typeinfo_cast<CCMenuItemToggler*>(node)) {

                auto obj = toggler->getUserObject(
                    "toggle-key"
                );

                if (auto str = typeinfo_cast<CCString*>(obj)) {
                    if (str->getCString() == std::string(key)) {
                        toggler->toggle(state);
                    }
                }
            }

            auto children = node->getChildren();

            if (!children) return;

            for (unsigned int i = 0;
                 i < children->count(); i++) {

                walk(
                    static_cast<CCNode*>(
                        children->objectAtIndex(i)
                    )
                );
            }
        };

    walk(scene);
}

// ==========================================
// ENCONTRAR PLAYLAYER
// ==========================================

static PlayLayer* findPlayLayer(CCNode* node) {
    if (!node) return nullptr;

    if (auto pl = typeinfo_cast<PlayLayer*>(node)) {
        return pl;
    }

    auto children = node->getChildren();

    if (!children) return nullptr;

    for (unsigned int i = 0;
         i < children->count(); i++) {

        if (auto result = findPlayLayer(
            static_cast<CCNode*>(
                children->objectAtIndex(i)
            )
        )) {
            return result;
        }
    }

    return nullptr;
}

// ==========================================
// APLICAR EFEITOS
// ==========================================

static void applyToggleEffectNow(
    const char* key,
    bool enabled
) {
    auto scene = CCDirector::get()->getRunningScene();

    if (!scene) return;

    if (std::string(key) == "hitboxes") {
        auto pl = findPlayLayer(scene);

        if (!pl) return;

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
// EVENTO DOS TOGGLES
// ==========================================

static void handleGDToggle(
    CCObject* sender,
    const char* key
) {
    if (!sender) return;

    bool now = !getToggleState(key);

    setToggleState(key, now);

    // Sincroniza todas as cópias do botão.
    // Não alternar o botão do sender novamente.

    syncAllToggles(key, now);

    applyToggleEffectNow(key, now);
}

// ==========================================
// LINHAS DO MENU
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
    auto lbl = CCLabelBMFont::create(
        label,
        "bigFont.fnt"
    );

    if (!lbl) return;

    lbl->setScale(0.45f);
    lbl->setAnchorPoint({0.f, 0.5f});
    lbl->setPosition({labelX, y});

    menu->addChild(lbl);

    auto toggler = makeGDToggle(
        key,
        target,
        selector
    );

    if (!toggler) return;

    toggler->setUserObject(
        "toggle-key",
        CCString::create(key)
    );

    toggler->setPosition({toggleX, y});

    menu->addChild(toggler);
}

// ==========================================
// TEXTO DAS ABAS
// ==========================================

static void addTabHint(
    CCNode* parent,
    const char* title,
    const char* subtitle,
    float x,
    float y
) {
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

    // ======================================
    // INICIALIZAÇÃO
    // ======================================

    bool init() override {
        if (!Popup::init(
            MENU_WIDTH,
            MENU_HEIGHT
        )) {
            return false;
        }

        this->setTitle("Lunar Menu");

        constexpr float SIDE_W = 116.f;
        constexpr float LIST_H = 156.f;
        constexpr float ROW_H = 44.f;

        constexpr float SIDE_X = 14.f;
        constexpr float SIDE_Y = 20.f;

        // ==================================
        // FUNDO LATERAL
        // ==================================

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
            sideBg->setPosition({
                SIDE_X,
                SIDE_Y
            });

            m_mainLayer->addChild(sideBg, 1);
        }

        // ==================================
        // FUNDO DO CONTEÚDO
        // ==================================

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
            contentBg->setPosition({
                138.f,
                SIDE_Y
            });

            m_mainLayer->addChild(contentBg, 1);
        }

        // ==================================
        // MENU DAS ABAS
        // ==================================

        auto tabMenu = CCMenu::create();

        tabMenu->setPosition({0.f, 0.f});

        m_mainLayer->addChild(tabMenu, 6);

        for (int i = 0; i < TAB_COUNT; i++) {

            float rowY =
                SIDE_Y + LIST_H
                - (i + 0.5f) * ROW_H
                - 12.f;

            float centerX =
                SIDE_X + SIDE_W / 2.f;

            // BORDA BRANCA

            auto border = CCScale9Sprite::create(
                "square02_001.png"
            );

            if (border) {
                border->setContentSize({
                    SIDE_W - 4.f,
                    38.f
                });

                border->setColor(
                    GD_NATIVE_COLOR
                );

                border->setOpacity(240);

                border->setPosition({
                    centerX,
                    rowY
                });

                m_mainLayer->addChild(border, 2);

                m_tabBorders[i] = border;
            }

            // FUNDO BRANCO DAS ABAS

            auto bg = CCScale9Sprite::create(
                "square02_001.png"
            );

            if (bg) {
                bg->setContentSize({
                    SIDE_W - 8.f,
                    34.f
                });

                // Nunca usar preto nas abas.
                bg->setColor({
                    255,
                    255,
                    255
                });

                bg->setOpacity(190);

                bg->setPosition({
                    centerX,
                    rowY
                });

                m_mainLayer->addChild(bg, 3);

                m_tabBgs[i] = bg;
            }

            // ÁREA CLICÁVEL

            auto hitLayer = CCNode::create();

            hitLayer->setContentSize({
                SIDE_W - 8.f,
                34.f
            });

            auto btn = CCMenuItemSpriteExtra::create(
                hitLayer,
                this,
                menu_selector(
                    ModMenuPopup::onSelectTab
                )
            );

            btn->setTag(i);

            btn->setPosition({
                centerX,
                rowY
            });

            tabMenu->addChild(btn);

            // TEXTO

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

            // PÁGINA

            auto page = CCNode::create();

            page->setPosition({
                146.f,
                SIDE_Y + LIST_H / 2.f
            });

            m_mainLayer->addChild(page, 4);

            m_pages[i] = page;
        }

        // ==================================
        // LEVEL
        // ==================================

        auto levelMenu = CCMenu::create();

        levelMenu->setPosition({
            104.f,
            0.f
        });

        m_pages[0]->addChild(levelMenu);

        addGDRow(
            levelMenu,
            "Noclip",
            "noclip",
            this,
            menu_selector(ModMenuPopup::onNoclip),
            -96.f,
            84.f,
            40.f
        );

        addGDRow(
            levelMenu,
            "Speedhack",
            "speedhack",
            this,
            menu_selector(ModMenuPopup::onSpeed),
            -96.f,
            84.f,
            0.f
        );

        addGDRow(
            levelMenu,
            "Hitboxes",
            "hitboxes",
            this,
            menu_selector(ModMenuPopup::onHitbox),
            -96.f,
            84.f,
            -40.f
        );

        // ==================================
        // UNIVERSAL
        // ==================================

        addTabHint(
            m_pages[1],
            "UNIVERSAL",
            "Opcoes gerais do jogo.",
            8.f,
            6.f
        );

        // ==================================
        // BOT
        // ==================================

        addTabHint(
            m_pages[2],
            "BOT",
            "Opcoes de bot e automacao.",
            8.f,
            6.f
        );

        // ABA INICIAL

        setActiveTab(0);

        return true;
    }

    // ======================================
    // TROCAR ABA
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

            // TODAS AS ABAS BRANCAS

            if (m_tabBgs[i]) {
                m_tabBgs[i]->setColor({
                    255,
                    255,
                    255
                });

                m_tabBgs[i]->setOpacity(
                    active ? 255 : 190
                );
            }

            if (m_tabBorders[i]) {
                m_tabBorders[i]->setColor({
                    255,
                    255,
                    255
                });

                m_tabBorders[i]->setOpacity(
                    active ? 240 : 150
                );

                m_tabBorders[i]->setVisible(
                    true
                );
            }
        }
    }

    // ======================================
    // EVENTO DAS ABAS
    // ======================================

    void onSelectTab(CCObject* sender) {
        if (!sender) return;

        setActiveTab(sender->getTag());
    }

    // ======================================
    // EVENTOS DOS TOGGLES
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
// MENU PRINCIPAL DO GEOMETRY DASH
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
            menu_selector(
                LunarMenuLayer::onOpenMenu
            )
        );

        if (!btn) return true;

        btn->setID("lunar-menu-btn"_spr);

        if (auto bottomMenu =
            this->getChildByID("bottom-menu")) {

            bottomMenu->addChild(btn);
            bottomMenu->updateLayout();

        } else {

            auto menu = CCMenu::create();

            menu->setPosition({
                30.f,
                30.f
            });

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
// PAUSE MENU
// ==========================================

class $modify(LunarPause, PauseLayer) {

    void customSetup() {
        PauseLayer::customSetup();

        auto win = CCDirector::get()->getWinSize();

        auto menu = CCMenu::create();

        menu->setPosition({
            0.f,
            0.f
        });

        this->addChild(menu, 100);

        auto openBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(
                "LM",
                "bigFont.fnt",
                "GJ_button_02.png",
                0.5f
            ),
            this,
            menu_selector(
                LunarPause::onOpenMenuPopup
            )
        );

        if (!openBtn) return;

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
    };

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

        PlayLayer::destroyPlayer(
            player,
            obj
        );
    }

    // ======================================
    // HITBOXES
    // ======================================

    void postUpdate(float dt) {

        PlayLayer::postUpdate(dt);

        bool enabled = getToggleState(
            "hitboxes"
        );

        if (enabled) {

            m_isDebugDrawEnabled = true;

            if (m_debugDrawNode) {
                m_debugDrawNode->setVisible(true);
            }

            // Atualiza o desenho enquanto estiver ligado.
            updateDebugDraw();

        } else if (m_fields->wasOn) {

            m_isDebugDrawEnabled = false;

            if (m_debugDrawNode) {
                m_debugDrawNode->clear();
                m_debugDrawNode->setVisible(false);
            }
        }

        m_fields->wasOn = enabled;
    }
};

// ==========================================
// SPEEDHACK
// ==========================================

class $modify(LunarScheduler, CCScheduler) {

    void update(float dt) {

        bool speedOn = getToggleState(
            "speedhack"
        );

        float multiplier = speedOn
            ? SPEEDHACK_MULT
            : 1.f;

        CCScheduler::update(
            dt * multiplier
        );
    }
};
