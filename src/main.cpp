#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;

static bool g_noclip = false;
static bool g_speedOn = false;
static float g_speed = 1.0f;

static void salvar() {
    Mod::get()->setSavedValue("noclip", g_noclip);
    Mod::get()->setSavedValue("speed-on", g_speedOn);
    Mod::get()->setSavedValue("speed", g_speed);
}

$on_mod(Loaded) {
    g_noclip = Mod::get()->getSavedValue<bool>("noclip", false);
    g_speedOn = Mod::get()->getSavedValue<bool>("speed-on", false);
    g_speed = Mod::get()->getSavedValue<float>("speed", 1.0f);
}

class ModMenu : public geode::Popup {
protected:
    CCLabelBMFont* m_speedLabel = nullptr;

    bool init() {
        if (!Popup::init(260.f, 180.f)) return false;
        this->setTitle("Mod Menu");

        addToggle("Noclip", 125.f, &g_noclip);
        addToggle("Speedhack", 90.f, &g_speedOn);

        m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_speedLabel->setScale(0.5f);
        m_speedLabel->setPosition({130.f, 45.f});
        m_mainLayer->addChild(m_speedLabel);
        updateLabel();

        addSpeedButton("-", 70.f, -0.1f);
        addSpeedButton("+", 190.f, 0.1f);
        return true;
    }

    void addToggle(char const* name, float y, bool* value) {
        auto toggle = CCMenuItemExt::createTogglerWithStandardSprites(
            0.8f, [value](CCMenuItemToggler* t) {
                *value = !t->isToggled();
                salvar();
            }
        );
        toggle->toggle(*value);
        toggle->setPosition({60.f, y});
        m_buttonMenu->addChild(toggle);

        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(0.5f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition({85.f, y});
        m_mainLayer->addChild(label);
    }

    void addSpeedButton(char const* text, float x, float step) {
        auto button = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create(text),
            [this, step](CCMenuItemSpriteExtra*) {
                g_speed = std::clamp(g_speed + step, 0.1f, 3.0f);
                updateLabel();
                salvar();
            }
        );
        button->setPosition({x, 45.f});
        m_buttonMenu->addChild(button);
    }

    void updateLabel() {
        m_speedLabel->setString(fmt::format("{:.1f}x", g_speed).c_str());
    }

public:
    static ModMenu* create() {
        auto ret = new ModMenu();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(MenuPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto button = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("MENU"),
            [](CCMenuItemSpriteExtra*) {
                ModMenu::create()->show();
            }
        );
        auto menu = CCMenu::create();
        menu->setPosition({45.f, 30.f});
        button->setPosition({0.f, 0.f});
        menu->addChild(button);
        this->addChild(menu, 10);
    }
};

class $modify(MenuPlayLayer, PlayLayer) {
    struct Fields {
        bool usedHack = false;
    };

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (g_noclip && object != m_anticheatSpike) {
            m_fields->usedHack = true;
            return;
        }
        PlayLayer::destroyPlayer(player, object);
    }

    void postUpdate(float dt) {
        if (g_noclip || g_speedOn) m_fields->usedHack = true;
        PlayLayer::postUpdate(dt);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->usedHack = false;
    }

    void levelComplete() {
        // modo seguro: não salva a vitória se usou hack
        bool wasTest = m_isTestMode;
        if (m_fields->usedHack) m_isTestMode = true;
        PlayLayer::levelComplete();
        m_isTestMode = wasTest;
    }
};

class $modify(CCScheduler) {
    void update(float dt) {
        if (g_speedOn && PlayLayer::get()) dt *= g_speed;
        CCScheduler::update(dt);
    }
};
