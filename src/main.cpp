// language: C++, file: main.cpp, target: Geode SDK 1.9.1 / GD 2.2091 Android
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(ModMenuLayer, MenuLayer) {
    struct Fields {
        CCNode* m_menu_root = nullptr;
        bool    m_is_open = false; // Começa fechado, só o botão fica na tela
    };

    bool init() {
        if (!MenuLayer::init()) return false;

        auto win = CCDirector::sharedDirector()->getWinSize();

        // --- Raiz do Painel (O Menu em si) ---
        m_fields->m_menu_root = CCNode::create();
        m_fields->m_menu_root->setPosition({ win.width / 2, win.height / 2 });
        m_fields->m_menu_root->setVisible(false); // Escondido no início
        this->addChild(m_fields->m_menu_root, 100);

        // Fundo do painel
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 360.f, 350.f });
        bg->setPosition({ 0, 0 });
        m_fields->m_menu_root->addChild(bg);

        // Título
        auto title = CCLabelBMFont::create("Mod Menu", "goldFont.fnt");
        title->setScale(0.85f);
        title->setPosition({ 0, 145.f });
        m_fields->m_menu_root->addChild(title);

        // Abas (Decorativas por enquanto)
        const char* tabs[] = { "Player", "Level", "Misc" };
        float tab_w = 105.f;
        float start_x = -tab_w;
        for (int i = 0; i < 3; i++) {
            auto btnSprite = ButtonSprite::create(tabs[i], "bigFont.fnt", "GJ_button_01.png", 0.55f);
            if (i != 0) btnSprite->setColor({ 120, 120, 120 }); // Aba inativa escura
            btnSprite->setPosition({ start_x + tab_w * i, 105.f });
            m_fields->m_menu_root->addChild(btnSprite);
        }

        // Linha divisória
        auto line = CCSprite::createWithSpriteFrameName("GJ_line_001.png");
        if (line) {
            line->setScaleX(0.95f);
            line->setPosition({ 0, 75.f });
            m_fields->m_menu_root->addChild(line);
        }

        // --- Botão Flutuante (O que abre e fecha) ---
        auto floatBtnSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!floatBtnSpr) {
            // Fallback caso o sprite não carregue
            floatBtnSpr = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        }

        auto floatBtn = CCMenuItemSpriteExtra::create(
            floatBtnSpr, this, menu_selector(ModMenuLayer::onToggleMenu));
        
        floatBtn->setScale(0.8f);
        floatBtn->setPosition({ win.width - 40.f, win.height - 40.f }); // Canto superior direito

        auto floatMenu = CCMenu::create();
        floatMenu->addChild(floatBtn);
        floatMenu->setPosition({ 0, 0 });
        this->addChild(floatMenu, 200); // Z-order alto pra ficar por cima de tudo

        return true;
    }

    void onToggleMenu(CCObject*) {
        m_fields->m_is_open = !m_fields->m_is_open;
        m_fields->m_menu_root->setVisible(m_fields->m_is_open);
        
        // Feedback visual (muda a cor do botão quando aberto)
        auto floatMenu = this->getChildByTag(200); // Pega o menu do botão
        if (floatMenu) {
            auto btn = static_cast<CCMenuItemSpriteExtra*>(floatMenu->getChildByTag(0));
            // Como o botão não tem tag, usamos o cast direto do primeiro filho
            if (auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(floatMenu->getChildren()->objectAtIndex(0))) {
                item->setColor(m_fields->m_is_open ? ccColor3B{ 100, 255, 100 } : ccColor3B{ 255, 255, 255 });
            }
        }
    }
};
