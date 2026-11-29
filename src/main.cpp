#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <sstream>

using namespace geode::prelude;

static bool g_noclip = false;
static bool g_speedOn = false;
static float g_speed = 1.0f;
static bool g_autoPulo = false;
static bool g_aprender = false;

static float const DISTANCIA = 40.f; // maior = Auto Pulo pula mais cedo
static int const SEGURAR = 4;        // ticks segurando no Auto Aprender
static int const JANELA = 120;       // ticks testados antes da morte

struct Input { int frame; int down; int button; int p1; };
struct Pulo { int frame; int morte; };
enum class Bot { Parado, Gravando, Reproduzindo };

static std::vector<Input> g_macro;
static std::vector<Pulo> g_pulos;
static Bot g_bot = Bot::Parado;
static size_t g_index = 0;
static bool g_injetando = false;
static bool g_segurando = false;
static int g_frameMorte = -1;

static void salvar() {
    Mod::get()->setSavedValue("noclip", g_noclip);
    Mod::get()->setSavedValue("speed-on", g_speedOn);
    Mod::get()->setSavedValue("speed", g_speed);
    Mod::get()->setSavedValue("auto-pulo", g_autoPulo);
    Mod::get()->setSavedValue("aprender", g_aprender);
}

$on_mod(Loaded) {
    g_noclip = Mod::get()->getSavedValue<bool>("noclip", false);
    g_speedOn = Mod::get()->getSavedValue<bool>("speed-on", false);
    g_speed = Mod::get()->getSavedValue<float>("speed", 1.0f);
    g_autoPulo = Mod::get()->getSavedValue<bool>("auto-pulo", false);
    g_aprender = Mod::get()->getSavedValue<bool>("aprender", false);
}

static void aviso(char const* texto) {
    Notification::create(texto, NotificationIcon::Info)->show();
}

static void salvarMacro() {
    std::ostringstream out;
    for (auto& i : g_macro)
        out << i.frame << ' ' << i.down << ' ' << i.button << ' ' << i.p1 << ' ';
    Mod::get()->setSavedValue<std::string>("macro", out.str());
    aviso("Macro salva");
}

static void carregarMacro() {
    std::istringstream in(Mod::get()->getSavedValue<std::string>("macro", ""));
    g_macro.clear();
    Input i;
    while (in >> i.frame >> i.down >> i.button >> i.p1) g_macro.push_back(i);
    g_bot = Bot::Parado;
    aviso(g_macro.empty() ? "Nenhuma macro salva" : "Macro carregada");
}

class ModMenu : public geode::Popup {
protected:
    CCLabelBMFont* m_speedLabel = nullptr;
    CCLabelBMFont* m_botLabel = nullptr;
    CCLabelBMFont* m_macroLabel = nullptr;
    std::vector<CCNode*> m_pages[4];
    ButtonSprite* m_tabs[4] = {};

    bool init() {
        if (!Popup::init(340.f, 220.f)) return false;
        this->setTitle("Mod Menu");

        char const* nomes[4] = {"Player", "Universal", "Bot", "Macro"};
        for (int i = 0; i < 4; i++) addTab(i, nomes[i], 155.f - i * 35.f);

        addToggle(0, "Noclip", 130.f, &g_noclip);
        addToggle(0, "Auto Aprender", 90.f, &g_aprender);

        addToggle(1, "Speedhack", 130.f, &g_speedOn);
        m_speedLabel = addLabel(1, 220.f, 80.f);
        addButton(1, "-", 170.f, 80.f, [this] { mudarSpeed(-0.1f); });
        addButton(1, "+", 270.f, 80.f, [this] { mudarSpeed(0.1f); });

        addButton(2, "Gravar", 220.f, 150.f, [this] {
            g_macro.clear();
            g_bot = Bot::Gravando;
            atualizar();
            aviso("Reinicie a fase para gravar");
        });
        addButton(2, "Reproduzir", 220.f, 115.f, [this] {
            if (g_macro.empty()) return aviso("Macro vazia");
            g_bot = Bot::Reproduzindo;
            g_index = 0;
            atualizar();
            aviso("Reinicie a fase para reproduzir");
        });
        addButton(2, "Parar", 220.f, 80.f, [this] {
            g_bot = Bot::Parado;
            atualizar();
        });
        addToggle(2, "Auto Pulo", 45.f, &g_autoPulo);
        m_botLabel = addLabel(2, 220.f, 15.f);

        addButton(3, "Salvar", 220.f, 150.f, [] { salvarMacro(); });
        addButton(3, "Carregar", 220.f, 115.f, [this] {
            carregarMacro();
            atualizar();
        });
        addButton(3, "Apagar", 220.f, 80.f, [this] {
            g_macro.clear();
            g_pulos.clear();
            g_bot = Bot::Parado;
            atualizar();
        });
        m_macroLabel = addLabel(3, 220.f, 40.f);

        atualizar();
        showTab(0);
        return true;
    }

    void addTab(int index, char const* nome, float y) {
        m_tabs[index] = ButtonSprite::create(nome);
        m_tabs[index]->setScale(0.6f);
        auto button = CCMenuItemExt::createSpriteExtra(
            m_tabs[index],
            [this, index](CCMenuItemSpriteExtra*) { showTab(index); }
        );
        button->setPosition({60.f, y});
        m_buttonMenu->addChild(button);
    }

    void showTab(int index) {
        for (int i = 0; i < 4; i++) {
            for (auto node : m_pages[i]) node->setVisible(i == index);
            m_tabs[i]->setColor(i == index ? ccc3(255, 255, 255) : ccc3(110, 110, 110));
        }
    }

    CCLabelBMFont* addLabel(int page, float x, float y) {
        auto label = CCLabelBMFont::create("", "bigFont.fnt");
        label->setScale(0.45f);
        label->setPosition({x, y});
        m_mainLayer->addChild(label);
        m_pages[page].push_back(label);
        return label;
    }

    void addButton(int page, char const* texto, float x, float y, std::function<void()> acao) {
        auto sprite = ButtonSprite::create(texto);
        sprite->setScale(0.7f);
        auto button = CCMenuItemExt::createSpriteExtra(
            sprite,
            [acao](CCMenuItemSpriteExtra*) { acao(); }
        );
        button->setPosition({x, y});
        m_buttonMenu->addChild(button);
        m_pages[page].push_back(button);
    }

    void addToggle(int page, char const* nome, float y, bool* value) {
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

        auto label = addLabel(page, 175.f, y);
        label->setString(nome);
        label->setAnchorPoint({0.f, 0.5f});
    }

    void mudarSpeed(float passo) {
        g_speed = std::clamp(g_speed + passo, 0.1f, 3.0f);
        salvar();
        atualizar();
    }

    void atualizar() {
        m_speedLabel->setString(fmt::format("{:.1f}x", g_speed).c_str());
        char const* estado = g_bot == Bot::Gravando ? "Gravando"
            : g_bot == Bot::Reproduzindo ? "Reproduzindo" : "Parado";
        m_botLabel->setString(estado);
        m_macroLabel->setString(fmt::format("Cliques: {}", g_macro.size()).c_str());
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
            [](CCMenuItemSpriteExtra*) { ModMenu::create()->show(); }
        );
        auto menu = CCMenu::create();
        menu->setPosition({45.f, 30.f});
        button->setPosition({0.f, 0.f});
        menu->addChild(button);
        this->addChild(menu, 10);
    }
};

class $modify(MenuBaseLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (PlayLayer::get()) {
            if (g_bot == Bot::Reproduzindo && !g_injetando) return;
            if (g_bot == Bot::Gravando)
                g_macro.push_back({(int)m_gameState.m_currentProgress, down, button, isPlayer1});
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    bool temPerigo() {
        auto p = m_player1->getObjectRect();

        for (auto obj : CCArrayExt<GameObject*>(m_objects)) {
            float dx = obj->getPositionX() - m_player1->getPositionX();
            if (dx < -30.f || dx > 150.f) continue;

            auto tipo = obj->m_objectType;
            if (tipo != GameObjectType::Solid &&
                tipo != GameObjectType::Hazard &&
                tipo != GameObjectType::AnimatedHazard &&
                tipo != GameObjectType::Breakable) continue;

            auto r = obj->getObjectRect();
            float espaco = r.getMinX() - p.getMaxX();
            bool naFrente = espaco >= 0.f && espaco <= DISTANCIA;
            bool mesmaAltura = r.getMaxY() > p.getMinY() + 4.f
                && r.getMinY() < p.getMaxY();

            if (naFrente && mesmaAltura) return true;
        }
        return false;
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
        if (!PlayLayer::get() || !m_player1) return;

        int frame = (int)m_gameState.m_currentProgress;

        // macro
        if (g_bot == Bot::Reproduzindo) {
            while (g_index < g_macro.size() && g_macro[g_index].frame <= frame) {
                auto i = g_macro[g_index++];
                g_injetando = true;
                this->handleButton(i.down, i.button, i.p1);
                g_injetando = false;
            }
            return;
        }

        // auto aprender (tem prioridade sobre o auto pulo)
        if (g_aprender) {
            for (auto& p : g_pulos) {
                if (frame == p.frame) this->handleButton(true, 1, true);
                if (frame == p.frame + SEGURAR) this->handleButton(false, 1, true);
            }
            return;
        }

        // auto pulo
        bool perigo = g_autoPulo && temPerigo();
        if (perigo && !g_segurando && m_player1->m_isOnGround) {
            this->handleButton(true, 1, true);
            g_segurando = true;
        }
        else if (!perigo && g_segurando) {
            this->handleButton(false, 1, true);
            g_segurando = false;
        }
    }
};

class $modify(MenuPlayLayer, PlayLayer) {
    struct Fields {
        bool usedHack = false;
    };

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (object != m_anticheatSpike) {
            if (g_noclip) {
                m_fields->usedHack = true;
                return;
            }
            if (g_aprender && g_frameMorte < 0)
                g_frameMorte = (int)m_gameState.m_currentProgress;
        }
        PlayLayer::destroyPlayer(player, object);
    }

    void proximaTentativa(int morte) {
        if (g_pulos.empty() || morte > g_pulos.back().morte + 10)
            g_pulos.push_back({morte, morte});

        while (!g_pulos.empty()) {
            auto& p = g_pulos.back();
            p.frame -= 2;
            int minimo = std::max(1, p.morte - JANELA);
            if (g_pulos.size() > 1)
                minimo = std::max(minimo, g_pulos[g_pulos.size() - 2].frame + SEGURAR + 1);
            if (p.frame >= minimo) break;
            g_pulos.pop_back();
        }
    }

    void postUpdate(float dt) {
        if (g_noclip || g_speedOn || g_autoPulo || g_aprender || g_bot == Bot::Reproduzindo)
            m_fields->usedHack = true;
        PlayLayer::postUpdate(dt);
    }

    void resetLevel() {
        if (g_aprender && g_bot == Bot::Parado && g_frameMorte >= 0)
            proximaTentativa(g_frameMorte);
        g_frameMorte = -1;
        g_segurando = false;

        PlayLayer::resetLevel();
        m_fields->usedHack = false;

        int frame = (int)m_gameState.m_currentProgress;
        if (g_bot == Bot::Gravando)
            std::erase_if(g_macro, [frame](Input const& i) { return i.frame >= frame; });
        g_index = 0;
        while (g_index < g_macro.size() && g_macro[g_index].frame < frame) g_index++;
    }

    void levelComplete() {
        // guarda na macro o caminho que o Auto Aprender achou
        if (g_aprender && g_bot == Bot::Parado) {
            g_macro.clear();
            for (auto& p : g_pulos) {
                g_macro.push_back({p.frame, 1, 1, 1});
                g_macro.push_back({p.frame + SEGURAR, 0, 1, 1});
            }
        }

        // modo seguro: não salva a vitória se usou hack ou bot
        bool wasTest = m_isTestMode;
        if (m_fields->usedHack) m_isTestMode = true;
        PlayLayer::levelComplete();
        m_isTestMode = wasTest;
        if (g_bot == Bot::Gravando) g_bot = Bot::Parado;
    }

    void onQuit() {
        g_bot = Bot::Parado;
        g_pulos.clear();
        g_frameMorte = -1;
        g_segurando = false;
        PlayLayer::onQuit();
    }
};

class $modify(CCScheduler) {
    void update(float dt) {
        if (g_speedOn && PlayLayer::get()) dt *= g_speed;
        CCScheduler::update(dt);
    }
};
