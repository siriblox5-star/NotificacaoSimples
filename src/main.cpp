// language: C++, file: main.cpp, target: Geode 6.0.0 (PC) + Geode mobile 1.9.1
// Diferenças tratadas por #ifdef:
//   GEODE_IS_ANDROID / GEODE_IS_IOS  -> mobile 1.9.1 (GD 2.2 Android/iOS)
//   else                              -> PC 6.0.0 (GD 2.2091 Windows)
// Notas de API:
//   PC 6.0:    PlayLayer::queueButton(int, bool, bool, double)
//   Mobile 1.9: GJBaseGameLayer::handleButton(bool push, int button, bool isPlayer2)
//   Popup:     setup() em ambos; overload init(w,h) existe nos dois.
//   matjson:   asString/asDouble/asInt/asBool (Result<>) — idêntico no 6.0 e 1.9.1.

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/file.hpp>
#include <fstream>
#include <vector>
#include <chrono>
#include <filesystem>

using namespace geode::prelude;

// =============================================================
//  FEATURE STATE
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
//  MACRO TYPES + STATE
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

// =============================================================
//  MACRO I/O — std::filesystem direto (Geode 6 aceita, e evita depender de asp::fs)
// =============================================================
static std::filesystem::path macro_dir() {
    auto p = Mod::get()->getSaveDir() / "macros";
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
//  PLAYLAYER HOOK — split por target
// =============================================================
class $modify(PlayLayer) {

#if defined(GEODE_IS_ANDROID) || defined(GEODE_IS_IOS)
    // ---- MOBILE 1.9.1 / GD 2.2 ----
    // handleButton(bool push, int button, bool isPlayer2)
    void handleButton(bool push, int button, bool isPlayer2) {
        if (g_is_recording && !isPlayer2) {
            double t = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - g_record_start).count();
            g_recording.events.push_back({ t, button, push });
        }
        PlayLayer::handleButton(push, button, isPlayer2);
    }

    void update(float dt) {
        PlayLayer::update(dt);
        if (!g_is_playing) return;
        double elapsed = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - g_play_start).count();
        while (g_play_index < g_playback.events.size() &&
               g_playback.events[g_play_index].time_ms <= elapsed) {
            const auto& e = g_playback.events[g_play_index];
            PlayLayer::handleButton(e.pressed, e.button, false);
            g_play_index++;
        }
        if (g_play_index >= g_playback.events.size() &&
            elapsed >= g_playback.duration_ms) g_is_playing = false;
    }

#else
    // ---- PC 6.0.0 / GD 2.2091 ----
    // queueButton(int, bool push, bool isPlayer2, double timestamp)
    void queueButton(int button, bool push, bool isPlayer2, double timestamp) {
        if (g_is_recording && !isPlayer2) {
            double t = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - g_record_start).count();
            g_recording.events.push_back({ t, button, push });
        }
        PlayLayer::queueButton(button, push, isPlayer2, timestamp);
    }

    void update(float dt) {
        PlayLayer::update(dt);
        if (!g_is_playing) return;
        double elapsed = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - g_play_start).count();
        while (g_play_index < g_playback.events.size() &&
               g_playback.events[g_play_index].time_ms <= elapsed) {
            const auto& e = g_playback.events[g_play_index];
            PlayLayer::queueButton(e.button, e.pressed, false, 0.0);
            g_play_index++;
        }
        if (g_play_index >= g_playback.events.size() &&
            elapsed >= g_playback.duration_ms) g_is_playing = false;
    }
#endif
};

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
        g_recording.duration_ms = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - g_record_start).count();
        g_is_recording = false;
        save_macro(g_recording, name);
        log::info("saved macro '{}' ({} events)", name, g_recording.events.size());
    }

    bool start_playback(const std::string& name) {
        Macro m;
        if (!load_macro(name, m)) { log::warn("macro '{}' not found", name); return false; }
        g_playback   = std::move(m);
        g_play_index = 0;
        g_play_start = std::chrono::steady_clock::now();
        g_is_playing = true;
        return true;
    }

    void stop_playback() { g_is_playing = false; }
    bool is_recording()  { return g_is_recording; }
    bool is_playing()    { return g_is_playing; }
}

// =============================================================
//  MENU POPUP — API igual em ambos (setup() + init(w,h))
// =============================================================
class ModMenuPopup : public Popup<> {
protected:
    int             m_active_tab = 0;
    CCMenu*         m_tab_bar = nullptr;
    std::vector<CCMenuItemSpriteExtra*> m_tab_buttons;
    std::vector<CCLayer*>               m_tab_panels;

    std::vector<std::string> m_macro_names;
    int                      m_selected = 0;
    CCLabelBMFont*           m_status = nullptr;
    CCLabelBMFont*           m_dropdown_lbl = nullptr;
    TextInput*               m_name_input = nullptr;

    bool setup() override {
        if (!Popup::init(480.f, 340.f)) return false;
        this->setTitle("Lunar Menu");

        m_tab_bar = CCMenu::create();
        m_tab_bar->setPosition({ 0.f, m_mainLayer->getContentSize().height - 60.f });
        m_mainLayer->addChild(m_tab_bar);

        const char* tabs[] = { "Gameplay", "Visuals", "Audio", "Misc", "Bot" };
        float x = 25.f;
        for (int i = 0; i < 5; i++) {
            auto lbl = CCLabelBMFont::create(tabs[i], "bigFont.fnt");
            lbl->setScale(0.5f);
            auto btn = CCMenuItemSpriteExtra::create(
                lbl, this, menu_selector(ModMenuPopup::onTabClicked));
            btn->setTag(i);
            btn->setPosition({ x, 0.f });
            m_tab_bar->addChild(btn);
            m_tab_buttons.push_back(btn);
            x += 88.f;
        }

        for (int i = 0; i < 5; i++) {
            auto panel = CCLayer::create();
            panel->setVisible(i == 0);
            m_mainLayer->addChild(panel);
            m_tab_panels.push_back(panel);
        }
        build_gameplay(m_tab_panels[0]);
        build_visuals(m_tab_panels[1]);
        build_audio(m_tab_panels[2]);
        build_misc(m_tab_panels[3]);
        build_bot(m_tab_panels[4]);
        update_tab_visuals();
        return true;
    }

    // ---------- helpers ----------
    CCLabelBMFont* label(const char* t, CCPoint p, float s = 0.45f) {
        auto l = CCLabelBMFont::create(t, "bigFont.fnt");
        l->setScale(s);
        l->setAnchorPoint({ 0.f, 0.5f });
        l->setPosition(p);
        return l;
    }

    CCMenuItemToggler* toggle(bool* state, SEL_MenuHandler cb, CCPoint p) {
        auto on  = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
        auto off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        on->setScale(0.7f); off->setScale(0.7f);
        auto t = CCMenuItemToggler::create(off, on, this, cb);
        t->setPosition(p);
        t->toggle(*state);
        return t;
    }

    Slider* slider(float* val, float lo, float hi, CCPoint p) {
        auto s = Slider::create(this, menu_selector(ModMenuPopup::onSliderMoved), 0.8f);
        s->setPosition(p);
        s->m_min = lo;
        s->m_max = hi;
        s->setValue((*val - lo) / (hi - lo));
        s->setTag(reinterpret_cast<intptr_t>(val));
        return s;
    }

    CCMenuItemSpriteExtra* dropdown(
        const char* lbl_text, std::vector<const char*> opts, int* sel, CCPoint p
    ) {
        std::string s = std::string(lbl_text) + ": " + opts[*sel];
        auto spr = ButtonSprite::create(s.c_str(), "goldFont.fnt", "GJ_button_01.png", 0.7f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(ModMenuPopup::onDropdownClicked));
        btn->setPosition(p);
        return btn;
    }

    // ---------- panels ----------
    void build_gameplay(CCLayer* p) {
        auto m = CCMenu::create(); m->setPosition({ 0.f, 0.f }); p->addChild(m);
        p->addChild(label("Auto Jump",      { 30.f, 240.f }));
        m->addChild(toggle(&g_features.auto_jump, menu_selector(ModMenuPopup::onToggle), { 400.f, 240.f }));
        p->addChild(label("No Clip",        { 30.f, 210.f }));
        m->addChild(toggle(&g_features.no_clip,   menu_selector(ModMenuPopup::onToggle), { 400.f, 210.f }));
        p->addChild(label("Jump Height",    { 30.f, 170.f }));
        p->addChild(slider(&g_features.jump_height, 0.5f, 5.0f, { 250.f, 170.f }));
        p->addChild(label("Speed Mode",     { 30.f, 130.f }));
        m->addChild(dropdown("Speed", { "Normal", "2x", "3x", "Custom" },
            &g_features.speed_hack, { 300.f, 130.f }));
        p->addChild(label("Custom Speed",   { 30.f, 90.f }));
        p->addChild(slider(&g_features.custom_speed, 0.1f, 10.0f, { 250.f, 90.f }));
    }

    void build_visuals(CCLayer* p) {
        auto m = CCMenu::create(); m->setPosition({ 0.f, 0.f }); p->addChild(m);
        p->addChild(label("Show Hitboxes",   { 30.f, 240.f }));
        m->addChild(toggle(&g_features.show_hitboxes, menu_selector(ModMenuPopup::onToggle), { 400.f, 240.f }));
        p->addChild(label("Show Trajectory", { 30.f, 210.f }));
        m->addChild(toggle(&g_features.show_traj,     menu_selector(ModMenuPopup::onToggle), { 400.f, 210.f }));
        p->addChild(label("Trail Length",    { 30.f, 170.f }));
        p->addChild(slider(&g_features.trail_length, 1.0f, 20.0f, { 250.f, 170.f }));
        p->addChild(label("Particles",       { 30.f, 130.f }));
        m->addChild(dropdown("Style", { "Default", "Neon", "Fire", "Ice" },
            &g_features.particle_style, { 300.f, 130.f }));
    }

    void build_audio(CCLayer* p) {
        auto m = CCMenu::create(); m->setPosition({ 0.f, 0.f }); p->addChild(m);
        p->addChild(label("Mute SFX",     { 30.f, 240.f }));
        m->addChild(toggle(&g_features.mute_sfx, menu_selector(ModMenuPopup::onToggle), { 400.f, 240.f }));
        p->addChild(label("Music Volume", { 30.f, 200.f }));
        p->addChild(slider(&g_features.music_vol, 0.f, 1.f, { 250.f, 200.f }));
        p->addChild(label("SFX Volume",   { 30.f, 160.f }));
        p->addChild(slider(&g_features.sfx_vol,   0.f, 1.f, { 250.f, 160.f }));
    }

    void build_misc(CCLayer* p) {
        auto m = CCMenu::create(); m->setPosition({ 0.f, 0.f }); p->addChild(m);
        p->addChild(label("FPS Bypass",     { 30.f, 240.f }));
        m->addChild(toggle(&g_features.fps_bypass, menu_selector(ModMenuPopup::onToggle), { 400.f, 240.f }));
        p->addChild(label("FPS Limit",      { 30.f, 200.f }));
        m->addChild(dropdown("FPS", { "30", "60", "120", "240", "Unlimited" },
            &g_features.fps_limit, { 300.f, 200.f }));
        p->addChild(label("Practice Music", { 30.f, 160.f }));
        m->addChild(toggle(&g_features.practice_music, menu_selector(ModMenuPopup::onToggle), { 400.f, 160.f }));
    }

    void build_bot(CCLayer* p) {
        m_macro_names = list_macros();

        m_status = CCLabelBMFont::create("idle", "bigFont.fnt");
        m_status->setScale(0.55f);
        m_status->setPosition({ 240.f, 260.f });
        p->addChild(m_status);

        m_name_input = TextInput::create(220.f, "macro name");
        m_name_input->setPosition({ 240.f, 215.f });
        p->addChild(m_name_input);

        auto m = CCMenu::create(); m->setPosition({ 0.f, 0.f }); p->addChild(m);

        auto rec = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Rec", "goldFont.fnt", "GJ_button_01.png", 0.7f),
            this, menu_selector(ModMenuPopup::onRecord));
        rec->setPosition({ 120.f, 160.f }); m->addChild(rec);

        auto play = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Play", "goldFont.fnt", "GJ_button_01.png", 0.7f),
            this, menu_selector(ModMenuPopup::onPlay));
        play->setPosition({ 240.f, 160.f }); m->addChild(play);

        auto stop = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Stop", "goldFont.fnt", "GJ_button_01.png", 0.7f),
            this, menu_selector(ModMenuPopup::onStop));
        stop->setPosition({ 360.f, 160.f }); m->addChild(stop);

        m_dropdown_lbl = CCLabelBMFont::create(
            m_macro_names.empty() ? "no macros" : m_macro_names[0].c_str(),
            "bigFont.fnt");
        m_dropdown_lbl->setScale(0.5f);
        auto dd = CCMenuItemSpriteExtra::create(
            m_dropdown_lbl, this, menu_selector(ModMenuPopup::onDropdownCycle));
        dd->setPosition({ 240.f, 100.f }); m->addChild(dd);
        p->addChild(label("Macro select", { 30.f, 100.f }));
    }

    // ---------- callbacks ----------
    void update_tab_visuals() {
        for (int i = 0; i < (int)m_tab_buttons.size(); i++) {
            m_tab_buttons[i]->setColor(i == m_active_tab ? ccWHITE : ccc3(150,150,150));
            m_tab_panels[i]->setVisible(i == m_active_tab);
        }
    }
    void onTabClicked(CCObject* s) {
        m_active_tab = static_cast<CCMenuItemSpriteExtra*>(s)->getTag();
        update_tab_visuals();
    }
    void onToggle(CCObject*) {}
    void onSliderMoved(CCObject* s) {
        auto sl = static_cast<Slider*>(s);
        float* ptr = reinterpret_cast<float*>(sl->getTag());
        if (ptr) *ptr = sl->m_min + sl->getValue() * (sl->m_max - sl->m_min);
    }
    void onDropdownClicked(CCObject*) {}
    void onDropdownCycle(CCObject*) {
        if (m_macro_names.empty()) return;
        m_selected = (m_selected + 1) % m_macro_names.size();
        m_dropdown_lbl->setString(m_macro_names[m_selected].c_str());
    }
    void onRecord(CCObject*) {
        auto name = m_name_input->getString();
        if (name.empty()) { m_status->setString("need name"); return; }
        if (g_is_recording) {
            bot_macro::stop_recording(name);
            m_macro_names = list_macros();
        } else {
            bot_macro::start_recording("current");
        }
        update_status();
    }
    void onPlay(CCObject*) {
        if (m_macro_names.empty()) return;
        bot_macro::start_playback(m_macro_names[m_selected]);
        update_status();
    }
    void onStop(CCObject*) {
        bot_macro::stop_playback();
        if (g_is_recording) bot_macro::stop_recording("stopped");
        update_status();
    }
    void update_status() {
        m_status->setString(
            g_is_recording ? "recording..." :
            g_is_playing   ? "playing..."   : "idle");
    }

public:
    static ModMenuPopup* create() {
        auto p = new ModMenuPopup();
        if (p->init(480.f, 340.f)) { p->autorelease(); return p; }
        delete p; return nullptr;
    }
};

// =============================================================
//  KEYBINDS — mobile não tem teclado, deixa F7/F8/F9 no PC só
//  Mobile: chamar ModMenuPopup::create() de um botão no menu do jogo
//  (ex: adicionar um CCMenuItemSpriteExtra no MainMenu)
// =============================================================
#if !defined(GEODE_IS_ANDROID) && !defined(GEODE_IS_IOS)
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
                else if (!list_macros().empty())
                    bot_macro::start_playback(list_macros().front());
            }
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat, t);
    }
};
#endif

// =============================================================
//  Mobile entry: botão no menu principal
// =============================================================
#if defined(GEODE_IS_ANDROID) || defined(GEODE_IS_IOS)
#include <Geode/modify/MenuLayer.hpp>
class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Menu", "goldFont.fnt", "GJ_button_01.png", 0.7f),
            this, menu_selector(MenuLayer::onOpenMenu));
        btn->setPosition({ 60.f, 60.f });
        this->getChildByID("bottom-menu")->addChild(btn);
        return true;
    }
    void onOpenMenu(CCObject*) {
        if (auto p = ModMenuPopup::create()) p->show();
    }
};
#endif

// =============================================================
//  LOAD
// =============================================================
$on_mod(Loaded) {
    log::info("lunar_menu loaded — target: {}",
#if defined(GEODE_IS_ANDROID)
        "android-1.9.1"
#elif defined(GEODE_IS_IOS)
        "ios-1.9.1"
#else
        "pc-6.0.0"
#endif
    );
}
