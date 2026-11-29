#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;

namespace LM {
    inline bool noclip = false;
    inline bool hitbox = false;
    inline float speed = 1.f;
}

// ---------- Noclip ----------
class $modify(LMPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* p, GameObject* o) {
        if (LM::noclip) return;
        PlayLayer::destroyPlayer(p, o);
    }

    // ---------- Hitbox ----------
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (LM::hitbox) {
            m_isDebugDrawEnabled = true;
            this->updateDebugDraw();
        } else if (m_isDebugDrawEnabled) {
            m_isDebugDrawEnabled = false;
            this->updateDebugDraw();
        }
    }
};

// ---------- Speedhack ----------
class $modify(LMScheduler, CCScheduler) {
    void update(float dt) {
        auto scene = CCDirector::get()->getRunningScene();
        bool paused = scene && scene->getChildByType<PauseLayer>(0);
        // não acelera/desacelera o menu de pausa
        CCScheduler::update(paused ? dt : dt * LM::speed);
    }
};

// ---------- Menu na pausa ----------
class $modify(LMPause, PauseLayer) {
    struct Fields {
        CCNode* panel = nullptr;
        CCLabelBMFont* speedLabel = nullptr;
        bool open = false;
    };

    void customSetup() {
        PauseLayer::customSetup();

        auto win = CCDirector::get()->getWinSize();
        float w = 150.f, h = win.height * 0.75f;

        auto panel = CCNode::create();
        panel->setID("lm-panel");
        panel->setPosition({-w, 0});
        m_fields->panel = panel;

        auto bg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
        bg->setContentSize({w, h});
        bg->setColor({0, 0, 0});
        bg->setOpacity(190);
        bg->setPosition({w / 2, win.height / 2});
        panel->addChild(bg);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        panel->addChild(menu);

        float top = win.height / 2 + h / 2 - 25.f;

        auto addToggle = [&](char const* name, SEL_MenuHandler cb, bool on, float y) {
            auto lbl = CCLabelBMFont::create(name, "bigFont.fnt");
            lbl->setScale(0.45f);
            lbl->setAnchorPoint({0, 0.5f});
            lbl->setPosition({12, y});
            panel->addChild(lbl);

            auto t = CCMenuItemToggler::createWithStandardSprites(this, cb, 0.6f);
            t->toggle(on);
            t->setPosition({w - 25, y});
            menu->addChild(t);
        };

        addToggle("Noclip", menu_selector(LMPause::onNoclip), LM::noclip, top);
        addToggle("Hitbox", menu_selector(LMPause::onHitbox), LM::hitbox, top - 35);

        // Slider de velocidade (0.1x - 3.0x)
        auto sl = Slider::create(this, menu_selector(LMPause::onSpeed), 0.6f);
        sl->setValue((LM::speed - 0.1f) / 2.9f);
        sl->setPosition({w / 2, top - 90});
        panel->addChild(sl);

        auto sLbl = CCLabelBMFont::create("", "bigFont.fnt");
        sLbl->setScale(0.45f);
        sLbl->setPosition({w / 2, top - 68});
        panel->addChild(sLbl);
        m_fields->speedLabel = sLbl;
        this->updateSpeedLabel();

        // Botão de aba (fica pra fora do painel, visível quando fechado)
        auto tabSpr = ButtonSprite::create("LM", 30, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.6f);
        auto tab = CCMenuItemSpriteExtra::create(tabSpr, this, menu_selector(LMPause::onTab));
        tab->setPosition({w + 18, win.height / 2});
        menu->addChild(tab);

        this->addChild(panel, 100);
    }

    void updateSpeedLabel() {
        m_fields->speedLabel->setString(fmt::format("Speed: {:.2f}x", LM::speed).c_str());
    }

    void onTab(CCObject*) {
        auto& f = m_fields;
        f->open = !f->open;
        float w = 150.f;
        f->panel->stopAllActions();
        f->panel->runAction(CCEaseExponentialOut::create(
            CCMoveTo::create(0.25f, {f->open ? 0.f : -w, 0.f})
        ));
    }

    void onNoclip(CCObject* s) {
        LM::noclip = !static_cast<CCMenuItemToggler*>(s)->isToggled();
    }

    void onHitbox(CCObject* s) {
        LM::hitbox = !static_cast<CCMenuItemToggler*>(s)->isToggled();
    }

    void onSpeed(CCObject* s) {
        float v = static_cast<SliderThumb*>(s)->getValue();
        LM::speed = 0.1f + v * 2.9f;
        this->updateSpeedLabel();
    }
};
