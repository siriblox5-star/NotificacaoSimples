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

constexpr float SPEEDHACK_MULT = 1.25f;

// Cor nativa do GD (square02_001.png sem tint escuro/preto)
static constexpr ccColor3B GD_NATIVE_COLOR = {255, 255, 255};

// Cache estatico em memoria da sessao para que fechar e reabrir o painel
// leia sempre o estado atualizado mesmo que setSavedValue nao persista em certas builds
static std::unordered_map<std::string, bool>& sessionToggleMap() {
    static std::unordered_map<std::string, bool> s_map;
    return s_map;
}

static bool getToggleState(const char* key) {
    std::string k(key);
    auto& m = sessionToggleMap();
    auto it = m.find(k);
    if (it != m.end()) {
        return it->second;
    }
    bool saved = Mod::get()->getSavedValue<bool>(key, false);
    m[k] = saved;
    return saved;
}

static void setToggleState(const char* key, bool value) {
    std::string k(key);
    sessionToggleMap()[k] = value;
    Mod::get()->setSavedValue<bool>(key, value);
    Mod::get()->save();
}

static CCMenuItemToggler* makeGDToggle(const char* key, CCObject* target, SEL_MenuHandler sel) {
    bool on = getToggleState(key);

    auto offSpr = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
    auto onSpr = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");

    auto toggler = CCMenuItemToggler::create(offSpr, onSpr, target, sel);
    toggler->toggle(on);
    toggler->setScale(0.75f);
    return toggler;
}

static void syncAllToggles(const char* key, bool state) {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) return;

    std::function<void(CCNode*)> walk = [&](CCNode* node) {
        if (!node) return;
        if (auto toggler = typeinfo_cast<CCMenuItemToggler*>(node)) {
            if (auto strObj = typeinfo_cast<CCString*>(toggler->getUserObject("toggle-key"))) {
                if (strObj->getCString() == std::string(key)) {
                    toggler->toggle(state);
                }
            }
        }
        auto children = node->getChildren();
        if (!children) return;
        for (unsigned int i = 0; i < children->count(); ++i) {
            walk(static_cast<CCNode*>(children->objectAtIndex(i)));
        }
    };

    walk(scene);
}

static void applyToggleEffectNow(const char* key, bool now) {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) return;

    std::function<PlayLayer*(CCNode*)> findPlayLayer = [&](CCNode* node) -> PlayLayer* {
        if (!node) return nullptr;
        if (auto pl = typeinfo_cast<PlayLayer*>(node)) {
            return pl;
        }
        auto children = node->getChildren();
        if (!children) return nullptr;
        for (unsigned int i = 0; i < children->count(); ++i) {
            if (auto found = findPlayLayer(static_cast<CCNode*>(children->objectAtIndex(i)))) {
                return found;
            }
        }
        return nullptr;
    };

    if (std::string(key) == "hitboxes") {
        if (auto pl = findPlayLayer(scene)) {
            if (now) {
                pl->m_isDebugDrawEnabled = true;
                if (pl->m_debugDrawNode) pl->m_debugDrawNode->setVisible(true);
                pl->updateDebugDraw();
            } else {
                pl->m_isDebugDrawEnabled = false;
                if (pl->m_debugDrawNode) {
                    pl->m_debugDrawNode->clear();
                    pl->m_debugDrawNode->setVisible(false);
                }
            }
        }
    }
}

static void handleGDToggle(CCObject* sender, const char* key) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    bool current = getToggleState(key);
    bool now = !current;

    setToggleState(key, now);
    if (toggler) {
        toggler->toggle(now);
    }
    syncAllToggles(key, now);
    applyToggleEffectNow(key, now);
}

static void addGDRow(
    CCMenu* menu,
    const char* label,
    const char* key,
    CCObject* target,
    SEL_MenuHandler sel,
    float labelX,
    float toggleX,
    float y
) {
    auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
    lbl->setScale(0.45f);
    lbl->setAnchorPoint({0.f, 0.5f});
    lbl->setPosition({labelX, y});
    menu->addChild(lbl);

    auto toggler = makeGDToggle(key, target, sel);
    toggler->setUserObject("toggle-key", CCString::create(key));
    toggler->setPosition({toggleX, y});
    menu->addChild(toggler);
}

static void addTabHint(CCNode* parent, const char* title, const char* subtitle, float x, float y) {
    auto tLbl = CCLabelBMFont::create(title, "bigFont.fnt");
    tLbl->setScale(0.52f);
    tLbl->setAnchorPoint({0.f, 0.5f});
    tLbl->setPosition({x, y + 18.f});
    parent->addChild(tLbl);

    auto sLbl = CCLabelBMFont::create(subtitle, "chatFont.fnt");
    sLbl->setScale(0.75f);
    sLbl->setAnchorPoint({0.f, 0.5f});
    sLbl->setPosition({x, y - 10.f});
    parent->addChild(sLbl);
}

class ModMenuPopup : public Popup {
protected:
    static constexpr int TAB_COUNT = 3;

    const char* m_tabNames[TAB_COUNT] = {
        "LEVEL",
        "UNIVERSAL",
        "BOT"
    };

    CCNode* m_pages[TAB_COUNT] = { nullptr };
    CCScale9Sprite* m_tabBgs[TAB_COUNT] = { nullptr };
    CCScale9Sprite* m_tabBorders[TAB_COUNT] = { nullptr };
    int m_selectedTab = 0;

    bool init() override {
        if (!Popup::init(380.f, 220.f)) return false;
        this->setTitle("Lunar Menu");

        constexpr float SIDE_W = 116.f;
        constexpr float LIST_H = 156.f;
        constexpr float ROW_H = 44.f;
        constexpr float SIDE_X = 14.f;
        constexpr float SIDE_Y = 20.f;

        auto sideBg = CCScale9Sprite::create("square02_001.png");
        sideBg->setContentSize({SIDE_W, LIST_H});
        sideBg->setColor(GD_NATIVE_COLOR);
        sideBg->setOpacity(175);
        sideBg->setAnchorPoint({0.f, 0.f});
        sideBg->setPosition({SIDE_X, SIDE_Y});
        m_mainLayer->addChild(sideBg, 1);

        auto contentBg = CCScale9Sprite::create("square02_001.png");
        contentBg->setContentSize({224.f, LIST_H});
        contentBg->setColor(GD_NATIVE_COLOR);
        contentBg->setOpacity(175);
        contentBg->setAnchorPoint({0.f, 0.f});
        contentBg->setPosition({138.f, SIDE_Y});
        m_mainLayer->addChild(contentBg, 1);

        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(tabMenu, 6);

        for (int i = 0; i < TAB_COUNT; ++i) {
            float rowY = SIDE_Y + LIST_H - (i + 0.5f) * ROW_H - 12.f;
            float rowCenterX = SIDE_X + SIDE_W / 2.f;

            auto rowBorder = CCScale9Sprite::create("square02_001.png");
            rowBorder->setContentSize({SIDE_W - 4.f, 38.f});
            rowBorder->setColor(GD_NATIVE_COLOR);
            rowBorder->setPosition({rowCenterX, rowY});
            m_mainLayer->addChild(rowBorder, 2);
            m_tabBorders[i] = rowBorder;

            auto rowBg = CCScale9Sprite::create("square02_001.png");
            rowBg->setContentSize({SIDE_W - 8.f, 34.f});
            rowBg->setColor(GD_NATIVE_COLOR);
            rowBg->setPosition({rowCenterX, rowY});
            m_mainLayer->addChild(rowBg, 3);
            m_tabBgs[i] = rowBg;

            auto hitLayer = CCNode::create();
            hitLayer->setContentSize({SIDE_W - 8.f, 34.f});

            auto btn = CCMenuItemSpriteExtra::create(
                hitLayer,
                this,
                menu_selector(ModMenuPopup::onSelectTab)
            );
            btn->setTag(i);
            btn->setPosition({rowCenterX, rowY});
            tabMenu->addChild(btn);

            auto lbl = CCLabelBMFont::create(m_tabNames[i], "bigFont.fnt");
            lbl->setScale(0.38f);
            lbl->setAnchorPoint({0.f, 0.5f});
            lbl->setPosition({SIDE_X + 18.f, rowY});
            m_mainLayer->addChild(lbl, 5);

            auto page = CCNode::create();
            page->setPosition({146.f, SIDE_Y + LIST_H / 2.f});
            m_mainLayer->addChild(page, 4);
            m_pages[i] = page;
        }

        auto levelMenu = CCMenu::create();
        levelMenu->setPosition({104.f, 0.f});
        m_pages[0]->addChild(levelMenu);

        addGDRow(levelMenu, "Noclip", "noclip",
            this, menu_selector(ModMenuPopup::onNoclip),
            -96.f, 84.f, 40.f);
        addGDRow(levelMenu, "Speedhack", "speedhack",
            this, menu_selector(ModMenuPopup::onSpeed),
            -96.f, 84.f, 0.f);
        addGDRow(levelMenu, "Hitboxes", "hitboxes",
            this, menu_selector(ModMenuPopup::onHitbox),
            -96.f, 84.f, -40.f);

        addTabHint(m_pages[1], "UNIVERSAL", "Opcoes gerais do jogo.", 8.f, 6.f);
        addTabHint(m_pages[2], "BOT", "Opcoes de bot e automacao.", 8.f, 6.f);

        setActiveTab(0);
        return true;
    }

    void setActiveTab(int idx) {
        if (idx < 0 || idx >= TAB_COUNT) return;
        m_selectedTab = idx;

        for (int i = 0; i < TAB_COUNT; ++i) {
            bool active = (i == idx);
            if (m_pages[i]) m_pages[i]->setVisible(active);
            if (m_tabBgs[i]) {
                m_tabBgs[i]->setColor(GD_NATIVE_COLOR);
                m_tabBgs[i]->setOpacity(active ? 255 : 135);
            }
            if (m_tabBorders[i]) {
                m_tabBorders[i]->setVisible(active);
                m_tabBorders[i]->setColor(GD_NATIVE_COLOR);
                m_tabBorders[i]->setOpacity(active ? 240 : 0);
            }
        }
    }

    void onSelectTab(CCObject* sender) {
        if (!sender) return;
        setActiveTab(sender->getTag());
    }

    void onNoclip(CCObject* s) { handleGDToggle(s, "noclip"); }
    void onSpeed(CCObject* s) { handleGDToggle(s, "speedhack"); }
    void onHitbox(CCObject* s) { handleGDToggle(s, "hitboxes"); }

public:
    static ModMenuPopup* create() {
        auto ret = new ModMenuPopup();
        if (ret->init()) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
};

class $modify(LunarMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("LM", "bigFont.fnt", "GJ_button_02.png", 0.5f),
            this, menu_selector(LunarMenuLayer::onOpenMenu)
        );
        btn->setID("lunar-menu-btn"_spr);

        if (auto bottomMenu = this->getChildByID("bottom-menu")) {
            bottomMenu->addChild(btn);
            bottomMenu->updateLayout();
        } else {
            auto menu = CCMenu::create();
            menu->setPosition({30.f, 30.f});
            menu->addChild(btn);
            this->addChild(menu);
        }
        return true;
    }

    void onOpenMenu(CCObject*) { ModMenuPopup::create()->show(); }
};

class $modify(LunarPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto win = CCDirector::get()->getWinSize();

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 100);

        auto openBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("LM", "bigFont.fnt", "GJ_button_02.png", 0.5f),
            this, menu_selector(LunarPause::onOpenMenuPopup)
        );
        openBtn->setPosition({win.width - 36.f, win.height / 2.f - 28.f});
        menu->addChild(openBtn);
    }

    void onOpenMenuPopup(CCObject*) {
        ModMenuPopup::create()->show();
    }
};

class $modify(LunarPlayLayer, PlayLayer) {
    struct Fields {
        bool wasOn = false;
    };

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (getToggleState("noclip")) return;
        PlayLayer::destroyPlayer(player, obj);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        bool on = getToggleState("hitboxes");
        if (on) {
            m_isDebugDrawEnabled = true;
            if (m_debugDrawNode) m_debugDrawNode->setVisible(true);
            this->updateDebugDraw();
        } else if (m_fields->wasOn) {
            m_isDebugDrawEnabled = false;
            if (m_debugDrawNode) {
                m_debugDrawNode->clear();
                m_debugDrawNode->setVisible(false);
            }
        }
        m_fields->wasOn = on;
    }
};

class $modify(LunarScheduler, CCScheduler) {
    void update(float dt) {
        bool speedOn = getToggleState("speedhack");
        float mult = speedOn ? SPEEDHACK_MULT : 1.f;
        CCScheduler::update(dt * mult);
    }
};
