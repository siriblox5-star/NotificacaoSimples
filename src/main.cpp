// language: C++, file: main.cpp, target: Geode 1.9.1 mobile / 6.0.0 PC, GD 2.2091
#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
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
    bool  menu_open    = true; // controla a visibilidade do painel no PlayLayer
};
static MenuState g_state;

// ============================================================
// SLIDE TOGGLE
// ============================================================
class SlideToggle : public CCMenuItemToggler {
public:
    static SlideToggle* create(bool on, CCObject* target, SEL_MenuHandler sel) {
        auto ret = new SlideToggle();
        if (ret->init(on, target, sel)) { ret->autorelease(); return ret; }
        delete ret; return nullptr;
    }
    bool init(bool on, CCObject* target, SEL_MenuHandler sel) {
        auto track_off = extension::CCScale9Sprite::create("GJ_square05.png");
        track_off->setContentSize({ 70, 28 });
        track_off->setColor({ 80, 80, 80 });
        auto track_on = extension::CCScale9Sprite::create("GJ_square05.png");
        track_on->setContentSize({ 70, 28 });
        track_on->setColor({ 80, 200, 80 });

        if (!CCMenuItemToggler::init(track_off, track_on, target, sel)) return false;

        auto knob = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
        knob->setScale(0.6f);
        knob->setPosition({ on ? 54.0f : 14.0f, 14.0f });
        this->addChild(knob, 5);
        this->m_fields->knob = knob;
        return true;
    }
    struct Fields { CCSprite* knob = nullptr; };
    void toggle(bool on) {
        CCMenuItemToggler::toggle(on);
        if (this->m_fields->knob) {
            auto ease = CCEaseInOut::create(CCMoveTo::create(0.15f, { on ? 54.0f : 14.0f, 14.0f }), 2.0f);
            this->m_fields->knob->runAction(ease);
        }
    }
};

// ============================================================
// MENU DROPDOWN
// ============================================================
class MenuDropdown : public CCMenu {
public:
    std::vector<std::string> options;
    std::function<void(int)> on_select;
    int selected = 0;
    CCLabelBMFont* label = nullptr;
    CCMenu* list_menu = nullptr;

    static MenuDropdown* create(const std::vector<std::string>& opts, std::function<void(int)> cb, int def = 0) {
        auto ret = new MenuDropdown();
        if (ret->init(opts, std::move(cb), def)) { ret->autorelease(); return ret; }
        delete ret; return nullptr;
    }
    bool init(const std::vector<std::string>& opts, std::function<void(int)> cb, int def) {
        if (!CCMenu::init()) return false;
        options = opts; on_select = std::move(cb); selected = def;
        auto bg = extension::CCScale9Sprite::create("GJ_button_01.png");
        bg->setContentSize({ 200, 40 }); bg->setPosition({ 0, 0 }); this->addChild(bg, -1);
        label = CCLabelBMFont::create(options[selected].c_str(), "bigFont.fnt");
        label->setScale(0.5f); label->setPosition({ 0, 0 }); this->addChild(label);
        auto btn = CCMenuItemSpriteExtra::create(bg, nullptr, this, menu_selector(MenuDropdown::onClick));
        btn->setPosition({ 0, 0 }); this->addChild(btn);
        return true;
    }
    void onClick(CCObject*) {
        if (list_menu) { list_menu->removeFromParent(); list_menu = nullptr; return; }
        list_menu = CCMenu::create(); this->addChild(list_menu, 10);
        float y = -50.0f;
        for (size_t i = 0; i < options.size(); i++) {
            auto bg = extension::CCScale9Sprite::create("GJ_button_01.png");
            bg->setContentSize({ 200, 36 });
            auto lbl = CCLabelBMFont::create(options[i].c_str(), "bigFont.fnt");
            lbl->setScale(0.45f); lbl->setPosition({ 0, 0 }); bg->addChild(lbl);
            auto item = CCMenuItemSpriteExtra::create(bg, nullptr, this, menu_selector(MenuDropdown::onSelect));
            item->setTag((int)i); item->setPosition({ 0, y }); list_menu->addChild(item); y -= 40.0f;
        }
    }
    void onSelect(CCObject* sender) {
        selected = static_cast<CCMenuItem*>(sender)->getTag();
        label->setString(options[selected].c_str());
        if (on_select) on_select(selected);
        onClick(nullptr);
    }
};

// ============================================================
// MOD MENU PANEL (reutilizável)
// ============================================================
class ModMenuPanel : public CCLayer {
public:
    static ModMenuPanel* create() {
        auto ret = new ModMenuPanel();
        if (ret->init()) { ret->autorelease(); return ret; }
        delete ret; return nullptr;
    }

    struct Fields {
        CCLayer* tab_container = nullptr;
        int current = -1;
        std::vector<CCMenuItemToggler*> tab_buttons;
        CCLayerColor* panel = nullptr;
    };

    bool init() override {
        if (!CCLayer::init()) return false;
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto panel = CCLayerColor::create({ 0, 0, 0, 180 }, 450, 350);
        panel->setPosition({ win.width / 2 - 225, win.height / 2 - 175 });
        this->addChild(panel, 100);
        this->m_fields->panel = panel;

        auto title = CCLabelBMFont::create("LUNAR MENU", "goldFont.fnt");
        title->setScale(0.7f); title->setPosition({ 225, 320 }); panel->addChild(title);

        auto tab_menu = CCMenu::create();
        tab_menu->setPosition({ 225, 280 });
        panel->addChild(tab_menu);

        auto make_tab = [this, tab_menu](const char* txt, int idx) {
            auto spr_off = extension::CCScale9Sprite::create("GJ_square01.png");
            spr_off->setContentSize({ 110, 30 });
            auto spr_on = extension::CCScale9Sprite::create("GJ_square01.png");
            spr_on->setContentSize({ 110, 30 });
            spr_on->setColor({ 100, 255, 100 });

            auto lbl = CCLabelBMFont::create(txt, "bigFont.fnt");
            lbl->setScale(0.4f); lbl->setPosition({ 55, 15 }); spr_off->addChild(lbl);
            auto lbl2 = CCLabelBMFont::create(txt, "bigFont.fnt");
            lbl2->setScale(0.4f); lbl2->setPosition({ 55, 15 }); spr_on->addChild(lbl2);

            auto btn = CCMenuItemToggler::create(spr_off, spr_on, this, menu_selector(ModMenuPanel::onTab));
            btn->setTag(idx); tab_menu->addChild(btn); return btn;
        };

        auto b0 = make_tab("PLAYER", 0);
        auto b1 = make_tab("MODE", 1);
        auto b2 = make_tab("UNLOCK", 2);
        b0->setPosition({ -120, 0 }); b1->setPosition({ 0, 0 }); b2->setPosition({ 120, 0 });
        this->m_fields->tab_buttons = { b0, b1, b2 };

        auto container = CCLayer::create();
        container->setPosition({ 225, 160 });
        panel->addChild(container);
        this->m_fields->tab_container = container;

        showTab(0);
        return true;
    }

    void showTab(int idx) {
        if (this->m_fields->current == idx) return;
        this->m_fields->tab_container->removeAllChildren();
        this->m_fields->current = idx;
        for (size_t i = 0; i < this->m_fields->tab_buttons.size(); i++)
            this->m_fields->tab_buttons[i]->toggle((int)i == idx);

        auto l = CCLayer::create();
        if (idx == 0) {
            auto lbl1 = CCLabelBMFont::create("Noclip", "bigFont.fnt");
            lbl1->setScale(0.5f); lbl1->setPosition({ -100, 60 }); l->addChild(lbl1);
            auto t1 = SlideToggle::create(g_state.noclip, nullptr, nullptr);
            t1->setPosition({ 100, 60 }); l->addChild(t1);

            auto lbl2 = CCLabelBMFont::create("Speedhack", "bigFont.fnt");
            lbl2->setScale(0.5f); lbl2->setPosition({ -100, 0 }); l->addChild(lbl2);
            auto t2 = SlideToggle::create(g_state.speedhack, nullptr, nullptr);
            t2->setPosition({ 100, 0 }); l->addChild(t2);

            auto lbl3 = CCLabelBMFont::create("Auto-Jump", "bigFont.fnt");
            lbl3->setScale(0.5f); lbl3->setPosition({ -100, -60 }); l->addChild(lbl3);
            auto t3 = SlideToggle::create(g_state.auto_jump, nullptr, nullptr);
            t3->setPosition({ 100, -60 }); l->addChild(t3);
        } else if (idx == 1) {
            auto lbl = CCLabelBMFont::create("Gamemode", "bigFont.fnt");
            lbl->setScale(0.5f); lbl->setPosition({ -80, 40 }); l->addChild(lbl);
            auto dd = MenuDropdown::create(
                { "Cube", "Ship", "Ball", "UFO", "Wave", "Robot", "Spider" },
                [](int i) { g_state.gamemode_id = i; }, g_state.gamemode_id);
            dd->setPosition({ 40, 40 }); l->addChild(dd);
        } else if (idx == 2) {
            auto lbl = CCLabelBMFont::create("Unlock All", "bigFont.fnt");
            lbl->setScale(0.5f); lbl->setPosition({ -100, 0 }); l->addChild(lbl);
            auto t = SlideToggle::create(g_state.unlock_all, nullptr, nullptr);
            t->setPosition({ 100, 0 }); l->addChild(t);
        }
        this->m_fields->tab_container->addChild(l);
    }

    void onTab(CCObject* sender) { showTab(static_cast<CCMenuItem*>(sender)->getTag()); }
};

// ============================================================
// PLAYLAYER HOOK — botão flutuante + painel
// ============================================================
class $modify(MyPlayLayer, PlayLayer) {
    struct Fields {
        ModMenuPanel* menu_panel = nullptr;
        CCMenuItemSpriteExtra* toggle_btn = nullptr;
    };

    bool init(GJGameLevel* level, bool use_replay, bool unk) {
        if (!PlayLayer::init(level, use_replay, unk)) return false;

        auto win = CCDirector::sharedDirector()->getWinSize();

        // painel do menu (oculto por padrão no PlayLayer)
        auto panel = ModMenuPanel::create();
        if (panel) {
            panel->setVisible(false); // começa fechado
            this->addChild(panel, 1000);
            this->m_fields->menu_panel = panel;
        }

        // botão flutuante
        auto btn_spr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!btn_spr) btn_spr = CCSprite::createWithSpriteFrameName("GJ_menuBtn_001.png");
        if (!btn_spr) btn_spr = CCSprite::create("GJ_optionsBtn_001.png");
        if (btn_spr) btn_spr->setScale(0.8f);

        auto btn = CCMenuItemSpriteExtra::create(
            btn_spr, nullptr, this, menu_selector(MyPlayLayer::onToggleMenu));
        if (btn) {
            auto btn_menu = CCMenu::create();
            btn->setPosition({ 0, 0 });
            btn_menu->addChild(btn);
            btn_menu->setPosition({ win.width - 40, win.height - 40 });
            this->addChild(btn_menu, 1001);
            this->m_fields->toggle_btn = btn;
        }

        return true;
    }

    void onToggleMenu(CCObject*) {
        if (!this->m_fields->menu_panel) return;
        bool vis = this->m_fields->menu_panel->isVisible();
        this->m_fields->menu_panel->setVisible(!vis);
        g_state.menu_open = !vis;
    }
};

// ============================================================
// PAUSE LAYER HOOK — reaproveita o painel na pausa
// ============================================================
class $modify(MyPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto panel = ModMenuPanel::create();
        if (panel) this->addChild(panel, 100);
    }
};

// ============================================================
// PLAYER OBJECT HOOK
// ============================================================
class $modify(MyPlayerObject, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);
        if (g_state.noclip) this->m_isDead = false;
        if (g_state.auto_jump && this->m_isOnGround) {
            if (auto pl = PlayLayer::get()) {
                pl->handleButton(true, 1, false);
                pl->handleButton(false, 1, false);
            }
        }
    }
};
