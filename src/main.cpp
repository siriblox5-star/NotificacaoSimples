#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;

namespace LM {
    inline bool noclip = false;
    inline bool hitbox = false;
    inline float speed = 1.f;
}

// ================= POPUP =================
class LunarPopup : public Popup {
protected:
    std::vector<CCNode*> m_tabs;
    std::vector<ButtonSprite*> m_tabBtns;
    CCLabelBMFont* m_speedLabel = nullptr;

    bool init() {
        if (!Popup::init(380.f, 250.f)) return false;
        this->setTitle("Lunar Menu");

        float w = 380.f, h = 250.f;

        // ---------- Abas ----------
        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({0, 0});
        m_mainLayer->addChild(tabMenu, 5);

        char const* names[] = {"Player", "Visual", "Feedback"};
        for (int i = 0; i < 3; i++) {
            auto spr = ButtonSprite::create(names[i], 80, true, "bigFont.fnt", "GJ_button_04.png", 26.f, 0.55f);
            m_tabBtns.push_back(spr);
            auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, i](auto) { this->showTab(i); });
            btn->setPosition({w / 2 + (i - 1) * 92.f, h - 52.f});
            tabMenu->addChild(btn);

            auto tab = CCNode::create();
            tab->setContentSize({w, h});
            m_mainLayer->addChild(tab);
            m_tabs.push_back(tab);
        }

        this->buildPlayer(m_tabs[0]);
        this->buildVisual(m_tabs[1]);
        this->buildFeedback(m_tabs[2]);
        this->showTab(0);
        return true;
    }

    void showTab(int idx) {
        for (int i = 0; i < 3; i++) {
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

    // Toggle
    void addToggle(CCNode* tab, CCMenu* menu, char const* name, bool* value, float y) {
        auto lbl = CCLabelBMFont::create(name, "bigFont.fnt");
        lbl->setScale(0.5f);
        lbl->setAnchorPoint({0, 0.5f});
        lbl->setPosition({40, y});
        tab->addChild(lbl);

        auto t = CCMenuItemExt::createTogglerWithStandardSprites(0.7f, [value](CCMenuItemToggler* t) {
            *value = !t->isToggled();
        });
        t->toggle(*value);
        t->setPosition({340, y});
        menu->addChild(t);
    }

    // Slide
    void addSlider(CCNode* tab, float y) {
        m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_speedLabel->setScale(0.5f);
        m_speedLabel->setPosition({190, y + 22});
        tab->addChild(m_speedLabel);

        auto sl = Slider::create(this, menu_selector(LunarPopup::onSpeed), 0.8f);
        sl->setValue((LM::speed - 0.1f) / 2.9f);
        sl->setPosition({190, y});
        tab->addChild(sl);
        this->updateSpeedLabel();
    }

    void onSpeed(CCObject* s) {
        LM::speed = 0.1f + static_cast<SliderThumb*>(s)->getValue() * 2.9f;
        this->updateSpeedLabel();
    }

    void updateSpeedLabel() {
        m_speedLabel->setString(fmt::format("Speed: {:.2f}x", LM::speed).c_str());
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
        auto ta = TextArea::create(text, "chatFont.fnt", scale, 300.f, {0.5f, 0.5f}, 18.f, false);
        ta->setPosition({190, y});
        tab->addChild(ta);
    }

    // Code (ver) + copiar
    TextArea* addCode(CCNode* tab, CCMenu* menu, std::string const& initial, std::function<std::string()> getText, float y) {
        auto bg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
        bg->setContentSize({320, 62});
        bg->setColor({0, 0, 0});
        bg->setOpacity(160);
        bg->setPosition({190, y});
        tab->addChild(bg);

        auto ta = TextArea::create(initial, "chatFont.fnt", 0.7f, 300.f, {0.5f, 0.5f}, 14.f, false);
        ta->setPosition({190, y});
        tab->addChild(ta);

        auto spr = ButtonSprite::create("Copiar", 70, true, "bigFont.fnt", "GJ_button_01.png", 24.f, 0.5f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [getText](auto) {
            geode::utils::clipboard::write(getText());
            Notification::create("Copiado!", NotificationIcon::Success, 1.f)->show();
        });
        btn->setPosition({190, y - 50});
        menu->addChild(btn);
        return ta;
    }

    // ---------- Abas ----------
    void buildPlayer(CCNode* tab) {
        auto m = newMenu(tab);
        this->addToggle(tab, m, "Noclip", &LM::noclip, 160);
        this->addSlider(tab, 100);
    }

    void buildVisual(CCNode* tab) {
        auto m = newMenu(tab);
        this->addToggle(tab, m, "Show Hitbox", &LM::hitbox, 160);
        this->addParagraph(tab, "Mostra as hitboxes de jogador e objetos durante a gameplay. Útil para estudar fases e achar onde você morre.", 110);
    }

    void buildFeedback(CCNode* tab) {
        auto m = newMenu(tab, 2);
        this->addParagraph(tab, "Achou um bug? Copie as informações abaixo e envie junto com o relato.", 172, 0.7f);

        auto dbg = [] {
            return fmt::format("GD {} | Geode {} | {} | LM {}",
                GEODE_GD_VERSION_STRING, Loader::get()->getVersion().toVString(),
                GEODE_PLATFORM_NAME, Mod::get()->getVersion().toVString());
        };
        auto cfg = [] {
            return fmt::format("noclip={} hitbox={} speed={:.2f}", LM::noclip, LM::hitbox, LM::speed);
        };

        auto ta = this->addCode(tab, m, dbg(), dbg, 85);
        auto current = std::make_shared<int>(0);

        // reaproveita o botão copiar: o texto copiado segue o dropdown
        // (o getText acima já lê dbg; aqui trocamos exibição + conteúdo)
        this->addDropdown(tab, 250, 140, {"Debug info", "Config atual"}, [=](int i) {
            *current = i;
            ta->setString(i == 0 ? dbg() : cfg());
        });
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
    void destroyPlayer(PlayerObject* p, GameObject* o) {
        if (LM::noclip) return;
        PlayLayer::destroyPlayer(p, o);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (LM::hitbox) {
            m_isDebugDrawEnabled = true;
            this->updateDebugDraw();
        } else if (m_isDebugDrawEnabled) {
            m_isDebugDrawEnabled = false;
            this->updateDebugDraw();
        }
    }
};

class $modify(LMScheduler, CCScheduler) {
    void update(float dt) {
        auto scene = CCDirector::get()->getRunningScene();
        bool paused = scene && scene->getChildByType<PauseLayer>(0);
        bool inGame = PlayLayer::get() != nullptr;
        CCScheduler::update((inGame && !paused) ? dt * LM::speed : dt);
    }
};
