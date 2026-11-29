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
    std::vector<CCNode*> m_pages[2];
    ButtonSprite* m_tabs[2] = {nullptr, nullptr};

    bool init() {
        if (!Popup::init(340.f, 200.f)) return false;
        this->setTitle("Mod Menu");

        addTab(0, "Jogador", 125.f);
        addTab(1, "Velocidade", 85.f);

        // aba 0: Jogador
        addToggle(0, "Noclip", 120.f, &g_noclip);

        // aba 1: Velocidade
        addToggle(1, "Speedhack", 120.f, &g_speedOn);

        m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_speedLabel->setScale(0.5f);
        m_speedLabel->setPosition({220.f, 70.f});
        m_mainLayer->addChild(m_speedLabel);
        m_pages[1].push_back(m_speedLabel);
        updateLabel();

        addSpeedButton("-", 170.f, -0.1f);
        addSpeedButton("+", 270.f, 0.1f);

        showTab(0);
        return true;
    }

    void addTab(int index, char const* name, float y) {
        m_tabs[index] = ButtonSprite::create(name);
        m_tabs[index]->setScale(0.6f);

        auto button = CCMenuItemExt::createSpriteExtra(
            m_tabs[index],
            [this, index](CCMenuItemSpriteExtra*) {
                showTab(index);
            }
        );
        button->setPosition({60.f, y});
        m_buttonMenu->addChild(button);
    }

    void showTab(int index) {
        for (int i = 0; i < 2; i++) {
            for (auto node : m_pages[i]) node->setVisible(i == index);
            m_tabs[i]->setColor(i == index ? ccc3(255, 255, 255) : ccc3(110, 110, 110));
        }
    }

    void addToggle(int page, char const* name, float y, bool* value) {
        auto toggle = CCMenuItemExt::createTogglerWithStandardSprites(
            0.8f, [value](CCMenuItemToggler* t) {
                *value = !t->isToggled();
                salvar();
            }
        );
        toggle->toggle(*value);
        toggle->setPosition({150.f, y});
        m_buttonMenu->addChild(toggle);
        m_pages[page].push_back(toggle);

        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(0.5f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition({175.f, y});
        m_mainLayer->addChild(label);
        m_pages[page].push_back(label);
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
        button->setPosition({x, 70.f});
        m_buttonMenu->addChild(button);
        m_pages[1].push_back(button);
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
