// Lunar Menu (básico) - Geode 6.0.0 / GD 2.2091
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/ui/Popup.hpp>
#include <algorithm>

using namespace geode::prelude;

static bool  g_noclip = false;
static float g_speed  = 1.0f;

// ---------------- MENU ----------------
class LunarPopup : public Popup {
protected:
    CCLabelBMFont* m_speedLabel = nullptr;

    bool setupMenu() {
        if (!Popup::init(300.f, 200.f)) return false;
        this->setTitle("Lunar Menu");

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        m_mainLayer->addChild(menu);

        // Noclip
        this->addText("Noclip", { 90.f, 130.f });
        auto toggle = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(LunarPopup::onNoclip), 0.8f);
        toggle->setPosition({ 210.f, 130.f });
        toggle->toggle(g_noclip);
        menu->addChild(toggle);

        // Velocidade
        this->addText("Velocidade", { 150.f, 90.f });

        auto minus = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("-"), this, menu_selector(LunarPopup::onMinus));
        minus->setPosition({ 80.f, 50.f });
        menu->addChild(minus);

        auto plus = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("+"), this, menu_selector(LunarPopup::onPlus));
        plus->setPosition({ 220.f, 50.f });
        menu->addChild(plus);

        m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_speedLabel->setScale(0.6f);
        m_speedLabel->setPosition({ 150.f, 50.f });
        m_mainLayer->addChild(m_speedLabel);
        this->updateSpeed();

        return true;
    }

    void addText(const char* text, CCPoint pos) {
        auto label = CCLabelBMFont::create(text, "bigFont.fnt");
        label->setScale(0.5f);
        label->setPosition(pos);
        m_mainLayer->addChild(label);
    }

    void updateSpeed() {
        auto text = fmt::format("{:.2f}x", g_speed);
        m_speedLabel->setString(text.c_str());
    }

    void onNoclip(CCObject*) {
        g_noclip = !g_noclip;
    }

    void onMinus(CCObject*) {
        g_speed = std::max(0.25f, g_speed - 0.25f);
        this->updateSpeed();
    }

    void onPlus(CCObject*) {
        g_speed = std::min(3.0f, g_speed + 0.25f);
        this->updateSpeed();
    }

public:
    static LunarPopup* create() {
        auto popup = new LunarPopup();
        if (popup->setupMenu()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

// ---------------- NOCLIP ----------------
class $modify(PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        // o espinho de anticheat do jogo precisa passar normalmente
        if (g_noclip && object != m_anticheatSpike) return;
        PlayLayer::destroyPlayer(player, object);
    }
};

// ---------------- SPEEDHACK (só dentro da fase) ----------------
class $modify(CCScheduler) {
    void update(float dt) {
        if (PlayLayer::get()) dt *= g_speed;
        CCScheduler::update(dt);
    }
};

// ---------------- BOTÃO NO MENU PRINCIPAL ----------------
class $modify(LunarMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (auto menu = this->getChildByID("bottom-menu")) {
            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Lunar"), this,
                menu_selector(LunarMenuLayer::onLunar));
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onLunar(CCObject*) {
        if (auto popup = LunarPopup::create()) popup->show();
    }
};

// ---------------- BOTÃO NO PAUSE ----------------
class $modify(LunarPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        if (auto menu = this->getChildByID("right-button-menu")) {
            auto spr = ButtonSprite::create("L");
            spr->setScale(0.6f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(LunarPauseLayer::onLunar));
            menu->addChild(btn);
            menu->updateLayout();
        }
    }

    void onLunar(CCObject*) {
        if (auto popup = LunarPopup::create()) popup->show();
    }
};
