// language: C++, file: main.cpp, target: Geode 1.9.1 mobile / 6.0.0 PC, GD 2.2091
// *compila com toolchain de cada plataforma: Android NDK (mobile) / MSVC ou clang (PC)*
// *hooks: PauseLayer (UI), PlayerObject (efeitos), GameManager (unlock)*

#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/ui/TabBase.hpp>
#include <functional>
#include <vector>
#include <string>

using namespace geode::prelude;

// ============================================================
// ESTADO GLOBAL
// ============================================================
struct MenuState {
    bool  noclip       = false;
    bool  speedhack    = false;
    float speed_mult   = 1.5f;
    bool  auto_jump    = false;
    int   gamemode_id  = 0;
    bool  unlock_all   = false;
};
static MenuState g_state;

// ============================================================
// SLIDE TOGGLE — knob anima de um lado pro outro
// ============================================================
class SlideToggle : public CCMenuItemToggler {
public:
    static SlideToggle* create(bool on, CCObject* target, SEL_MenuHandler sel) {
        auto ret = new SlideToggle();
        if (ret->init(on, target, sel)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool init(bool on, CCObject* target, SEL_MenuHandler sel) {
        if (!CCMenuItemToggler::init(on, target, sel)) return false;

        if (auto knob = this->m_onButton) {
            knob->setPosition({ on ? 30.0f : 2.0f, 0.0f });
        }
        return true;
    }

    void toggle(bool on) {
        CCMenuItemToggler::toggle(on);
        if (auto knob = this->m_onButton) {
            auto move = CCMoveTo::create(0.15f, { on ? 30.0f : 2.0f, 0.0f });
            auto ease = CCEaseInOut::create(move, 2.0f);
            knob->runAction(ease);
        }
    }
};

// ============================================================
// DROPDOWN — botão que abre lista vertical
// ============================================================
class Dropdown : public CCMenu {
public:
    std::vector<std::string> options;
    std::function<void(int)> on_select;
    int selected = 0;
    CCLabelBMFont* label = nullptr;
    CCMenu* list_menu = nullptr;
    bool open = false;

    static Dropdown* create(const std::vector<std::string>& opts,
                            std::function<void(int)> cb,
                            int def = 0) {
        auto ret = new Dropdown();
        if (ret->init(opts, std::move(cb), def)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool init(const std::vector<std::string>& opts,
              std::function<void(int)> cb,
              int def) {
        if (!CCMenu::init()) return false;

        options = opts;
        on_select = std::move(cb);
        selected = def;

        auto bg = extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 220, 44 });
        bg->setPosition({ 0, 0 });
        this->addChild(bg, -1);

        label = CCLabelBMFont::create(options[selected].c_str(), "bigFont.fnt");
        label->setScale(0.55f);
        label->setPosition({ -15, 0 });
        this->addChild(label);

        auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        arrow->setScale(0.4f);
        arrow->setPosition({ 85, 0 });
        this->addChild(arrow);

        auto btn = CCMenuItemSpriteExtra::create(
            bg, nullptr, this, menu_selector(Dropdown::onClick)
        );
        btn->setPosition({ 0, 0 });
        this->addChild(btn);

        return true;
    }

    void onClick(CCObject*) {
        open = !open;

        if (open) {
            if (list_menu) list_menu->removeFromParent();
            list_menu = CCMenu::create();
            list_menu->setPosition({ 0, 0 });
            this->addChild(list_menu, 10);

            float y = -50.0f;
            for (size_t i = 0; i < options.size(); i++) {
                auto bg = extension::CCScale9Sprite::create("GJ_square01.png");
                bg->setContentSize({ 220, 40 });

                auto lbl = CCLabelBMFont::create(options[i].c_str(), "bigFont.fnt");
                lbl->setScale(0.5f);
                lbl->setPosition({ -20, 0 });
                bg->addChild(lbl);

                auto item = CCMenuItemSpriteExtra::create(
                    bg, nullptr, this, menu_selector(Dropdown::onSelect)
                );
                item->setTag((int)i);
                item->setPosition({ 0, y });
                list_menu->addChild(item);
                y -= 44.0f;
            }
        } else {
            if (list_menu) {
                list_menu->removeFromParent();
                list_menu = nullptr;
            }
        }
    }

    void onSelect(CCObject* sender) {
        auto item = static_cast<CCMenuItem*>(sender);
        selected = item->getTag();
        label->setString(options[selected].c_str());
        if (on_select) on_select(selected);
        onClick(nullptr); // fecha
    }
};

// ============================================================
// PAUSE LAYER HOOK — UI completa com tabs
// ============================================================
class $modify(MyPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto win = CCDirector::sharedDirector()->getWinSize();

        // container principal
        auto panel = CCLayerColor::create({ 0, 0, 0, 200 }, 500, 400);
        panel->setPosition({ win.width / 2 - 250, win.height / 2 - 200 });
        this->addChild(panel, 100);
        panel->setID("mod-menu-panel");

        auto title = CCLabelBMFont::create("MOD MENU", "goldFont.fnt");
        title->setScale(0.8f);
        title->setPosition({ 250, 370 });
        panel->addChild(title);

        // ---- tabs (3 categorias) ----
        auto tab_layer = CCLayer::create();
        tab_layer->setPosition({ 250, 340 });
        panel->addChild(tab_layer);

        auto tab_container = CCLayer::create();
        tab_container->setPosition({ 0, 0 });
        panel->addChild(tab_container);

        auto build_player_tab = [panel]() -> CCNode* {
            auto layer = CCLayer::create();
            layer->setPosition({ 250, 200 });

            // noclip
            auto lbl_noclip = CCLabelBMFont::create("Noclip", "bigFont.fnt");
            lbl_noclip->setScale(0.55f);
            lbl_noclip->setPosition({ -80, 100 });
            layer->addChild(lbl_noclip);

            auto tog_noclip = SlideToggle::create(g_state.noclip, nullptr, nullptr);
            tog_noclip->setPosition({ 80, 100 });
            layer->addChild(tog_noclip);

            // speedhack
            auto lbl_speed = CCLabelBMFont::create("Speedhack 1.5x", "bigFont.fnt");
            lbl_speed->setScale(0.55f);
            lbl_speed->setPosition({ -60, 60 });
            layer->addChild(lbl_speed);

            auto tog_speed = SlideToggle::create(g_state.speedhack, nullptr, nullptr);
            tog_speed->setPosition({ 80, 60 });
            layer->addChild(tog_speed);

            // auto-jump
            auto lbl_jump = CCLabelBMFont::create("Auto-Jump", "bigFont.fnt");
            lbl_jump->setScale(0.55f);
            lbl_jump->setPosition({ -80, 20 });
            layer->addChild(lbl_jump);

            auto tog_jump = SlideToggle::create(g_state.auto_jump, nullptr, nullptr);
            tog_jump->setPosition({ 80, 20 });
            layer->addChild(tog_jump);

            return layer;
        };

        auto build_mode_tab = [panel]() -> CCNode* {
            auto layer = CCLayer::create();
            layer->setPosition({ 250, 200 });

            auto lbl_mode = CCLabelBMFont::create("Gamemode", "bigFont.fnt");
            lbl_mode->setScale(0.55f);
            lbl_mode->setPosition({ -100, 100 });
            layer->addChild(lbl_mode);

            auto dd = Dropdown::create(
                { "Cube", "Ship", "Ball", "UFO", "Wave", "Robot", "Spider" },
                [](int idx) { g_state.gamemode_id = idx; },
                g_state.gamemode_id
            );
            dd->setPosition({ 40, 100 });
            layer->addChild(dd);

            return layer;
        };

        auto build_unlock_tab = [panel]() -> CCNode* {
            auto layer = CCLayer::create();
            layer->setPosition({ 250, 200 });

            auto lbl_unlock = CCLabelBMFont::create("Unlock All Icons/Skins", "bigFont.fnt");
            lbl_unlock->setScale(0.5f);
            lbl_unlock->setPosition({ -30, 100 });
            layer->addChild(lbl_unlock);

            auto tog_unlock = SlideToggle::create(g_state.unlock_all, nullptr, nullptr);
            tog_unlock->setPosition({ 130, 100 });
            layer->addChild(tog_unlock);

            return layer;
        };

        auto tab_btn_player = CCMenuItemSpriteExtra::create(
            CCLabelBMFont::create("Player", "bigFont.fnt"), nullptr, this,
            menu_selector(MyPauseLayer::onTabPlayer)
        );
        auto tab_btn_mode = CCMenuItemSpriteExtra::create(
            CCLabelBMFont::create("Mode", "bigFont.fnt"), nullptr, this,
            menu_selector(MyPauseLayer::onTabMode)
        );
        auto tab_btn_unlock = CCMenuItemSpriteExtra::create(
            CCLabelBMFont::create("Unlock", "bigFont.fnt"), nullptr, this,
            menu_selector(MyPauseLayer::onTabUnlock)
        );

        auto tab_menu = CCMenu::create();
        tab_btn_player->setPosition({ -180, 0 });
        tab_btn_mode->setPosition({ 0, 0 });
        tab_btn_unlock->setPosition({ 180, 0 });
        tab_menu->addChild(tab_btn_player);
        tab_menu->addChild(tab_btn_mode);
        tab_menu->addChild(tab_btn_unlock);
        tab_menu->setPosition({ 0, 0 });
        tab_layer->addChild(tab_menu);

        // guarda os builders + container pra trocar de tab
        this->m_fields->tab_builders = { build_player_tab, build_mode_tab, build_unlock_tab };
        this->m_fields->tab_container = tab_container;

        // começa na tab Player
        this->showTab(0);
    }

    struct Fields {
        std::vector<std::function<CCNode*()>> tab_builders;
        CCLayer* tab_container = nullptr;
        int current = -1;
    };

    void showTab(int idx) {
        if (this->m_fields->current == idx) return;
        this->m_fields->tab_container->removeAllChildren();
        if (idx >= 0 && idx < (int)this->m_fields->tab_builders.size()) {
            auto built = this->m_fields->tab_builders[idx]();
            this->m_fields->tab_container->addChild(built);
            this->m_fields->current = idx;
        }
    }

    void onTabPlayer(CCObject*) { showTab(0); }
    void onTabMode(CCObject*)   { showTab(1); }
    void onTabUnlock(CCObject*) { showTab(2); }
};

// ============================================================
// PLAYER OBJECT HOOK — aplica efeitos
// ============================================================
class $modify(MyPlayerObject, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);

        if (g_state.noclip) {
            this->m_isDead = false;
        }

        if (g_state.auto_jump && this->m_isOnGround) {
            // dispara pulo automático via input sintético
            if (auto pl = PlayLayer::get()) {
                pl->handleButton(true, 1, false); // player 1, press
                pl->handleButton(false, 1, false); // release no próximo frame
            }
        }
    }
};

// ============================================================
// GAME MANAGER HOOK — unlock all
// ============================================================
class $modify(MyGameManager, GameManager) {
    void checkUnlockAll() {
        if (!g_state.unlock_all) return;

        // desbloqueia todos os ícones: bitmask de 0xFFFFFFFF em cada categoria
        // *os setters reais dependem do build — 2.2091 usa m_unlockedIcons[7]*
        for (int i = 0; i < 7; i++) {
            this->m_unlockedIcons[i] = 0xFFFFFFFF;
        }

        // notifica o jogo que algo mudou
        this->save();
    }
};

// ============================================================
// ENTRYPOINT — chamado a cada frame pelo Geode
// ============================================================
$on_game(Loaded) {
    log::info("Mod menu carregado (Geode 1.9.1 mobile / 6.0.0 PC)");
}
