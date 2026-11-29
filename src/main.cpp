#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;

// ================= ESTADO + SAVE =================
namespace LM {
    inline bool noclip = false;
    inline bool hitbox = false;
    inline bool infJump = false;
    inline bool invisible = false;
    inline bool autoClick = false;
    inline bool jumpPower = false;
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
        m->setSavedValue("speed", speed);
        m->setSavedValue("jumpMult", jumpMult);
        m->setSavedValue("cps", cps);
    }
}

$on_mod(Loaded) { LM::load(); }

// ================= POPUP =================
class LunarPopup : public Popup {
protected:
    static constexpr float CX = 265.f; // centro da área de conteúdo

    std::vector<CCNode*> m_tabs;
    std::vector<ButtonSprite*> m_tabBtns;
    CCLabelBMFont* m_speedLabel = nullptr;
    CCLabelBMFont* m_jumpLabel = nullptr;

    bool init() {
        if (!Popup::init(440.f, 260.f)) return false;
        this->setTitle("Lunar Menu");

        float h = 260.f;

        // ---------- Abas (esquerda) ----------
        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({0, 0});
        m_mainLayer->addChild(tabMenu, 5);

        char const* names[] = {"Player", "Visual", "Feedback", "Config"};
        for (int i = 0; i < 4; i++) {
            auto spr = ButtonSprite::create(names[i], 80, true, "bigFont.fnt", "GJ_button_04.png", 26.f, 0.55f);
            m_tabBtns.push_back(spr);
            auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, i](auto) { this->showTab(i); });
            btn->setPosition({62.f, h - 62.f - i * 36.f});
            tabMenu->addChild(btn);

            auto tab = CCNode::create();
            tab->setContentSize({440.f, h});
            m_mainLayer->addChild(tab);
            m_tabs.push_back(tab);
        }

        this->buildPlayer(m_tabs[0]);
        this->buildVisual(m_tabs[1]);
        this->buildFeedback(m_tabs[2]);
        this->buildConfig(m_tabs[3]);
        this->showTab(0);
        return true;
    }

    void showTab(int idx) {
        for (int i = 0; i < (int)m_tabs.size(); i++) {
            m_tabs[i]->setVisible(i == idx);
            m_tabBtns[i]->updateBGImage(i == idx ? "GJ_button_01.png" : "GJ_button_04.png");
        }
    }

    // ---------- Componentes ----------
    CCMenu* newMenu(CCNode* parent, int z = 1) {
        auto m = CCMenu::create();
        m->setPosition({0, 0});
        parent->addChild(m, z);
        return m;
    }

    CCLabelBMFont* addLabel(CCNode* tab, char const* text, float x, float y, bool left) {
        auto lbl = CCLabelBMFont::create(text, "bigFont.fnt");
        lbl->setScale(0.5f);
        if (left) lbl->setAnchorPoint({0, 0.5f});
        lbl->setPosition({x, y});
        tab->addChild(lbl);
        return lbl;
    }

    // Toggle
    void addToggle(CCNode* tab, CCMenu* menu, char const* name, bool* value, float y) {
        this->addLabel(tab, name, 120.f, y, true);
        auto t = CCMenuItemExt::createTogglerWithStandardSprites(0.65f, [value](CCMenuItemToggler* t) {
            *value = !t->isToggled();
            LM::save();
        });
        t->toggle(*value);
        t->setPosition({395.f, y});
        menu->addChild(t);
    }

    // Slide: Speed
    void addSpeedSlider(CCNode* tab, float y) {
        m_speedLabel = this->addLabel(tab, "", CX, y + 20, false);
        auto sl = Slider::create(this, menu_selector(LunarPopup::onSpeed), 0.8f);
        sl->setValue((LM::speed - 0.1f) / 2.9f);
        sl->setPosition({CX, y});
        tab->addChild(sl);
        m_speedLabel->setString(fmt::format("Speed: {:.2f}x", LM::speed).c_str());
    }

    void onSpeed(CCObject* s) {
        LM::speed = 0.1f + static_cast<SliderThumb*>(s)->getValue() * 2.9f;
        m_speedLabel->setString(fmt::format("Speed: {:.2f}x", LM::speed).c_str());
        LM::save();
    }

    // Slide: Jump Power
    void addJumpSlider(CCNode* tab, float y) {
        m_jumpLabel = this->addLabel(tab, "", CX, y + 20, false);
        auto sl = Slider::create(this, menu_selector(LunarPopup::onJump), 0.8f);
        sl->setValue((LM::jumpMult - 0.5f) / 2.5f);
        sl->setPosition({CX, y});
        tab->addChild(sl);
        m_jumpLabel->setString(fmt::format("Jump Power: {:.2f}x", LM::jumpMult).c_str());
    }

    void onJump(CCObject* s) {
        LM::jumpMult = 0.5f + static_cast<SliderThumb*>(s)->getValue() * 2.5f;
        m_jumpLabel->setString(fmt::format("Jump Power: {:.2f}x", LM::jumpMult).c_str());
        LM::save();
    }

    // Textbox: CPS
    void addCpsInput(CCNode* tab, float y) {
        this->addLabel(tab, "Auto Click CPS", 120.f, y, true);
        auto input = TextInput::create(90.f, "CPS", "bigFont.fnt");
        input->setCommonFilter(CommonFilter::Float);
        input->setString(fmt::format("{:.0f}", LM::cps));
        input->setPosition({365.f, y});
        input->setCallback([](std::string const& s) {
            try {
                LM::cps = std::clamp(std::stof(s), 1.f, 60.f);
                LM::save();
            } catch (...) {}
        });
        tab->addChild(input);
    }

    // Dropdown
    void addDropdown(CCNode* tab, float x, float y, std::vector<std::string> opts, std::function<void(int)> onChange) {
        auto list = newMenu(tab, 20);
        list->setVisible(false);

        auto head = ButtonSprite::create(opts[0].c_str(), 120, true, "bigFont.fnt", "GJ_button_04.png", 24.f, 0.5f);
        auto headBtn = CCMenuItemExt::createSpriteExtra(head, [list](auto) {
            list->setVisible(!list->isVisible());
        });
        headBtn->setPosition({x, y});
        newMenu(tab, 21)->addChild(headBtn);

        for (size_t i = 0; i < opts.size(); i++) {
            auto spr = ButtonSprite::create(opts[i].c_str(), 120, true, "bigFont.fnt", "GJ_button_05.png", 24.f, 0.5f);
            auto b = CCMenuItemExt::createSpriteExtra(spr, [=](auto) {
                head->setString(opts[i].c_str());
                list->setVisible(false);
                onChange((int)i);
            });
            b->setPosition({x, y - 26.f * (i + 1)});
            list->addChild(b);
        }
    }

    // Parágrafo
    void addParagraph(CCNode* tab, std::string const& text, float y, float scale = 0.8f) {
        auto ta = TextArea::create(text, "chatFont.fnt", scale, 290.f, {0.5f, 0.5f}, 18.f, false, 0);
        ta->setPosition({CX, y});
        tab->addChild(ta);
    }

    // Code (ver) + copiar
    TextArea* addCode(CCNode* tab, CCMenu* menu, std::string const& initial, std::function<std::string()> getText, float y) {
        auto bg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
        bg->setContentSize({300, 62});
        bg->setColor({0, 0, 0});
        bg->setOpacity(160);
        bg->setPosition({CX, y});
        tab->addChild(bg);

        auto ta = TextArea::create(initial, "chatFont.fnt", 0.7f, 285.f, {0.5f, 0.5f}, 14.f, false, 0);
        ta->setPosition({CX, y});
        tab->addChild(ta);

        auto spr = ButtonSprite::create("Copiar", 70, true, "bigFont.fnt", "GJ_button_01.png", 24.f, 0.5f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [getText](auto) {
            geode::utils::clipboard::write(getText());
            Notification::create("Copiado!", NotificationIcon::Success, 1.f)->show();
        });
        btn->setPosition({CX, y - 50});
        menu->addChild(btn);
        return ta;
    }

    // ---------- Abas ----------
    void buildPlayer(CCNode* tab) {
        auto m = newMenu(tab);
        this->addToggle(tab, m, "Noclip", &LM::noclip, 190);
        this->addToggle(tab, m, "Infinite Jump", &LM::infJump, 157);
        this->addToggle(tab, m, "Invisible (Fake)", &LM::invisible, 124);
        this->addToggle(tab, m, "Auto Click", &LM::autoClick, 91);
        this->addToggle(tab, m, "Jump Power", &LM::jumpPower, 58);
    }

    void buildVisual(CCNode* tab) {
        auto m = newMenu(tab);
        this->addToggle(tab, m, "Show Hitbox", &LM::hitbox, 190);
        this->addParagraph(tab, "Mostra as hitboxes de jogador e objetos durante a gameplay. Útil para estudar fases e achar onde você morre.", 135);
    }

    void buildFeedback(CCNode* tab) {
        auto m = newMenu(tab, 2);
        this->addParagraph(tab, "Achou um bug? Copie o conteúdo abaixo e envie junto com o relato.", 185, 0.7f);

        auto dbg = [] {
            return fmt::format("GD {} | Geode {} | {} | LM {}",
                GEODE_GD_VERSION_STRING, Loader::get()->getVersion().toVString(),
                GEODE_PLATFORM_NAME, Mod::get()->getVersion().toVString());
        };
        auto tpl = [dbg] {
            return fmt::format("Bug:\nPassos:\nEsperado:\n{}", dbg());
        };

        auto current = std::make_shared<int>(0);
        auto text = [current, dbg, tpl]() -> std::string {
            return *current == 0 ? dbg() : tpl();
        };

        auto ta = this->addCode(tab, m, dbg(), text, 85);

        this->addLabel(tab, "Conteúdo:", 120.f, 145.f, true);
        this->addDropdown(tab, 345.f, 145.f, {"Debug info", "Template bug"}, [current, ta, text](int i) {
            *current = i;
            ta->setString(text());
        });
    }

    void buildConfig(CCNode* tab) {
        this->addSpeedSlider(tab, 185);
        this->addJumpSlider(tab, 130);
        this->addCpsInput(tab, 75);
    }

public:
    static LunarPopup* create() {
        auto ret = new LunarPopup();
        if (ret->init()) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
};

// ================= BOTÃO =================
static CCMenuItemSpriteExtra* makeLMButton(CCObject* target, SEL_MenuHandler cb) {
    CCSprite* spr = CCSprite::create("lm_button.png"_spr);
    if (spr) spr->setScale(40.f / spr->getContentHeight());
    else spr = ButtonSprite::create("LM");
    auto btn = CCMenuItemSpriteExtra::create(spr, target, cb);
    btn->setID("lm-button"_spr);
    return btn;
}

class $modify(LMMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto btn = makeLMButton(this, menu_selector(LMMenu::onLM));
        if (auto m = this->getChildByID("bottom-menu")) {
            m->addChild(btn);
            m->updateLayout();
        }
        return true;
    }
    void onLM(CCObject*) { LunarPopup::create()->show(); }
};

class $modify(LMPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto btn = makeLMButton(this, menu_selector(LMPause::onLM));
        if (auto m = this->getChildByID("left-button-menu")) {
            m->addChild(btn);
            m->updateLayout();
        } else {
            auto m2 = CCMenu::create();
            m2->setPosition({30, 30});
            m2->addChild(btn);
            this->addChild(m2);
        }
    }
    void onLM(CCObject*) { LunarPopup::create()->show(); }
};

// ================= CHEATS =================
class $modify(LMPlayLayer, PlayLayer) {
    struct Fields {
        float clickTimer = 0.f;
        bool pressed = false;
        bool hidP1 = false;
        bool hidP2 = false;
    };

    // Noclip
    void destroyPlayer(PlayerObject* p, GameObject* o) {
        if (LM::noclip) return;
        PlayLayer::destroyPlayer(p, o);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto f = m_fields.self();

        // Hitbox
        if (LM::hitbox) {
            m_isDebugDrawEnabled = true;
            this->updateDebugDraw();
        } else if (m_isDebugDrawEnabled) {
            m_isDebugDrawEnabled = false;
            this->updateDebugDraw();
        }

        // Invisible (fake): só esconde o sprite, colisão continua
        if (LM::invisible) {
            if (m_player1) { m_player1->setVisible(false); f->hidP1 = true; }
            if (m_player2 && m_player2->isVisible()) { m_player2->setVisible(false); f->hidP2 = true; }
        } else {
            if (f->hidP1 && m_player1) { m_player1->setVisible(true); f->hidP1 = false; }
            if (f->hidP2 && m_player2) { m_player2->setVisible(true); f->hidP2 = false; }
        }

        // Auto Click
        if (LM::autoClick) {
            f->clickTimer += dt;
            float half = 0.5f / std::clamp(LM::cps, 1.f, 60.f);
            if (f->clickTimer >= half) {
                f->clickTimer -= half;
                f->pressed = !f->pressed;
                this->handleButton(f->pressed, 1, true);
            }
        } else if (f->pressed) {
            f->pressed = false;
            f->clickTimer = 0.f;
            this->handleButton(false, 1, true);
        }
    }
};

class $modify(LMPlayer, PlayerObject) {
    // Infinite Jump
    bool pushButton(PlayerButton btn) {
        if (LM::infJump && btn == PlayerButton::Jump) m_isOnGround = true;
        return PlayerObject::pushButton(btn);
    }

    // Jump Power: multiplica a velocidade vertical no instante do pulo
    void update(float dt) {
        bool wasGround = m_isOnGround;
        PlayerObject::update(dt);
        if (LM::jumpPower && PlayLayer::get() && wasGround && !m_isOnGround && m_yVelocity > 0.0
            && !(m_isShip || m_isBird || m_isDart || m_isSwing)) {
            m_yVelocity *= LM::jumpMult;
        }
    }
};

// ================= SPEEDHACK =================
class $modify(LMScheduler, CCScheduler) {
    void update(float dt) {
        auto scene = CCDirector::get()->getRunningScene();
        bool paused = scene && scene->getChildByType<PauseLayer>(0);
        bool inGame = PlayLayer::get() != nullptr;
        CCScheduler::update((inGame && !paused) ? dt * LM::speed : dt);
    }
};
