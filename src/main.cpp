// Lunar Menu - Geode 6.0.0 / GD 2.2091 (PC + Android)
#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <vector>

using namespace geode::prelude;

// =============================================================
//  FEATURES
// =============================================================
struct features_t {
    bool  auto_jump      = false;
    bool  no_clip        = false;
    float jump_height    = 1.0f;
    int   speed_hack     = 0;
    float custom_speed   = 1.0f;

    bool  show_hitboxes  = false;
    bool  show_traj      = false;
    float trail_length   = 5.0f;
    int   particle_style = 0;

    bool  mute_sfx       = false;
    float music_vol      = 1.0f;
    float sfx_vol        = 1.0f;

    bool  fps_bypass     = false;
    int   fps_limit      = 2;
    bool  practice_music = false;
};
static features_t g_features;

// =============================================================
//  MACRO
// =============================================================
struct MacroEvent { double time_ms; int button; bool pressed; };
struct Macro {
    std::string level_id;
    std::vector<MacroEvent> events;
    double duration_ms = 0.0;
};

static Macro  g_recording, g_playback;
static bool   g_is_recording = false, g_is_playing = false;
static size_t g_play_index = 0;
static std::chrono::steady_clock::time_point g_record_start, g_play_start;

static double elapsed_ms(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - start).count();
}

// =============================================================
//  FILE I/O
// =============================================================
static std::filesystem::path macro_dir() {
    std::filesystem::path p(Mod::get()->getSaveDir().string());
    p /= "macros";
    std::error_code ec;
    std::filesystem::create_directories(p, ec);
    return p;
}

static void save_macro(const Macro& m, const std::string& name) {
    matjson::Value root;
    root["level_id"]    = m.level_id;
    root["duration_ms"] = m.duration_ms;
    auto& arr = root["events"] = matjson::Value::array();
    for (const auto& e : m.events) {
        matjson::Value ev;
        ev["t"] = e.time_ms;
        ev["b"] = e.button;
        ev["p"] = e.pressed;
        arr.push(ev);
    }
    std::ofstream out(macro_dir() / (name + ".json"));
    out << root.dump(matjson::NO_INDENTATION);
}

static bool load_macro(const std::string& name, Macro& out) {
    std::ifstream in(macro_dir() / (name + ".json"));
    if (!in) return false;
    std::string raw((std::istreambuf_iterator<char>(in)),
                    std::istreambuf_iterator<char>());
    auto parsed = matjson::parse(raw);
    if (!parsed) return false;
    auto j = parsed.unwrap();

    auto lid = j["level_id"].asString();
    auto dur = j["duration_ms"].asDouble();
    if (!lid || !dur) return false;
    out.level_id    = lid.unwrap();
    out.duration_ms = dur.unwrap();

    out.events.clear();
    for (auto& ev : j["events"]) {
        auto t = ev["t"].asDouble();
        auto b = ev["b"].asInt();
        auto p = ev["p"].asBool();
        if (!t || !b || !p) continue;
        out.events.push_back({ t.unwrap(), (int)b.unwrap(), p.unwrap() });
    }
    return true;
}

static std::vector<std::string> list_macros() {
    std::vector<std::string> out;
    std::error_code ec;
    for (auto& e : std::filesystem::directory_iterator(macro_dir(), ec))
        if (e.path().extension() == ".json")
            out.push_back(e.path().stem().string());
    return out;
}

// =============================================================
//  MACRO API
// =============================================================
namespace bot_macro {
    void start_recording(const std::string& level_id) {
        g_recording = {};
        g_recording.level_id = level_id;
        g_record_start = std::chrono::steady_clock::now();
        g_is_recording = true;
    }
    void stop_recording(const std::string& name) {
        if (!g_is_recording) return;
        g_recording.duration_ms = elapsed_ms(g_record_start);
        g_is_recording = false;
        save_macro(g_recording, name);
    }
    bool start_playback(const std::string& name) {
        Macro m;
        if (!load_macro(name, m)) return false;
        g_playback   = std::move(m);
        g_play_index = 0;
        g_play_start = std::chrono::steady_clock::now();
        g_is_playing = true;
        return true;
    }
    void stop_playback() { g_is_playing = false; }
}

// =============================================================
//  HOOK DO JOGO
//  handleButton e update pertencem a GJBaseGameLayer, não a PlayLayer.
// =============================================================
class $modify(LunarGameLayer, GJBaseGameLayer) {
    bool isPlayLayer() {
        return static_cast<GJBaseGameLayer*>(PlayLayer::get()) == this;
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        if (g_is_recording && isPlayer1 && this->isPlayLayer()) {
            g_recording.events.push_back({ elapsed_ms(g_record_start), button, down });
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void update(float dt) {
        GJBaseGameLayer::update(dt);
        if (!g_is_playing || !this->isPlayLayer()) return;

        double elapsed = elapsed_ms(g_play_start);
        while (g_play_index < g_playback.events.size() &&
               g_playback.events[g_play_index].time_ms <= elapsed) {
            const auto& e = g_playback.events[g_play_index];
            GJBaseGameLayer::handleButton(e.pressed, e.button, true);
            g_play_index++;
        }
        if (g_play_index >= g_playback.events.size() &&
            elapsed >= g_playback.duration_ms) g_is_playing = false;
    }
};

// =============================================================
//  MENU POPUP
// =============================================================
class ModMenuPopup : public Popup {
protected:
    struct SliderBinding { Slider* slider; float* value; float lo; float hi; };
    struct DropdownBinding {
        ButtonSprite* sprite;
        std::string title;
        std::vector<std::string> options;
        int* selected;
    };

    int m_activeTab = 0;
    std::vector<CCMenuItemSpriteExtra*> m_tabButtons;
    std::vector<CCLayer*>               m_tabPanels;
    std::vector<bool*>                  m_toggleValues;
    std::vector<SliderBinding>          m_sliders;
    std::vector<DropdownBinding>        m_dropdowns;

    std::vector<std::string> m_macroNames;
    int                      m_selectedMacro = 0;
    CCLabelBMFont*           m_status = nullptr;
    CCLabelBMFont*           m_macroLabel = nullptr;
    TextInput*               m_nameInput = nullptr;

    // nome próprio: Popup não tem setup() virtual na v5+
    bool setupMenu() {
        // altura da tela do GD é 320, então o popup precisa ser menor
        if (!Popup::init(440.f, 290.f)) return false;
        this->setTitle("Lunar Menu");

        auto tabBar = CCMenu::create();
        tabBar->setPosition({ 0.f, 0.f });
        m_mainLayer->addChild(tabBar);

        const char* tabs[] = { "Gameplay", "Visuals", "Audio", "Misc", "Bot" };
        for (int i = 0; i < 5; i++) {
            auto lbl = CCLabelBMFont::create(tabs[i], "bigFont.fnt");
            lbl->setScale(0.45f);
            auto btn = CCMenuItemSpriteExtra::create(
                lbl, this, menu_selector(ModMenuPopup::onTabClicked));
            btn->setTag(i);
            btn->setPosition({ 55.f + i * 82.f, 235.f });
            tabBar->addChild(btn);
            m_tabButtons.push_back(btn);

            auto panel = CCLayer::create();
            m_mainLayer->addChild(panel);
            m_tabPanels.push_back(panel);
        }

        buildGameplay(m_tabPanels[0]);
        buildVisuals(m_tabPanels[1]);
        buildAudio(m_tabPanels[2]);
        buildMisc(m_tabPanels[3]);
        buildBot(m_tabPanels[4]);
        updateTabs();
        return true;
    }

    CCMenu* makeMenu(CCLayer* panel) {
        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        panel->addChild(menu);
        return menu;
    }

    void addLabel(CCLayer* panel, const char* text, float y) {
        auto l = CCLabelBMFont::create(text, "bigFont.fnt");
        l->setScale(0.45f);
        l->setAnchorPoint({ 0.f, 0.5f });
        l->setPosition({ 30.f, y });
        panel->addChild(l);
    }

    void addToggle(CCLayer* panel, CCMenu* menu, const char* text, bool* state, float y) {
        addLabel(panel, text, y);
        auto on  = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
        auto off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        on->setScale(0.7f);
        off->setScale(0.7f);
        auto t = CCMenuItemToggler::create(
            off, on, this, menu_selector(ModMenuPopup::onToggle));
        t->setPosition({ 390.f, y });
        t->setTag(static_cast<int>(m_toggleValues.size()));
        t->toggle(*state);
        m_toggleValues.push_back(state);
        menu->addChild(t);
    }

    void addSlider(CCLayer* panel, const char* text, float* value, float lo, float hi, float y) {
        addLabel(panel, text, y);
        auto s = Slider::create(this, menu_selector(ModMenuPopup::onSliderMoved), 0.8f);
        s->setPosition({ 310.f, y });
        s->setValue((*value - lo) / (hi - lo));
        s->updateBar();
        panel->addChild(s);
        m_sliders.push_back({ s, value, lo, hi });
    }

    void addDropdown(CCLayer* panel, CCMenu* menu, const char* text, const char* prefix,
                     std::vector<std::string> options, int* selected, float y) {
        addLabel(panel, text, y);
        std::string caption = std::string(prefix) + ": " + options[*selected];
        auto spr = ButtonSprite::create(
            caption.c_str(), "goldFont.fnt", "GJ_button_01.png", 0.7f);
        spr->setScale(0.8f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(ModMenuPopup::onDropdownClicked));
        btn->setPosition({ 320.f, y });
        btn->setTag(static_cast<int>(m_dropdowns.size()));
        m_dropdowns.push_back({ spr, prefix, std::move(options), selected });
        menu->addChild(btn);
    }

    void buildGameplay(CCLayer* p) {
        auto m = makeMenu(p);
        addToggle(p, m, "Auto Jump", &g_features.auto_jump, 195.f);
        addToggle(p, m, "No Clip", &g_features.no_clip, 160.f);
        addSlider(p, "Jump Height", &g_features.jump_height, 0.5f, 5.0f, 125.f);
        addDropdown(p, m, "Speed Mode", "Speed", { "Normal", "2x", "3x", "Custom" },
            &g_features.speed_hack, 90.f);
        addSlider(p, "Custom Speed", &g_features.custom_speed, 0.1f, 10.0f, 50.f);
    }

    void buildVisuals(CCLayer* p) {
        auto m = makeMenu(p);
        addToggle(p, m, "Show Hitboxes", &g_features.show_hitboxes, 195.f);
        addToggle(p, m, "Show Trajectory", &g_features.show_traj, 160.f);
        addSlider(p, "Trail Length", &g_features.trail_length, 1.0f, 20.0f, 125.f);
        addDropdown(p, m, "Particles", "Style", { "Default", "Neon", "Fire", "Ice" },
            &g_features.particle_style, 90.f);
    }

    void buildAudio(CCLayer* p) {
        auto m = makeMenu(p);
        addToggle(p, m, "Mute SFX", &g_features.mute_sfx, 195.f);
        addSlider(p, "Music Volume", &g_features.music_vol, 0.f, 1.f, 155.f);
        addSlider(p, "SFX Volume", &g_features.sfx_vol, 0.f, 1.f, 115.f);
    }

    void buildMisc(CCLayer* p) {
        auto m = makeMenu(p);
        addToggle(p, m, "FPS Bypass", &g_features.fps_bypass, 195.f);
        addDropdown(p, m, "FPS Limit", "FPS", { "30", "60", "120", "240", "Unlimited" },
            &g_features.fps_limit, 155.f);
        addToggle(p, m, "Practice Music", &g_features.practice_music, 115.f);
    }

    void buildBot(CCLayer* p) {
        m_macroNames = list_macros();

        m_status = CCLabelBMFont::create("idle", "bigFont.fnt");
        m_status->setScale(0.5f);
        m_status->setPosition({ 220.f, 200.f });
        p->addChild(m_status);

        m_nameInput = TextInput::create(220.f, "macro name");
        m_nameInput->setPosition({ 220.f, 163.f });
        p->addChild(m_nameInput);

        auto m = makeMenu(p);
        auto addButton = [&](const char* text, SEL_MenuHandler cb, float x) {
            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(text, "goldFont.fnt", "GJ_button_01.png", 0.7f),
                this, cb);
            btn->setPosition({ x, 115.f });
            m->addChild(btn);
        };
        addButton("Rec", menu_selector(ModMenuPopup::onRecord), 120.f);
        addButton("Play", menu_selector(ModMenuPopup::onPlay), 220.f);
        addButton("Stop", menu_selector(ModMenuPopup::onStop), 320.f);

        addLabel(p, "Macro", 60.f);
        m_macroLabel = CCLabelBMFont::create(
            m_macroNames.empty() ? "no macros" : m_macroNames[0].c_str(),
            "bigFont.fnt");
        m_macroLabel->setScale(0.5f);
        auto dd = CCMenuItemSpriteExtra::create(
            m_macroLabel, this, menu_selector(ModMenuPopup::onMacroCycle));
        dd->setPosition({ 250.f, 60.f });
        m->addChild(dd);

        updateStatus();
    }

    void updateTabs() {
        for (int i = 0; i < (int)m_tabButtons.size(); i++) {
            m_tabButtons[i]->setColor(i == m_activeTab ? ccWHITE : ccc3(150, 150, 150));
            m_tabPanels[i]->setVisible(i == m_activeTab);
        }
    }

    void onTabClicked(CCObject* sender) {
        m_activeTab = static_cast<CCNode*>(sender)->getTag();
        updateTabs();
    }

    void onToggle(CCObject* sender) {
        bool* value = m_toggleValues[static_cast<CCNode*>(sender)->getTag()];
        *value = !*value;
    }

    // o sender de um Slider é o SliderThumb, não o Slider
    void onSliderMoved(CCObject* sender) {
        auto thumb = static_cast<SliderThumb*>(sender);
        for (auto& b : m_sliders) {
            if (b.slider->getThumb() == thumb) {
                *b.value = b.lo + thumb->getValue() * (b.hi - b.lo);
                break;
            }
        }
    }

    void onDropdownClicked(CCObject* sender) {
        auto& d = m_dropdowns[static_cast<CCNode*>(sender)->getTag()];
        *d.selected = (*d.selected + 1) % static_cast<int>(d.options.size());
        std::string caption = d.title + ": " + d.options[*d.selected];
        d.sprite->setString(caption.c_str());
    }

    void onMacroCycle(CCObject*) {
        if (m_macroNames.empty()) return;
        m_selectedMacro = (m_selectedMacro + 1) % static_cast<int>(m_macroNames.size());
        m_macroLabel->setString(m_macroNames[m_selectedMacro].c_str());
    }

    void refreshMacros() {
        m_macroNames = list_macros();
        m_selectedMacro = 0;
        m_macroLabel->setString(
            m_macroNames.empty() ? "no macros" : m_macroNames[0].c_str());
    }

    void onRecord(CCObject*) {
        std::string name = m_nameInput->getString();
        if (name.empty()) {
            m_status->setString("need name");
            return;
        }
        if (g_is_recording) {
            bot_macro::stop_recording(name);
            refreshMacros();
        } else {
            bot_macro::start_recording("current");
        }
        updateStatus();
    }

    void onPlay(CCObject*) {
        if (m_macroNames.empty()) return;
        bot_macro::start_playback(m_macroNames[m_selectedMacro]);
        updateStatus();
    }

    void onStop(CCObject*) {
        bot_macro::stop_playback();
        if (g_is_recording) {
            bot_macro::stop_recording("stopped");
            refreshMacros();
        }
        updateStatus();
    }

    void updateStatus() {
        m_status->setString(
            g_is_recording ? "recording..." :
            g_is_playing   ? "playing..."   : "idle");
    }

public:
    static ModMenuPopup* create() {
        auto popup = new ModMenuPopup();
        if (popup->setupMenu()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

// =============================================================
//  KEYBINDS (PC)
// =============================================================
#if !defined(GEODE_IS_ANDROID) && !defined(GEODE_IS_IOS)
#include <Geode/modify/CCKeyboardDispatcher.hpp>
class $modify(KeyDispHook, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat, double t) {
        if (down && !repeat) {
            if (key == KEY_F7) {
                if (auto p = ModMenuPopup::create()) p->show();
            } else if (key == KEY_F8) {
                if (g_is_recording) bot_macro::stop_recording("quick");
                else                bot_macro::start_recording("quick");
            } else if (key == KEY_F9) {
                if (g_is_playing) bot_macro::stop_playback();
                else {
                    auto macros = list_macros();
                    if (!macros.empty()) bot_macro::start_playback(macros.front());
                }
            }
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat, t);
    }
};
#endif

// =============================================================
//  MOBILE: botão no menu principal
// =============================================================
#if defined(GEODE_IS_ANDROID) || defined(GEODE_IS_IOS)
class $modify(LunarMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        if (auto menu = this->getChildByID("bottom-menu")) {
            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Menu", "goldFont.fnt", "GJ_button_01.png", 0.7f),
                this, menu_selector(LunarMenuLayer::onOpenMenu));
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onOpenMenu(CCObject*) {
        if (auto p = ModMenuPopup::create()) p->show();
    }
};
#endif

$on_mod(Loaded) {
    log::info("lunar_menu loaded");
}
