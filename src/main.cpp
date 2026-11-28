#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

CCMenuItemSpriteExtra* createCustomButton(
    CCObject* target,
    SEL_MenuHandler selector,
    const std::string& text,
    const std::string& iconSprite,
    CCSize size = {140.f, 22.f},
    bool withBorder = false
) {
    auto container = CCNode::create();
    container->setContentSize(size);

    // Fundo escuro
    auto bg = CCScale9Sprite::create("square02b_001.png");
    bg->setContentSize(size);
    bg->setPosition(size / 2.f);
    bg->setColor({20, 24, 30});
    bg->setOpacity(230);
    container->addChild(bg, 0);

    // Borda opcional
    if (withBorder) {
        auto border = CCScale9Sprite::create("GJ_square07.png");
        border->setContentSize(size);
        border->setPosition(size / 2.f);
        container->addChild(border, 2);
    }

    // Ícone à esquerda
    auto icon = CCSprite::createWithSpriteFrameName(iconSprite.c_str());
    if (!icon) {
        icon = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
    }
    if (icon) {
        float maxH = size.height - 6.f;
        icon->setScale(maxH / icon->getContentSize().height);
        icon->setPosition({14.f, size.height / 2.f});
        container->addChild(icon, 1);
    }

    // Texto do botão
    auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
    label->setAnchorPoint({0.f, 0.5f});
    label->setPosition({27.f, size.height / 2.f + 1.f});
    label->limitLabelWidth(size.width - 33.f, 0.38f, 0.1f);
    container->addChild(label, 1);

    return CCMenuItemSpriteExtra::create(container, target, selector);
}

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto menu = CCMenu::create();
        menu->setPosition({100.f, 100.f});
        this->addChild(menu, 10);

        auto btn = createCustomButton(
            this,
            menu_selector(MyMenuLayer::onMyButton),
            "ATIVAR",
            "GJ_playBtn2_001.png",
            {140.f, 22.f},
            true
        );
        menu->addChild(btn);

        return true;
    }

    void onMyButton(CCObject*) {
        FLAlertLayer::create("Botao", "Clicaste no botao!", "OK")->show();
    }
};
