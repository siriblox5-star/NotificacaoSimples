// language: C++, file: menu_static_android.cpp, target: Geode SDK 1.9.1 / GD 2.2091 Android
// *puro visual. nenhum estado, nenhum callback, nenhum toggle funcional.
//  só desenha a forma do menu. lógica depois.*
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(LayoutMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto win = CCDirector::sharedDirector()->getWinSize();

        // fundo do painel
        auto panel = CCScale9Sprite::create("GJ_square01.png");
        panel->setContentSize({ 340.f, 340.f });
        panel->setPosition({ win.width / 2, win.height / 2 });
        panel->setColor({ 18, 20, 26 });
        panel->setOpacity(245);
        this->addChild(panel, 100);

        // título
        auto title = CCLabelBMFont::create("LUNAR", "bigFont.fnt");
        title->setScale(0.9f);
        title->setPosition({ win.width / 2, win.height / 2 + 140.f });
        this->addChild(title, 101);

        // linha divisória sob o título
        auto line = CCSprite::createWithSpriteFrameName("GJ_line_001.png");
        if (line) {
            line->setScaleX(0.9f);
            line->setPosition({ win.width / 2, win.height / 2 + 115.f });
            line->setColor({ 60, 90, 140 });
            this->addChild(line, 101);
        }

        // abas (só desenho — não trocam conteúdo, é um mock)
        const char* tabs[] = { "Aimbot", "Visuals", "Misc" };
        float tab_w = 95.f;
        float start_x = win.width / 2 - tab_w;
        for (int i = 0; i < 3; i++) {
            auto lbl = CCLabelBMFont::create(tabs[i], "bigFont.fnt");
            lbl->setScale(0.5f);
            lbl->setPosition({ start_x + tab_w * i, win.height / 2 + 90.f });
            lbl->setColor(i == 0 ? ccColor3B{ 88, 166, 255 } : ccColor3B{ 140, 150, 165 });
            this->addChild(lbl, 102);

            if (i == 0) {
                auto underline = CCSprite::createWithSpriteFrameName("GJ_line_001.png");
                if (underline) {
                    underline->setScaleX(0.35f);
                    underline->setPosition({ start_x + tab_w * i, win.height / 2 + 75.f });
                    underline->setColor({ 88, 166, 255 });
                    this->addChild(underline, 102);
                }
            }
        }

        // conteúdo mock — seções e itens só texto, sem toggle
        this->drawSectionHeader("TARGET", win.height / 2 + 45.f);
        this->drawItem("Enable Aimbot", win.height / 2 + 20.f);
        this->drawItem("Silent Aim",    win.height / 2 - 5.f);
        this->drawItem("Smooth",        win.height / 2 - 30.f);
        this->drawItem("FOV",           win.height / 2 - 55.f);
        this->drawItem("Target Bone",   win.height / 2 - 80.f);

        this->drawSectionHeader("LIMITS", win.height / 2 - 115.f);
        this->drawItem("Max Distance",     win.height / 2 - 140.f);
        this->drawItem("Visibility Check", win.height / 2 - 165.f);

        return true;
    }

    // cabeçalho de seção — texto pequeno, cor apagada
    void drawSectionHeader(const char* text, float y) {
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto lbl = CCLabelBMFont::create(text, "chatFont.fnt");
        lbl->setScale(0.6f);
        lbl->setColor({ 120, 130, 150 });
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setPosition({ win.width / 2 - 150.f, y });
        this->addChild(lbl, 102);
    }

    // item — texto à esquerda, espaço de toggle à direita (sem sprite, só vazio)
    void drawItem(const char* text, float y) {
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto lbl = CCLabelBMFont::create(text, "chatFont.fnt");
        lbl->setScale(0.85f);
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setPosition({ win.width / 2 - 150.f, y });
        this->addChild(lbl, 102);

        // slot vazio do toggle (retângulo escuro) — só forma
        auto slot = CCScale9Sprite::create("GJ_square02.png");
        slot->setContentSize({ 22.f, 22.f });
        slot->setPosition({ win.width / 2 + 130.f, y });
        slot->setColor({ 30, 34, 42 });
        slot->setOpacity(255);
        this->addChild(slot, 102);
    }
};
