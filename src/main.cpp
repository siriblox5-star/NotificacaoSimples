#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <array>

using namespace geode::prelude;

// ---------- Lista de opcoes (para criar uma nova, adicione uma linha aqui) ----------
struct Feature {
    const char* key;    // nome salvo
    const char* label;  // texto mostrado
    int tab;            // 0 = INTERFACE, 1 = AUDIO
};

static constexpr std::array<Feature, 3> kFeatures = {{
    {"show_fps", "Mostrar FPS",            0},
    {"welcome",  "Aviso ao abrir o jogo",  0},
    {"mute_bgm", "Mutar musica de fundo",  1},
}};

static constexpr std::array<const char*, 3> kTabs = {"INTERFACE", "AUDIO", "SOBRE"};

static bool isOn(const char* key) {
    return Mod::get()->getSavedValue<bool>(key, false);
}

static void applyFeature(std::string_view key, bool on) {
    if (key == "show_fps") {
        CCDirector::get()->setDisplayStats(on);
    } else if (key == "mute_bgm") {
        float vol = on ? 0.f : GameManager::get()->m_bgVolume;
        FMODAudioEngine::sharedEngine()->setBackgroundMusicVolume(vol);
    }
}

static void applyAll() {
    for (auto& f : kFeatures) applyFeature(f.key, isOn(f.key));
}

// ---------- Popup do menu ----------
class ModMenu : public Popup {
protected:
    int m_tab = 0;
    CCMenu* m_tabMenu = nullptr;
    CCMenu* m_featureMenu = nullptr;
    CCNode* m_content = nullptr;

    bool init() {
        if (!Popup::init(440.f, 280.f)) return false;
        this->setTitle("MOD MENU");

        m_tabMenu = CCMenu::create();
        m_tabMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(m_tabMenu);

        m_content = CCNode::create();
        m_content->setPosition({150.f, 0.f});
        m_mainLayer->addChild(m_content);

        m_featureMenu = CCMenu::create();
        m_featureMenu->setPosition({0.f, 0.f});
        m_content->addChild(m_featureMenu);

        refresh();
        return true;
    }

    void refresh() {
        m_tabMenu->removeAllChildren();
        m_featureMenu->removeAllChildren();
        // remove os textos, mantendo o menu das opcoes
        for (auto child : CCArrayExt<CCNode*>(m_content->getChildren())) {
            if (child != m_featureMenu) child->removeFromParent();
        }

        // abas
        for (int i = 0; i < static_cast<int>(kTabs.size()); i++) {
            auto spr = ButtonSprite::create(
                kTabs[i], 110, true, "bigFont.fnt",
                i == m_tab ? "GJ_button_01.png" : "GJ_button_04.png",
                28.f, 0.6f
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(ModMenu::onTab)
            );
            btn->setTag(i);
            btn->setPosition({75.f, 205.f - i * 36.f});
            m_tabMenu->addChild(btn);
        }

        // conteudo da aba
        if (m_tab == 2) {
            auto txt = CCLabelBMFont::create("Mod Menu v1.0.0", "bigFont.fnt");
            txt->setScale(0.6f);
            txt->setPosition({135.f, 140.f});
            m_content->addChild(txt);
            return;
        }

        float y = 200.f;
        for (int i = 0; i < static_cast<int>(kFeatures.size()); i++) {
            auto& f = kFeatures[i];
            if (f.tab != m_tab) continue;

            auto toggler = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(ModMenu::onToggle), 0.7f
            );
            toggler->setTag(i);
            toggler->toggle(isOn(f.key));
            toggler->setPosition({25.f, y});
            m_featureMenu->addChild(toggler);

            auto label = CCLabelBMFont::create(f.label, "bigFont.fnt");
            label->setAnchorPoint({0.f, 0.5f});
            label->setScale(0.5f);
            label->setPosition({50.f, y});
            m_content->addChild(label);

            y -= 38.f;
        }
    }

    void onTab(CCObject* sender) {
        m_tab = sender->getTag();
        refresh();
    }

    void onToggle(CCObject* sender) {
        auto toggler = static_cast<CCMenuItemToggler*>(sender);
        bool on = !toggler->isToggled(); // no callback o estado ainda e o antigo
        auto& f = kFeatures[sender->getTag()];
        Mod::get()->setSavedValue<bool>(f.key, on);
        applyFeature(f.key, on);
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

// ---------- Botao no menu principal ----------
class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        applyAll();

        static bool first = true;
        if (first) {
            first = false;
            if (isOn("welcome")) {
                Notification::create("Mod Menu carregado!", NotificationIcon::Success, 2.f)->show();
            }
        }

        if (auto menu = this->getChildByID("bottom-menu")) {
            auto spr = CCSprite::createWithSpriteFrameName("GJ_hammerIcon_001.png");
            if (spr) {
                auto btn = CCMenuItemSpriteExtra::create(
                    spr, this, menu_selector(MyMenuLayer::onOpenModMenu)
                );
                btn->setID("modmenu-button"_spr);
                menu->addChild(btn);
                menu->updateLayout();
            }
        }
        return true;
    }

    void onOpenModMenu(CCObject*) {
        ModMenu::create()->show();
    }
};
