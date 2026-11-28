#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/ui/Popup.hpp>
#include <functional>
#include <string>
#include <vector>

using namespace geode::prelude;

constexpr float PW = 170.f;
constexpr float SPEEDHACK_MULT = 1.25f;

static CCMenuItemToggler* makeGDToggle(const char* key, CCObject* target, SEL_MenuHandler sel) {
    bool on = Mod::get()->getSavedValue<bool>(key, false);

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

static void handleGDToggle(CCObject* sender, const char* key) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    bool now = !toggler->isToggled();
    Mod::get()->setSavedValue(key, now);
    syncAllToggles(key, now);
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
    tLbl->setScale(0.55f);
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
    static constexpr int TAB_COUNT = 11;

    const char* m_tabNames[TAB_COUNT] = {
        "LEVEL",
        "UNIVERSAL",
        "CREATOR",
        "COSMETIC",
        "SPEEDHACK",
        "ICON EFFECTS",
        "LABELS",
        "SHORTCUTS",
        "CONFIG",
        "SEARCH",
        "FAVOURITES"
    };

    CCNode* m_pages[TAB_COUNT] = { nullptr };
    CCScale9Sprite* m_tabBgs[TAB_COUNT] = { nullptr };
    CCScale9Sprite* m_tabBorders[TAB_COUNT] = { nullptr };
    int m_selectedTab = 0;

    bool init() override {
        if (!Popup::init(420.f, 260.f)) return false;
        this->setTitle("Lunar Menu");

        constexpr float SIDE_W = 126.f;
        constexpr float LIST_H = 204.f;
        constexpr float ROW_H = 18.f;
        constexpr float SIDE_X = 14.f;
        constexpr float SIDE_Y = 18.f;

        auto sideBg = CCScale9Sprite::create("square02_001.png");
        sideBg->setContentSize({SIDE_W, LIST_H});
        sideBg->setColor({24, 34, 48});
        sideBg->setOpacity(225);
        sideBg->setAnchorPoint({0.f, 0.f});
        sideBg->setPosition({SIDE_X, SIDE_Y});
        m_mainLayer->addChild(sideBg);

        auto sideBorder = CCScale9Sprite::create("square02_001.png");
        sideBorder->setContentSize({SIDE_W + 4.f, LIST_H + 4.f});
        sideBorder->setColor({95, 165, 195});
        sideBorder->setOpacity(160);
        sideBorder->setAnchorPoint({0.f, 0.f});
        sideBorder->setPosition({SIDE_X - 2.f, SIDE_Y - 2.f});
        m_mainLayer->addChild(sideBorder, -1);

        auto contentBg = CCScale9Sprite::create("square02_001.png");
        contentBg->setContentSize({256.f, LIST_H});
        contentBg->setColor({20, 28, 40});
        contentBg->setOpacity(195);
        contentBg->setAnchorPoint({0.f, 0.f});
        contentBg->setPosition({148.f, SIDE_Y});
        m_mainLayer->addChild(contentBg);

        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(tabMenu, 5);

        for (int i = 0; i < TAB_COUNT; ++i) {
            float rowY = SIDE_Y + LIST_H - (i + 0.5f) * ROW_H;
            float rowCenterX = SIDE_X + SIDE_W / 2.f;

            auto rowBg = CCScale9Sprite::create("square02_001.png");
            rowBg->setContentSize({SIDE_W - 6.f, ROW_H - 2.f});
            rowBg->setPosition({rowCenterX, rowY});
            m_mainLayer->addChild(rowBg, 2);
            m_tabBgs[i] = rowBg;

            auto rowBorder = CCScale9Sprite::create("square02_001.png");
            rowBorder->setContentSize({SIDE_W - 2.f, ROW_H + 2.f});
            rowBorder->setColor({255, 255, 255});
            rowBorder->setPosition({rowCenterX, rowY});
            m_mainLayer->addChild(rowBorder, 1);
            m_tabBorders[i] = rowBorder;

            auto hitLayer = CCNode::create();
            hitLayer->setContentSize({SIDE_W - 6.f, ROW_H - 2.f});

            auto btn = CCMenuItemSpriteExtra::create(
                hitLayer,
                this,
                menu_selector(ModMenuPopup::onSelectTab)
            );
            btn->setTag(i);
            btn->setPosition({rowCenterX, rowY});
            tabMenu->addChild(btn);

            auto lbl = CCLabelBMFont::create(m_tabNames[i], "bigFont.fnt");
            lbl->setScale(0.32f);
            lbl->setAnchorPoint({0.f, 0.5f});
            lbl->setPosition({SIDE_X + 20.f, rowY});
            m_mainLayer->addChild(lbl, 4);

            auto page = CCNode::create();
            page->setPosition({156.f, SIDE_Y + LIST_H / 2.f});
            m_mainLayer->addChild(page, 3);
            m_pages[i] = page;
        }

        // Aba LEVEL: alternadores principais sincronizados
        auto levelMenu = CCMenu::create();
        levelMenu->setPosition({120.f, 0.f});
        m_pages[0]->addChild(levelMenu);

        addGDRow(levelMenu, "Noclip", "noclip",
            this, menu_selector(ModMenuPopup::onNoclip),
            -112.f, 92.f, 45.f);
        addGDRow(levelMenu, "Speedhack", "speedhack",
            this, menu_selector(ModMenuPopup::onSpeed),
            -112.f, 92.f, 5.f);
        addGDRow(levelMenu, "Hitboxes", "hitboxes",
            this, menu_selector(ModMenuPopup::onHitbox),
            -112.f, 92.f, -35.f);

        // Demais abas do painel lateral
        addTabHint(m_pages[1], "UNIVERSAL", "Opcoes globais do jogo.", 8.f, 10.f);
        addTabHint(m_pages[2], "CREATOR", "Ferramentas do editor.", 8.f, 10.f);
        addTabHint(m_pages[3], "COSMETIC", "Ajustes visuais e temas.", 8.f, 10.f);
        addTabHint(m_pages[4], "SPEEDHACK", "Controle de velocidade do jogo.", 8.f, 10.f);
        addTabHint(m_pages[5], "ICON EFFECTS", "Efeitos nos icones e trilhas.", 8.f, 10.f);
        addTabHint(m_pages[6], "LABELS", "Indicadores na tela de jogo.", 8.f, 10.f);
        addTabHint(m_pages[7], "SHORTCUTS", "Atalhos rapidos de acao.", 8.f, 10.f);
        addTabHint(m_pages[8], "CONFIG", "Configuracoes do Lunar Menu.", 8.f, 10.f);
        addTabHint(m_pages[9], "SEARCH", "Busca rapida de opcoes.", 8.f, 10.f);
        addTabHint(m_pages[10], "FAVOURITES", "Suas opcoes favoritas.", 8.f, 10.f);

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
                m_tabBgs[i]->setColor(active ? ccColor3B{42, 54, 72} : ccColor3B{18, 25, 36});
                m_tabBgs[i]->setOpacity(active ? 245 : 195);
            }
            if (m_tabBorders[i]) {
                m_tabBorders[i]->setVisible(active);
                m_tabBorders[i]->setOpacity(active ? 230 : 0);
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
    struct Fields {
        CCNode* panel = nullptr;
        CCMenuItemSpriteExtra* tab = nullptr;
        bool open = false;
    };

    void customSetup() {
        PauseLayer::customSetup();
        auto win = CCDirector::get()->getWinSize();
        constexpr float H = 140.f;

        auto panel = CCNode::create();
        panel->setPosition({-PW, win.height / 2.f});

        auto bg = CCScale9Sprite::create("square02_001.png");
        bg->setContentSize({PW, H});
        bg->setOpacity(190);
        bg->setPosition({PW / 2.f, 0.f});
        panel->addChild(bg);

        auto panelMenu = CCMenu::create();
        panelMenu->setContentSize({PW, H});
        panelMenu->setAnchorPoint({0.5f, 0.5f});
        panelMenu->setPosition({PW / 2.f, 0.f});
        panel->addChild(panelMenu);

        addGDRow(panelMenu, "Noclip", "noclip",
            this, menu_selector(LunarPause::onNoclip),
            12.f, PW - 34.f, H / 2.f + 40.f);
        addGDRow(panelMenu, "Speedhack", "speedhack",
            this, menu_selector(LunarPause::onSpeed),
            12.f, PW - 34.f, H / 2.f);
        addGDRow(panelMenu, "Hitboxes", "hitboxes",
            this, menu_selector(LunarPause::onHitbox),
            12.f, PW - 34.f, H / 2.f - 40.f);

        // Único botão para abrir e fechar o painel deslizante
        auto tab = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(">", "bigFont.fnt", "GJ_button_02.png", 0.5f),
            this, menu_selector(LunarPause::onTogglePanel)
        );
        tab->setPosition({PW + 16.f, H / 2.f});
        panelMenu->addChild(tab);

        m_fields->panel = panel;
        m_fields->tab = tab;
        this->addChild(panel, 100);
    }

    void onNoclip(CCObject* s) { handleGDToggle(s, "noclip"); }
    void onSpeed(CCObject* s) { handleGDToggle(s, "speedhack"); }
    void onHitbox(CCObject* s) { handleGDToggle(s, "hitboxes"); }

    void onTogglePanel(CCObject*) {
        m_fields->open = !m_fields->open;
        float targetX = m_fields->open ? 10.f : -PW;
        float y = m_fields->panel->getPositionY();

        m_fields->panel->stopAllActions();
        m_fields->panel->runAction(
            CCEaseExponentialOut::create(CCMoveTo::create(0.3f, ccp(targetX, y)))
        );

        if (auto spr = static_cast<ButtonSprite*>(m_fields->tab->getNormalImage())) {
            spr->setString(m_fields->open ? "<" : ">");
        }
    }
};

class $modify(LunarPlayLayer, PlayLayer) {
    struct Fields {
        bool wasOn = false;
    };

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (Mod::get()->getSavedValue<bool>("noclip", false)) return;
        PlayLayer::destroyPlayer(player, obj);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        bool on = Mod::get()->getSavedValue<bool>("hitboxes", false);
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
        bool speedOn = Mod::get()->getSavedValue<bool>("speedhack", false);
        float mult = speedOn ? SPEEDHACK_MULT : 1.f;
        CCScheduler::update(dt * mult);
    }
};
