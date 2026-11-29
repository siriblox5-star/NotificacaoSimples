// language: C++, file: main.cpp, target: Geode SDK 1.9.1 / GD 2.2091 Android
// *layout ajustado, clicável. membros agora dentro do struct Fields conforme regra do Geode.*
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(ModMenuLayer, MenuLayer) {
    // O Geode exige que variáveis customizadas fiquem em struct Fields
    struct Fields {
        bool m_noclip      = true;
        bool m_auto_jump   = false;
        bool m_jump_hack   = false;
        bool m_speed_hack  = false;
        bool m_god_mode    = false;
        bool m_hitbox_mult = false;
        int  m_current_tab = 0;

        CCNode* m_content_node = nullptr;
        CCMenu* m_tab_menu     = nullptr;
    };

    bool init() {
        if (!MenuLayer::init()) return false;

        auto win = CCDirector::sharedDirector()->getWinSize();

        // Painel reduzido
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 340.f, 280.f });
        bg->setPosition({ win.width / 2, win.height / 2 });
        this->addChild(bg, 100);

        auto title = CCLabelBMFont::create("Mod Menu", "goldFont.fnt");
        title->setScale(0.85f);
        title->setPosition({ win.width / 2, win.height / 2 + 120.f });
        this->addChild(title, 101);

        // Botão fechar
        auto closeBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png"),
            this, menu_selector(ModMenuLayer::onClose));
        closeBtn->setPosition({ win.width / 2 + 155.f, win.height / 2 + 125.f });
        
        auto closeMenu = CCMenu::create();
        closeMenu->addChild(closeBtn);
        closeMenu->setPosition({ 0, 0 });
        this->addChild(closeMenu, 102);

        // Container do conteúdo
        m_fields->m_content_node = CCNode::create();
        m_fields->m_content_node->setPosition({ win.width / 2, win.height / 2 });
        this->addChild(m_fields->m_content_node, 101);

        // Menu de abas
        m_fields->m_tab_menu = CCMenu::create();
        m_fields->m_tab_menu->setPosition({ 0, 0 });
        this->addChild(m_fields->m_tab_menu, 102);

        const char* tabs[] = { "Player", "Level", "Misc" };
        float tab_w = 95.f;
        float start_x = win.width / 2 - tab_w;
        
        for (int i = 0; i < 3; i++) {
            auto btnSprite = ButtonSprite::create(tabs[i], "bigFont.fnt", "GJ_button_01.png", 0.5f);
            auto tabBtn = CCMenuItemSpriteExtra::create(btnSprite, this, menu_selector(ModMenuLayer::onTab));
            tabBtn->setTag(i);
            tabBtn->setPosition({ start_x + tab_w * i, win.height / 2 + 85.f });
            m_fields->m_tab_menu->addChild(tabBtn);
        }

        auto line = CCSprite::createWithSpriteFrameName("GJ_line_001.png");
        if (line) {
            line->setScaleX(0.9f);
            line->setPosition({ win.width / 2, win.height / 2 + 60.f });
            this->addChild(line, 102);
        }

        this->updateTabVisuals();
        this->refreshContent();
        return true;
    }

    void onClose(CCObject*) {
        this->setVisible(false);
    }

    void onTab(CCObject* sender) {
        m_fields->m_current_tab = static_cast<CCNode*>(sender)->getTag();
        this->updateTabVisuals();
        this->refreshContent();
    }

    void updateTabVisuals() {
        if (!m_fields->m_tab_menu) return;
        auto children = m_fields->m_tab_menu->getChildren();
        if (!children) return;
        
        for (unsigned int i = 0; i < children->count(); i++) {
            auto btn = static_cast<CCMenuItemSpriteExtra*>(children->objectAtIndex(i));
            auto spr = static_cast<ButtonSprite*>(btn->getNormalImage());
            if ((int)i == m_fields->m_current_tab) {
                spr->setColor({ 255, 255, 255 });
            } else {
                spr->setColor({ 120, 120, 120 });
            }
        }
    }

    void refreshContent() {
        if (!m_fields->m_content_node) return;
        m_fields->m_content_node->removeAllChildren();

        if (m_fields->m_current_tab == 0) { // Player
            this->drawSectionHeader("MOVEMENT", 45.f);
            this->drawToggleItem("Noclip",     20.f, &m_fields->m_noclip);
            this->drawToggleItem("Auto Jump",  -5.f, &m_fields->m_auto_jump);
            this->drawToggleItem("Jump Hack", -30.f, &m_fields->m_jump_hack);
            this->drawToggleItem("Speed Hack",-55.f, &m_fields->m_speed_hack);
            
            this->drawSectionHeader("GAMEPLAY", -85.f);
            this->drawToggleItem("God Mode",           -110.f, &m_fields->m_god_mode);
            this->drawToggleItem("Hitbox Multiplier",  -135.f, &m_fields->m_hitbox_mult);
        } 
        else if (m_fields->m_current_tab == 1) { // Level
            this->drawSectionHeader("START POS", 45.f);
            this->drawToggleItem("Auto Place", 20.f, nullptr); 
            this->drawToggleItem("Set Start Pos", -5.f, nullptr);
        } 
        else { // Misc
            this->drawSectionHeader("SYSTEM", 45.f);
            this->drawToggleItem("FPS Bypass", 20.f, nullptr);
            this->drawToggleItem("Discord RPC", -5.f, nullptr);
        }
    }

    void drawSectionHeader(const char* text, float y) {
        auto lbl = CCLabelBMFont::create(text, "chatFont.fnt");
        lbl->setScale(0.55f);
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setPosition({ -150.f, y });
        m_fields->m_content_node->addChild(lbl);
    }

    void drawToggleItem(const char* text, float y, bool* state) {
        auto lbl = CCLabelBMFont::create(text, "bigFont.fnt");
        lbl->setScale(0.5f);
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setPosition({ -150.f, y });
        m_fields->m_content_node->addChild(lbl);

        if (state) {
            auto offSpr = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
            auto onSpr  = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
            
            auto toggle = CCMenuItemToggler::create(offSpr, onSpr, this, menu_selector(ModMenuLayer::onToggle));
            toggle->setPosition({ 135.f, y });
            toggle->setTag(reinterpret_cast<intptr_t>(state));
            toggle->toggle(*state);
            toggle->setScale(0.85f);
            
            auto menu = CCMenu::create();
            menu->addChild(toggle);
            m_fields->m_content_node->addChild(menu);
        } else {
            auto offSpr = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
            offSpr->setPosition({ 135.f, y });
            offSpr->setScale(0.85f);
            m_fields->m_content_node->addChild(offSpr);
        }
    }

    void onToggle(CCObject* sender) {
        auto toggle = static_cast<CCMenuItemToggler*>(sender);
        auto state = reinterpret_cast<bool*>(toggle->getTag());
        if (state) {
            *state = !*state;
            toggle->toggle(*state);
        }
    }
};
