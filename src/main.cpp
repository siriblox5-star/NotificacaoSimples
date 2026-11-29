// language: C++, file: menu_native_style.cpp, target: Geode SDK 1.9.1 / GD 2.2091 Android
// *só layout. usa os widgets e sprites nativos do GD — sem estilo custom.
//  nenhum estado, nenhum callback, nenhum toggle funcional.*
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(NativeLayoutLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto win = CCDirector::sharedDirector()->getWinSize();

        // fundo nativo do menu do GD — mesmo popup de "Options"
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 360.f, 380.f });
        bg->setPosition({ win.width / 2, win.height / 2 });
        this->addChild(bg, 100);

        // título no estilo nativo
        auto title = CCLabelBMFont::create("Mod Menu", "goldFont.fnt");
        title->setScale(0.9f);
        title->setPosition({ win.width / 2, win.height / 2 + 160.f });
        this->addChild(title, 101);

        // botão de fechar (canto sup. dir.) — sprite nativo
        auto closeBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png"),
            this, nullptr);
        closeBtn->setPosition({ win.width / 2 + 165.f, win.height / 2 + 165.f });
        auto closeMenu = CCMenu::create();
        closeMenu->addChild(closeBtn);
        closeMenu->setPosition({ 0, 0 });
        this->addChild(closeMenu, 102);

        // abas nativas — mesmo estilo dos botões de categoria do editor/options
        const char* tabs[] = { "Player", "Level", "Misc" };
        float tab_w = 110.f;
        float start_x = win.width / 2 - tab_w;
        auto tabMenu = CCMenu::create();
        for (int i = 0; i < 3; i++) {
            auto btnSprite = ButtonSprite::create(tabs[i], "bigFont.fnt", "GJ_button_01.png", 0.55f);
            auto tabBtn = CCMenuItemSpriteExtra::create(btnSprite, this, nullptr);
            tabBtn->setPosition({ start_x + tab_w * i, win.height / 2 + 120.f });
            tabBtn->setTag(i);
            tabMenu->addChild(tabBtn);

            if (i != 0) {
                btnSprite->setColor({ 140, 140, 140 });
            }
        }
        tabMenu->setPosition({ 0, 0 });
        this->addChild(tabMenu, 102);

        // linha nativa de separação
        auto line = CCSprite::createWithSpriteFrameName("GJ_line_001.png");
        if (line) {
            line->setScaleX(0.95f);
            line->setPosition({ win.width / 2, win.height / 2 + 90.f });
            this->addChild(line, 102);
        }

        // conteúdo mock — itens nativos, cada um com toggle sprite do GD
        this->drawNativeSection("MOVEMENT", win.height / 2 + 60.f);
        this->drawNativeItem("Noclip",     win.height / 2 + 35.f, true);
        this->drawNativeItem("Auto Jump",  win.height / 2 + 5.f,  false);
        this->drawNativeItem("Jump Hack",  win.height / 2 - 25.f, false);
        this->drawNativeItem("Speed Hack", win.height / 2 - 55.f, false);

        this->drawNativeSection("GAMEPLAY", win.height / 2 - 90.f);
        this->drawNativeItem("God Mode",           win.height / 2 - 115.f, false);
        this->drawNativeItem("Hitbox Multiplier",  win.height / 2 - 145.f, false);
        this->drawNativeItem("Instant Complete",   win.height / 2 - 175.f, false);

        return true;
    }

    // cabeçalho em fonte nativa (chatFont) + linha decorativa
    void drawNativeSection(const char* text, float y) {
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto lbl = CCLabelBMFont::create(text, "chatFont.fnt");
        lbl->setScale(0.55f);
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setPosition({ win.width / 2 - 155.f, y });
        this->addChild(lbl, 102);
    }

    // item nativo: texto à esquerda + toggle sprite real do GD à direita
    // (GJ_checkOn_001.png / GJ_checkOff_001.png — os mesmos do "Options")
    void drawNativeItem(const char* text, float y, bool on) {
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto lbl = CCLabelBMFont::create(text, "bigFont.fnt");
        lbl->setScale(0.5f);
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setPosition({ win.width / 2 - 150.f, y });
        this->addChild(lbl, 102);

        const char* frame = on ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png";
        auto toggle = CCSprite::createWithSpriteFrameName(frame);
        if (toggle) {
            toggle->setPosition({ win.width / 2 + 140.f, y });
            toggle->setScale(0.9f);
            this->addChild(toggle, 102);
        }
    }
};
