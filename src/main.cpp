// language: C++, file: main.cpp, target: Geode 1.9.1 mobile / 6.0.0 PC, GD 2.2091
#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GameManager.hpp>
#include <functional>
#include <vector>
#include <string>

using namespace geode::prelude;

struct MenuState {
    bool  noclip       = false;
    bool  speedhack    = false;
    float speed_mult   = 1.5f;
    bool  auto_jump    = false;
    int   gamemode_id  = 0;
    bool  unlock_all   = false;
};
static MenuState g_state;

// ---- SlideToggle corrigido: init com 4 args ----
class SlideToggle : public CCMenuItemToggler {
public:
    static SlideToggle* create(bool on, CCObject* target, SEL_MenuHandler sel) {
        auto ret = new SlideToggle();
        if (ret->init(on, target, sel)) { ret->autorelease(); return ret; }
        delete ret; return nullptr;
    }
    bool init(bool on, CCObject* target, SEL_MenuHandler sel) {
        auto off_spr = extension::CCScale9Sprite::create("GJ_square01.png");
        off_spr->setContentSize({ 60, 26 });
        auto on_spr = extension::CCScale9Sprite::create("GJ_square02.png");
        on_spr->setContentSize({ 60, 26 });
        if (!CCMenuItemToggler::init(off_spr, on_spr, target, sel)) return false;
        if (this->m_onButton) this->m_onButton->setPosition({ on ? 30.0f : 2.0f, 0.0f });
        return true;
    }
    void toggle(bool on) {
        CCMenuItemToggler::toggle(on);
        if (auto knob = this->m_onButton) {
            auto ease = CCEaseInOut::create(CCMoveTo::create(0.15f, { on ? 30.0f : 2.0f, 0.0f }), 2.0f);
            knob->runAction(ease);
        }
    }
};

// ---- MenuDropdown (nome trocado pra evitar colisão com Geode::Dropdown) ----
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
        auto bg = extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 220, 44 }); bg->setPosition({ 0, 0 }); this->addChild(bg, -1);
        label = CCLabelBMFont::create(options[selected].c_str(), "bigFont.fnt");
        label->setScale(0.55f); label->setPosition({ -15, 0 }); this->addChild(label);
        auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        arrow->setScale(0.4f); arrow->setPosition({ 85, 0 }); this->addChild(arrow);
        auto btn = CCMenuItemSpriteExtra::create(bg, nullptr, this, menu_selector(MenuDropdown::onClick));
        btn->setPosition({ 0, 0 }); this->addChild(btn);
        return true;
    }
    void onClick(CCObject*) {
        if (list_menu) { list_menu->removeFromParent(); list_menu = nullptr; return; }
        list_menu = CCMenu::create(); this->addChild(list_menu, 10);
        float y = -50.0f;
        for (size_t i = 0; i < options.size(); i++) {
            auto bg = extension::CCScale9Sprite::create("GJ_square01.png");
            bg->setContentSize({ 220, 40 });
            auto lbl = CCLabelBMFont::create(options[i].c_str(), "bigFont.fnt");
            lbl->setScale(0.5f); lbl->setPosition({ -20, 0 }); bg->addChild(lbl);
            auto item = CCMenuItemSpriteExtra::create(bg, nullptr, this, menu_selector(MenuDropdown::onSelect));
            item->setTag((int)i); item->setPosition({ 0, y }); list_menu->addChild(item); y -= 44.0f;
        }
    }
    void onSelect(CCObject* sender) {
        selected = static_cast<CCMenuItem*>(sender)->getTag();
        label->setString(options[selected].c_str());
        if (on_select) on_select(selected);
        onClick(nullptr);
    }
};

// ---- PauseLayer hook ----
class $modify(MyPauseLayer, PauseLayer) {
    struct Fields {
        std::vector<std::function<CCNode*()>> tab_builders;
        CCLayer* tab_container = nullptr;
        int current = -1;
        std::vector<CCMenuItemToggler*> tab_buttons;
    };

    void customSetup() {
        PauseLayer::customSetup();
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto panel = CCLayerColor::create({ 0, 0, 0, 200 }, 500, 400);
        panel->setPosition({ win.width / 2 - 250, win.height / 2 - 200 });
        this->addChild(panel, 100);

        auto title = CCLabelBMFont::create("MOD MENU", "goldFont.fnt");
        title->setScale(0.8f); title->setPosition({ 250, 370 }); panel->addChild(title);

        auto tab_menu = CCMenu::create();
        tab_menu->setPosition({ 250, 330 });
        panel->addChild(tab_menu);

        auto make_tab_btn = [this, tab_menu](const char* txt, int idx) {
            auto spr_off = extension::CCScale9Sprite::create("GJ_square01.png");
            spr_off->setContentSize({ 100, 30 });
            auto spr_on = extension::CCScale9Sprite::create("GJ_square02.png");
            spr_on->setContentSize({ 100, 30 });
            auto lbl = CCLabelBMFont::create(txt, "bigFont.fnt");
            lbl->setScale(0.4f);
            spr_off->addChild(lbl);
            auto lbl2 = CCLabelBMFont::create(txt, "bigFont.fnt");
            lbl2->setScale(0.4f);
            spr_on->addChild(lbl2);
            auto btn = CCMenuItemToggler::create(spr_off, spr_on, this, menu_selector(MyPauseLayer::onTab));
            btn->setTag(idx);
            tab_menu->addChild(btn);
            return btn;
        };

        auto b0 = make_tab_btn("Player", 0);
        auto b1 = make_tab_btn("Mode", 1);
        auto b2 = make_tab_btn("Unlock", 2);
        b0->setPosition({ -120, 0 });
        b1->setPosition({ 0, 0 });
        b2->setPosition({ 120, 0 });
        this->m_fields->tab_buttons = { b0, b1, b2 };

        auto container = CCLayer::create();
        container->setPosition({ 250, 200 });
        panel->addChild(container);
        this->m_fields->tab_container = container;

        this->m_fields->tab_builders = {
            []() -> CCNode* {
                auto l = CCLayer::create();
                auto lbl1 = CCLabelBMFont::create("Noclip", "bigFont.fnt");
                lbl1->setScale(0.55f); lbl1->setPosition({ -80, 80 }); l->addChild(lbl1);
                auto t1 = SlideToggle::create(g_state.noclip, nullptr, nullptr);
                t1->setPosition({ 80, 80 }); l->addChild(t1);
                auto lbl2 = CCLabelBMFont::create("Speedhack", "bigFont.fnt");
                lbl2->setScale(0.55f); lbl2->setPosition({ -80, 40 }); l->addChild(lbl2);
                auto t2 = SlideToggle::create(g_state.speedhack, nullptr, nullptr);
                t2->setPosition({ 80, 40 }); l->addChild(t2);
                auto lbl3 = CCLabelBMFont::create("Auto-Jump", "bigFont.fnt");
                lbl3->setScale(0.55f); lbl3->setPosition({ -80, 0 }); l->addChild(lbl3);
                auto t3 = SlideToggle::create(g_state.auto_jump, nullptr, nullptr);
                t3->setPosition({ 80, 0 }); l->addChild(t3);
                return l;
            },
            []() -> CCNode* {
                auto l = CCLayer::create();
                auto lbl = CCLabelBMFont::create("Gamemode", "bigFont.fnt");
                lbl->setScale(0.55f); lbl->setPosition({ -100, 60 }); l->addChild(lbl);
                auto dd = MenuDropdown::create(
                    { "Cube", "Ship", "Ball", "UFO", "Wave", "Robot", "Spider" },
                    [](int idx) { g_state.gamemode_id = idx; },
                    g_state.gamemode_id
                );
                dd->setPosition({ 40, 60 }); l->addChild(dd);
                return l;
            },
            []() -> CCNode* {
                auto l = CCLayer::create();
                auto lbl = CCLabelBMFont::create("Unlock All (TODO)", "bigFont.fnt");
                lbl->setScale(0.55f); lbl->setPosition({ -60, 60 }); l->addChild(lbl);
                auto t = SlideToggle::create(g_state.unlock_all, nullptr, nullptr);
                t->setPosition({ 100, 60 }); l->addChild(t);
                return l;
            }
        };

        showTab(0);
    }

    void showTab(int idx) {
        if (this->m_fields->current == idx) return;
        this->m_fields->tab_container->removeAllChildren();
        if (idx >= 0 && idx < (int)this->m_fields->tab_builders.size()) {
            this->m_fields->tab_container->addChild(this->m_fields->tab_builders[idx]());
            this->m_fields->current = idx;
            for (size_t i = 0; i < this->m_fields->tab_buttons.size(); i++)
                this->m_fields->tab_buttons[i]->toggle((int)i == idx);
        }
    }
    void onTab(CCObject* sender) { showTab(static_cast<CCMenuItem*>(sender)->getTag()); }
};

// ---- PlayerObject hook ----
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

// ---- GameManager hook ----
class $modify(MyGameManager, GameManager) {
    void checkUnlockAll() {
        if (!g_state.unlock_all) return;
        // TODO: m_unlockedIcons não está exposto no binding 2.2091.
        // Usa os métodos setPlayerFrame/setPlayerShip etc. em loop, ou
        // escreve direto no offset do GameManager via memory patch.
        // Por agora, só salva o estado.
        this->save(false); // async = false
    }
};
