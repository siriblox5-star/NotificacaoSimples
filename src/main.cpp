// Lunar Menu - Geode 6.0.0 / GD 2.2091
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/SimpleTextArea.hpp>
#include <algorithm>

using namespace geode::prelude;

static bool  g_noclip = false;
static float g_speed  = 1.0f;

class LunarPopup;
static LunarPopup* g_openPopup = nullptr;

// ---------------- MENU ----------------
class LunarPopup : public Popup {
protected:
    CCLabelBMFont* m_speedLabel = nullptr;

    bool init() {
        if (!Popup::init(330.f, 235.f)) return false;

        this->setTitle("Lunar Menu");

        // Parágrafo dentro do menu (SimpleTextArea do Geode)
        auto paragraph = SimpleTextArea::create(
            "Configure as opcoes abaixo para testar fases e treinar sua gameplay.",
            "chatFont.fnt",
            0.85f,
            280.f
        );
        paragraph->setAlignment(CCTextAlignment::kCCTextAlignmentCenter);
        paragraph->setPosition({ 165.f, 175.f });
        m_mainLayer->addChild(paragraph, 10);

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        m_mainLayer->addChild(menu, 10);

        // Noclip
        this->addText("Noclip", { 95.f, 125.f });
        auto toggle = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(LunarPopup::onNoclip), 0.8f);
        toggle->setPosition({ 235.f, 125.f });
        toggle->toggle(g_noclip);
        menu->addChild(toggle);

        // Velocidade
        this->addText("Velocidade", { 165.f, 85.f });

        auto minus = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("-"), this, menu_selector(LunarPopup::onMinus));
        minus->setPosition({ 85.f, 45.f });
        menu->addChild(minus);

        auto plus = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("+"), this, menu_selector(LunarPopup::onPlus));
        plus->setPosition({ 245.f, 45.f });
        menu->addChild(plus);

        m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_speedLabel->setScale(0.6f);
        m_speedLabel->setPosition({ 165.f, 45.f });
        m_mainLayer->addChild(m_speedLabel, 10);
        this->updateSpeed();

        return true;
    }

    void onExit() override {
        if (g_openPopup == this) {
            g_openPopup = nullptr;
        }
        Popup::onExit();
    }

    void addText(const char* text, CCPoint pos) {
        auto label = CCLabelBMFont::create(text, "bigFont.fnt");
        label->setScale(0.5f);
        label->setPosition(pos);
        m_mainLayer->addChild(label, 10);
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
        if (popup->init()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }

    static void toggleOpen() {
        if (g_openPopup) {
            auto popup = g_openPopup;
            g_openPopup = nullptr;
            popup->removeFromParent();
            return;
        }
        if (auto popup = LunarPopup::create()) {
            g_openPopup = popup;
            popup->show();
        }
    }
};

// ---------------- NOCLIP ----------------
class $modify(LunarPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (g_noclip && object != m_anticheatSpike) return;
        PlayLayer::destroyPlayer(player, object);
    }
};

// ---------------- SPEEDHACK (só dentro da fase) ----------------
class $modify(LunarScheduler, CCScheduler) {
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
            btn->setID("lunar-menu-btn"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onLunar(CCObject*) {
        LunarPopup::toggleOpen();
    }
};

// ---------------- BOTÃO NO PAUSE (ABRE E FECHA) ----------------
class $modify(LunarPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        if (auto menu = this->getChildByID("right-button-menu")) {
            auto spr = ButtonSprite::create("L");
            spr->setScale(0.6f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(LunarPauseLayer::onLunar));
            btn->setID("lunar-pause-btn"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
    }

    void onLunar(CCObject*) {
        LunarPopup::toggleOpen();
    }
};
