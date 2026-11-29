
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/CCScheduler.hpp>

#include <algorithm>
#include <string>
#include <functional>
#include <vector>

using namespace geode::prelude;

// =====================================================
// LUNAR STATE + SAVE
// =====================================================

namespace LM {
    inline bool noclip = false;
    inline bool hitbox = false;
    inline bool infJump = false;
    inline bool invisible = false;
    inline bool autoClick = false;
    inline bool jumpPower = false;
    inline bool speedOn = false;

    inline float speed = 1.f;
    inline float jumpMult = 1.5f;
    inline float cps = 10.f;

    inline void load() {
        auto m = Mod::get();

        noclip = m->getSavedValue<bool>("noclip", false);
        hitbox = m->getSavedValue<bool>("hitbox", false);
        infJump = m->getSavedValue<bool>("infJump", false);
        invisible = m->getSavedValue<bool>("invisible", false);
        autoClick = m->getSavedValue<bool>("autoClick", false);
        jumpPower = m->getSavedValue<bool>("jumpPower", false);
        speedOn = m->getSavedValue<bool>("speedOn", false);

        speed = m->getSavedValue<float>("speed", 1.f);
        jumpMult = m->getSavedValue<float>("jumpMult", 1.5f);
        cps = m->getSavedValue<float>("cps", 10.f);
    }

    inline void save() {
        auto m = Mod::get();

        m->setSavedValue("noclip", noclip);
        m->setSavedValue("hitbox", hitbox);
        m->setSavedValue("infJump", infJump);
        m->setSavedValue("invisible", invisible);
        m->setSavedValue("autoClick", autoClick);
        m->setSavedValue("jumpPower", jumpPower);
        m->setSavedValue("speedOn", speedOn);

        m->setSavedValue("speed", speed);
        m->setSavedValue("jumpMult", jumpMult);
        m->setSavedValue("cps", cps);
    }
}

$on_mod(Loaded) {
    LM::load();
}

// =====================================================
// CONFIG STRING
// =====================================================

static std::string cfgString() {
    return fmt::format(
        "noclip={} infJump={} invisible={} autoClick={} jumpPower={} speedOn={}\nspeed={:.2f} jumpMult={:.2f} cps={:.0f}",
        LM::noclip,
        LM::infJump,
        LM::invisible,
        LM::autoClick,
        LM::jumpPower,
        LM::speedOn,
        LM::speed,
        LM::jumpMult,
        LM::cps
    );
}

// =====================================================
// LUNAR MENU
// =====================================================

class LunarPopup : public Popup {
protected:
    static constexpr float CX = 265.f;

    std::vector<CCNode*> m_tabs;
    std::vector<ButtonSprite*> m_tabBtns;

    CCLabelBMFont* m_speedLabel = nullptr;
    CCLabelBMFont* m_jumpLabel = nullptr;
    CCLabelBMFont* m_cfgLabel = nullptr;

    bool init() {
        if (!Popup::init(440.f, 260.f))
            return false;

        this->setTitle("Lunar Menu");

        float h = 260.f;

        const char* names[] = {
            "Player",
            "Visual",
            "Config"
        };

        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({0, 0});
        m_mainLayer->addChild(tabMenu, 5);

        for (int i = 0; i < 3; i++) {
            auto spr = ButtonSprite::create(
                names[i],
                80,
                true,
                "bigFont.fnt",
                "GJ_button_04.png",
                26.f,
                0.55f
            );

            m_tabBtns.push_back(spr);

            auto btn = CCMenuItemExt::createSpriteExtra(
                spr,
                [this, i](auto) {
                    this->showTab(i);
                }
            );

            btn->setPosition({
                62.f,
                h - 62.f - i * 36.f
            });

            tabMenu->addChild(btn);

            auto tab = CCNode::create();
            tab->setContentSize({440.f, h});

            m_mainLayer->addChild(tab);
            m_tabs.push_back(tab);
        }

        buildPlayer(m_tabs[0]);
        buildVisual(m_tabs[1]);
        buildConfig(m_tabs[2]);

        showTab(0);

        return true;
    }

    // =================================================
    // TAB CONTROL
    // =================================================

    void showTab(int idx) {
        for (int i = 0; i < (int)m_tabs.size(); i++) {
            m_tabs[i]->setVisible(i == idx);

            m_tabBtns[i]->updateBGImage(
                i == idx
                    ? "GJ_button_01.png"
                    : "GJ_button_04.png"
            );
        }

        if (idx == 2 && m_cfgLabel) {
            m_cfgLabel->setString(cfgString().c_str());
        }
    }

    // =================================================
    // HELPERS
    // =================================================

    CCMenu* newMenu(CCNode* parent, int z = 1) {
        auto m = CCMenu::create();
        m->setPosition({0, 0});

        parent->addChild(m, z);

        return m;
    }

    CCLabelBMFont* addLabel(
        CCNode* tab,
        char const* text,
        float x,
        float y,
        bool left,
        float scale = 0.5f
    ) {
        auto lbl = CCLabelBMFont::create(
            text,
            "bigFont.fnt"
        );

        lbl->setScale(scale);

        if (left) {
            lbl->setAnchorPoint({0, 0.5f});
        }

        lbl->setPosition({x, y});

        tab->addChild(lbl);

        return lbl;
    }

    void addToggle(
        CCNode* tab,
        CCMenu* menu,
        char const* name,
        bool* value,
        float y
    ) {
        addLabel(
            tab,
            name,
            120.f,
            y,
            true,
            0.42f
        );

        auto t = CCMenuItemExt::createTogglerWithStandardSprites(
            0.5f,
            [value](CCMenuItemToggler* t) {
                *value = t->isToggled();
                LM::save();
            }
        );

        t->toggle(*value);
        t->setPosition({395.f, y});

        menu->addChild(t);
    }

    CCLabelBMFont* addSliderRow(
        CCNode* tab,
        SEL_MenuHandler cb,
        float norm,
        float y
    ) {
        auto lbl = addLabel(
            tab,
            "",
            135.f,
            y,
            true,
            0.35f
        );

        auto sl = Slider::create(
            this,
            cb,
            0.5f
        );

        sl->setValue(
            std::clamp(norm, 0.f, 1.f)
        );

        sl->setPosition({335.f, y});

        tab->addChild(sl);

        return lbl;
    }

    void refreshSliderLabels() {
        m_jumpLabel->setString(
            fmt::format(
                "Power: {:.2f}x",
                LM::jumpMult
            ).c_str()
        );

        m_speedLabel->setString(
            fmt::format(
                "Speed: {:.2f}x",
                LM::speed
            ).c_str()
        );
    }

    // =================================================
    // SLIDERS
    // =================================================

    void onJump(CCObject* s) {
        LM::jumpMult =
            0.5f +
            static_cast<SliderThumb*>(s)->getValue() * 2.5f;

        refreshSliderLabels();
        LM::save();
    }

    void onSpeed(CCObject* s) {
        LM::speed =
            0.1f +
            static_cast<SliderThumb*>(s)->getValue() * 2.9f;

        refreshSliderLabels();
        LM::save();
    }

    // =================================================
    // CPS INPUT
    // =================================================

    void addCpsInput(CCNode* tab, float y) {
        addLabel(
            tab,
            "Auto Click CPS",
            120.f,
            y,
            true,
            0.45f
        );

        auto input = TextInput::create(
            90.f,
            "CPS",
            "bigFont.fnt"
        );

        input->setCommonFilter(CommonFilter::Float);

        input->setString(
            fmt::format("{:.0f}", LM::cps)
        );

        input->setPosition({365.f, y});

        input->setCallback([](std::string const& s) {
            try {
                if (s.empty())
                    return;

                LM::cps = std::clamp(
                    std::stof(s),
                    1.f,
                    60.f
                );

                LM::save();
            }
            catch (...) {}
        });

        tab->addChild(input);
    }

    // =================================================
    // CONFIG COPY
    // =================================================

    CCLabelBMFont* addCode(
        CCNode* tab,
        CCMenu* menu,
        std::function<std::string()> getText,
        float y
    ) {
        auto bg = CCScale9Sprite::create(
            "square02b_001.png",
            {0, 0, 80, 80}
        );

        bg->setContentSize({300, 62});
        bg->setColor({0, 0, 0});
        bg->setOpacity(160);
        bg->setPosition({CX, y});

        tab->addChild(bg);

        auto l = CCLabelBMFont::create(
            getText().c_str(),
            "chatFont.fnt"
        );

        l->setScale(0.6f);
        l->setWidth(280.f / 0.6f);
        l->setAlignment(kCCTextAlignmentCenter);
        l->setPosition({CX, y});

        tab->addChild(l);

        auto spr = ButtonSprite::create(
            "Copiar",
            70,
            true,
            "bigFont.fnt",
            "GJ_button_01.png",
            24.f,
            0.5f
        );

        auto btn = CCMenuItemExt::createSpriteExtra(
            spr,
            [getText](auto) {
                geode::utils::clipboard::write(getText());

                Notification::create(
                    "Copiado!",
                    NotificationIcon::Success,
                    1.f
                )->show();
            }
        );

        btn->setPosition({CX, y - 50});

        menu->addChild(btn);

        return l;
    }

    // =================================================
    // PLAYER TAB
    // =================================================

    void buildPlayer(CCNode* tab) {
        auto m = newMenu(tab);

        addToggle(
            tab, m,
            "Noclip",
            &LM::noclip,
            205
        );

        addToggle(
            tab, m,
            "Infinite Jump",
            &LM::infJump,
            181
        );

        addToggle(
            tab, m,
            "Invisible (Fake)",
            &LM::invisible,
            157
        );

        addToggle(
            tab, m,
            "Auto Click",
            &LM::autoClick,
            133
        );

        addToggle(
            tab, m,
            "Jump Power",
            &LM::jumpPower,
            109
        );

        m_jumpLabel = addSliderRow(
            tab,
            menu_selector(LunarPopup::onJump),
            (LM::jumpMult - 0.5f) / 2.5f,
            87
        );

        addToggle(
            tab, m,
            "Speed",
            &LM::speedOn,
            63
        );

        m_speedLabel = addSliderRow(
            tab,
            menu_selector(LunarPopup::onSpeed),
            (LM::speed - 0.1f) / 2.9f,
            41
        );

        refreshSliderLabels();
    }

    // =================================================
    // VISUAL TAB
    // =================================================

    void buildVisual(CCNode* tab) {
        auto m = newMenu(tab);

        addToggle(
            tab,
            m,
            "Show Hitbox",
            &LM::hitbox,
            205
        );

        addLabel(
            tab,
            "Ativar Mic (V)",
            120.f,
            160.f,
            true,
            0.42f
        );

        auto vSpr = ButtonSprite::create(
            "Pressionar V",
            120,
            true,
            "bigFont.fnt",
            "GJ_button_01.png",
            24.f,
            0.5f
        );

        auto vBtn = CCMenuItemExt::createSpriteExtra(
            vSpr,
            [](auto) {
                auto dispatcher =
                    CCDirector::get()->getKeyboardDispatcher();

                if (dispatcher) {
                    dispatcher->dispatchKeyboardMSG(
                        KEY_V,
                        true,
                        false
                    );

                    dispatcher->dispatchKeyboardMSG(
                        KEY_V,
                        false,
                        false
                    );

                    Notification::create(
                        "Tecla V pressionada!",
                        NotificationIcon::Success,
                        1.5f
                    )->show();
                }
                else {
                    Notification::create(
                        "Não foi possível simular a tecla",
                        NotificationIcon::Error,
                        2.f
                    )->show();
                }
            }
        );

        vBtn->setPosition({340.f, 160.f});

        m->addChild(vBtn);

        auto paragraph = CCLabelBMFont::create(
            "Mostra as hitboxes de jogador e objetos durante a gameplay.\n\nO botão acima tenta simular a tecla V.",
            "chatFont.fnt"
        );

        paragraph->setScale(0.48f);
        paragraph->setWidth(290.f / 0.48f);
        paragraph->setAlignment(kCCTextAlignmentCenter);
        paragraph->setPosition({CX, 95.f});

        tab->addChild(paragraph);
    }

    // =================================================
    // CONFIG TAB
    // =================================================

    void buildConfig(CCNode* tab) {
        auto m = newMenu(tab, 2);

        addCpsInput(tab, 195);

        auto paragraph = CCLabelBMFont::create(
            "Configuração atual (ver e copiar):",
            "chatFont.fnt"
        );

        paragraph->setScale(0.7f);
        paragraph->setPosition({CX, 155.f});

        tab->addChild(paragraph);

        m_cfgLabel = addCode(
            tab,
            m,
            [] {
                return cfgString();
            },
            105
        );
    }

public:
    static LunarPopup* create() {
        auto ret = new LunarPopup();

        if (ret->init()) {
            ret->autorelease();
            return ret;
        }

        delete ret;
        return nullptr;
    }
};

// =====================================================
// LUNAR BUTTON
// =====================================================

static CCMenuItemSpriteExtra* makeLMButton(
    CCObject* target,
    SEL_MenuHandler cb
) {
    CCSprite* spr = CCSprite::create(
        "lm_button.png"_spr
    );

    if (spr) {
        spr->setScale(
            40.f / spr->getContentHeight()
        );
    }
    else {
        spr = ButtonSprite::create("LM");
    }

    auto btn = CCMenuItemSpriteExtra::create(
        spr,
        target,
        cb
    );

    btn->setID("lm-button"_spr);

    return btn;
}

// =====================================================
// MAIN MENU
// =====================================================

class $modify(LMMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init())
            return false;

        auto btn = makeLMButton(
            this,
            menu_selector(LMMenu::onLM)
        );

        if (auto m = this->getChildByID("bottom-menu")) {
            m->addChild(btn);
            m->updateLayout();
        }

        return true;
    }

    void onLM(CCObject*) {
        LunarPopup::create()->show();
    }
};

// =====================================================
// PAUSE MENU
// =====================================================

class $modify(LMPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto btn = makeLMButton(
            this,
            menu_selector(LMPause::onLM)
        );

        if (auto m = this->getChildByID("left-button-menu")) {
            m->addChild(btn);
            m->updateLayout();
        }
        else {
            auto m2 = CCMenu::create();

            m2->setPosition({30, 30});
            m2->addChild(btn);

            this->addChild(m2);
        }
    }

    void onLM(CCObject*) {
        LunarPopup::create()->show();
    }
};

// =====================================================
// PLAY LAYER CHEATS
// =====================================================

class $modify(LMPlayLayer, PlayLayer) {
    struct Fields {
        float clickTimer = 0.f;

        bool pressed = false;

        bool hidP1 = false;
        bool hidP2 = false;

        bool originalP1Visible = true;
        bool originalP2Visible = true;
    };

    // ---------------- NOCLIP ----------------

    void destroyPlayer(
        PlayerObject* p,
        GameObject* o
    ) {
        if (LM::noclip)
            return;

        PlayLayer::destroyPlayer(p, o);
    }

    // ---------------- UPDATE ----------------

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto f = m_fields.self();

        // HITBOX

        if (LM::hitbox) {
            m_isDebugDrawEnabled = true;
            this->updateDebugDraw();
        }
        else if (m_isDebugDrawEnabled) {
            m_isDebugDrawEnabled = false;
            this->updateDebugDraw();
        }

        // INVISIBLE

        if (LM::invisible) {
            if (m_player1 && !f->hidP1) {
                f->originalP1Visible = m_player1->isVisible();
                m_player1->setVisible(false);
                f->hidP1 = true;
            }

            if (m_player2 && !f->hidP2) {
                f->originalP2Visible = m_player2->isVisible();
                m_player2->setVisible(false);
                f->hidP2 = true;
            }
        }
        else {
            if (f->hidP1 && m_player1) {
                m_player1->setVisible(f->originalP1Visible);
                f->hidP1 = false;
            }

            if (f->hidP2 && m_player2) {
                m_player2->setVisible(f->originalP2Visible);
                f->hidP2 = false;
            }
        }

        // AUTO CLICK

        if (LM::autoClick) {
            f->clickTimer += dt;

            float half =
                0.5f / std::clamp(LM::cps, 1.f, 60.f);

            if (f->clickTimer >= half) {
                f->clickTimer -= half;

                f->pressed = !f->pressed;

                this->handleButton(
                    f->pressed,
                    1,
                    true
                );
            }
        }
        else if (f->pressed) {
            f->pressed = false;
            f->clickTimer = 0.f;

            this->handleButton(
                false,
                1,
                true
            );
        }
    }
};

// =====================================================
// PLAYER FEATURES
// =====================================================

class $modify(LMPlayer, PlayerObject) {

    // ---------------- INFINITE JUMP ----------------

    bool pushButton(PlayerButton btn) {
        if (
            LM::infJump &&
            btn == PlayerButton::Jump
        ) {
            m_isOnGround = true;
        }

        return PlayerObject::pushButton(btn);
    }

    // ---------------- JUMP POWER ----------------

    void update(float dt) {
        bool wasGround = m_isOnGround;

        PlayerObject::update(dt);

        if (
            LM::jumpPower &&
            PlayLayer::get() &&
            wasGround &&
            !m_isOnGround &&
            m_yVelocity > 0.0 &&
            !(m_isShip || m_isBird || m_isDart || m_isSwing)
        ) {
            m_yVelocity *= LM::jumpMult;
        }
    }
};

// =====================================================
// SPEEDHACK
// =====================================================

class $modify(LMScheduler, CCScheduler) {
    void update(float dt) {
        auto scene =
            CCDirector::get()->getRunningScene();

        bool paused =
            scene && scene->getChildByType<PauseLayer>(0);

        bool inGame =
            PlayLayer::get() != nullptr;

        CCScheduler::update(
            (LM::speedOn && inGame && !paused)
                ? dt * LM::speed
                : dt
        );
    }
};
