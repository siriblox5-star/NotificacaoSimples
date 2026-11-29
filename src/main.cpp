// language: C++, file: modmenu_identico.cpp, target: Android NDK, Geode 1.9.1, GD 2.2091
// *zero desenho custom — tudo vem dos sprites e fontes que o GD já tem*
// *botão flutuante = CCSprite com "GJ_button_01.png" (o mesmo botão do GD)*
// *painel = CCScale9Sprite "GJ_square01.png" + CCLabelBMFont "goldFont.fnt"*
// *tabs = CCMenuItemSpriteExtra usando o mesmo botão do GD*

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// ---------- estado ----------
struct MenuState {
    bool   open       = false;
    bool   dragging   = false;
    CCPoint btn_pos   = {50.f, 90.f};
    CCPoint drag_off  = {0.f, 0.f};
    int    active_tab = 0;
} g_menu;

struct Cheats {
    bool  godmode    = false;
    bool  noclip     = false;
    bool  auto_jump  = false;
    float speed_mul  = 1.0f;
    bool  show_hitbox= false;
    bool  show_hidden= false;
    bool  bot_on     = false;
    int   bot_fps    = 60;
} g_cheats;

// ============================================================
//  BOTÃO FLUTUANTE — sprite nativo GJ_button_01.png
// ============================================================
class FloatingButton : public CCNode {
public:
    static FloatingButton* create() {
        auto ret = new FloatingButton();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        delete ret; return nullptr;
    }

    bool init() override {
        if (!CCNode::init()) return false;

        // mesmo botão do GD — GJ_button_01.png é o frame de botão padrão
        auto spr = CCSprite::createWithSpriteFrameName("GJ_button_01.png");
        if (!spr) spr = CCSprite::create("GJ_button_01.png");
        spr->setScale(0.65f);
        addChild(spr, 0, 1);

        // "G" no centro com a fonte do GD
        auto lbl = CCLabelBMFont::create("G", "bigFont.fnt");
        lbl->setScale(0.7f);
        addChild(lbl, 1, 2);

        this->setPosition(g_menu.btn_pos);
        this->setContentSize(CCSize(50.f, 50.f));
        this->setAnchorPoint(ccp(0.5f, 0.5f));
        this->setTouchEnabled(true);
        this->setTouchMode(kCCTouchesOneByOne);
        return true;
    }

    bool ccTouchBegan(CCTouch* t, CCEvent*) override {
        auto local = convertToNodeSpace(t->getLocation());
        auto r = getContentSize();
        CCRect box(-r.width*0.5f, -r.height*0.5f, r.width, r.height);
        if (box.containsPoint(local)) {
            g_menu.dragging = true;
            g_menu.drag_off = getPosition() - t->getLocation();
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* t, CCEvent*) override {
        if (!g_menu.dragging) return;
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto np  = t->getLocation() + g_menu.drag_off;
        float h  = 25.f;
        np.x = std::clamp(np.x, h, win.width - h);
        np.y = std::clamp(np.y, h, win.height - h);
        g_menu.btn_pos = np;
        setPosition(np);
    }

    void ccTouchEnded(CCTouch* t, CCEvent*) override {
        if (g_menu.dragging) {
            auto moved = t->getLocation() - (getPosition() - g_menu.drag_off);
            if (std::abs(moved.x) < 12.f && std::abs(moved.y) < 12.f) {
                if (auto p = getParent()) {
                    if (auto ex = p->getChildByTag(9001)) ex->removeFromParent();
                    else if (auto panel = ModPanel::create()) {
                        panel->setTag(9001);
                        p->addChild(panel, 9998);
                    }
                }
            }
        }
        g_menu.dragging = false;
    }
    void ccTouchCancelled(CCTouch*, CCEvent*) override { g_menu.dragging = false; }
};

// ============================================================
//  PAINEL — visual idêntico ao GD
// ============================================================
class ModPanel : public CCLayer {
    int m_tab = 0;
public:
    static ModPanel* create() {
        auto ret = new ModPanel();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        delete ret; return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        const float W = 380.f, H = 260.f;
        auto win = CCDirector::sharedDirector()->getWinSize();
        this->setPosition(ccp((win.width - W)*0.5f, (win.height - H)*0.5f));

        // fundo — mesmo padrão do GD (GJ_square01.png)
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize(CCSize(W, H));
        bg->setPosition(W*0.5f, H*0.5f);
        addChild(bg, 0);

        // título — fonte do GD (goldFont.fnt / bigFont.fnt)
        auto title = CCLabelBMFont::create("Mod Menu", "goldFont.fnt");
        title->setScale(0.75f);
        title->setPosition(W*0.5f, H - 22.f);
        addChild(title, 2);

        // botão fechar — sprite nativo GJ_closeBtn_001.png
        auto close_spr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        if (!close_spr) close_spr = CCSprite::create("GJ_closeBtn_001.png");
        close_spr->setScale(0.7f);
        auto close_btn = CCMenuItemSpriteExtra::create(close_spr, this,
            menu_selector(ModPanel::onClose));
        auto close_menu = CCMenu::create(close_btn, nullptr);
        close_menu->setPosition(W - 22.f, H - 22.f);
        addChild(close_menu, 3);

        // tabs — mesma aparência dos botões do GD (GJ_button_02.png)
        const char* tab_names[4] = {"Player","Visual","Bot","Config"};
        auto tab_menu = CCMenu::create();
        tab_menu->setPosition(ccp(0,0));
        addChild(tab_menu, 3);

        float tab_w = (W - 40.f) / 4.f;
        for (int i = 0; i < 4; i++) {
            auto tspr = CCSprite::createWithSpriteFrameName("GJ_button_02.png");
            if (!tspr) tspr = CCSprite::create("GJ_button_02.png");
            tspr->setScale(0.55f);

            auto lbl = CCLabelBMFont::create(tab_names[i], "bigFont.fnt");
            lbl->setScale(0.32f);
            lbl->setPosition(tspr->getContentSize().width  * 0.5f,
                             tspr->getContentSize().height * 0.5f);
            tspr->addChild(lbl, 1);

            auto item = CCMenuItemSpriteExtra::create(tspr, this,
                menu_selector(ModPanel::onTab));
            item->setTag(i);
            item->setPosition(20.f + tab_w*(i+0.5f), H - 55.f);
            tab_menu->addChild(item);
        }

        // linha divisória — sprite do GD (GJ_floorLine_001.png ou traço)
        auto line = CCSprite::createWithSpriteFrameName("GJ_floorLine_001.png");
        if (line) {
            line->setScaleX((W - 40.f) / line->getContentSize().width);
            line->setScaleY(0.5f);
            line->setPosition(W*0.5f, H - 78.f);
            addChild(line, 2);
        }

        rebuildContent();
        return true;
    }

    void onTab(CCObject* s) {
        m_tab = static_cast<CCNode*>(s)->getTag();
        rebuildContent();
    }

    void onClose(CCObject*) { this->removeFromParent(); }

    void rebuildContent() {
        if (auto old = getChildByTag(300)) old->removeFromParent();

        auto content = CCNode::create();
        content->setTag(300);
        content->setPosition(ccp(0,0));
        addChild(content, 2);

        const float W = 380.f, H = 260.f;
        float y0 = H - 100.f;

        switch (m_tab) {
            case 0: buildPlayerTab(content, y0); break;
            case 1: buildVisualTab(content, y0); break;
            case 2: buildBotTab(content, y0);    break;
            case 3: buildConfigTab(content, y0); break;
        }
    }

    // ============ helpers ============
    void addToggle(CCNode* parent, const char* label, bool* value, float x, float y) {
        auto cb_on  = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
        auto cb_off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        if (!cb_on)  cb_on  = CCSprite::create("GJ_checkOn_001.png");
        if (!cb_off) cb_off = CCSprite::create("GJ_checkOff_001.png");
        cb_on->setScale(0.55f);  cb_off->setScale(0.55f);

        auto item = CCMenuItemToggler::create(cb_off, cb_on, this,
            menu_selector(ModPanel::onToggle));
        item->setPosition(x, y);
        item->toggle(*value);
        item->setTag(reinterpret_cast<intptr_t>(value));  // ponteiro como tag
        item->setUserData(value);

        auto menu = CCMenu::create(item, nullptr);
        menu->setPosition(ccp(0,0));
        parent->addChild(menu);

        auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
        lbl->setScale(0.42f);
        lbl->setAnchorPoint(ccp(0.f, 0.5f));
        lbl->setPosition(x + 18.f, y);
        parent->addChild(lbl);
    }

    void addSlider(CCNode* parent, const char* label, float* value,
                   float minv, float maxv, float x, float y) {
        auto bar = CCSprite::createWithSpriteFrameName("GJ_sliderBar_001.png");
        if (!bar) bar = CCSprite::create("sliderBar.png");
        if (bar) {
            bar->setScaleX(0.6f);
            bar->setPosition(x + 60.f, y);
            parent->addChild(bar);
        }
        auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
        lbl->setScale(0.4f);
        lbl->setAnchorPoint(ccp(0.f, 0.5f));
        lbl->setPosition(x, y);
        parent->addChild(lbl);

        auto val_lbl = CCLabelBMFont::create(
            fmt::format("{:.2f}", *value).c_str(), "bigFont.fnt");
        val_lbl->setScale(0.35f);
        val_lbl->setPosition(x + 120.f, y);
        val_lbl->setTag(reinterpret_cast<intptr_t>(value));
        parent->addChild(val_lbl);
    }

    void addButton(CCNode* parent, const char* text,
                   cocos2d::SEL_MenuHandler cb, float x, float y) {
        auto spr = CCSprite::createWithSpriteFrameName("GJ_button_01.png");
        if (!spr) spr = CCSprite::create("GJ_button_01.png");
        spr->setScale(0.55f);
        auto lbl = CCLabelBMFont::create(text, "bigFont.fnt");
        lbl->setScale(0.35f);
        lbl->setPosition(spr->getContentSize().width  * 0.5f,
                         spr->getContentSize().height * 0.5f);
        spr->addChild(lbl, 1);

        auto item = CCMenuItemSpriteExtra::create(spr, this, cb);
        item->setPosition(x, y);
        auto menu = CCMenu::create(item, nullptr);
        menu->setPosition(ccp(0,0));
        parent->addChild(menu);
    }

    void onToggle(CCObject* s) {
        auto t = static_cast<CCMenuItemToggler*>(s);
        auto v = static_cast<bool*>(t->getUserData());
        if (v) *v = t->isOn();
    }

    // ============ tabs ============
    void buildPlayerTab(CCNode* p, float y) {
        addToggle(p, "Godmode",  &g_cheats.godmode,   40.f, y);
        addToggle(p, "Noclip",   &g_cheats.noclip,    40.f, y - 30.f);
        addToggle(p, "Auto Jump",&g_cheats.auto_jump, 40.f, y - 60.f);
        addSlider(p, "Speed",    &g_cheats.speed_mul, 0.1f, 5.f, 200.f, y);
    }

    void buildVisualTab(CCNode* p, float y) {
        addToggle(p, "Show Hitbox", &g_cheats.show_hitbox, 40.f, y);
        addToggle(p, "Show Hidden", &g_cheats.show_hidden, 40.f, y - 30.f);
        addToggle(p, "Bot Overlay", &g_cheats.bot_on,      40.f, y - 60.f);
    }

    void buildBotTab(CCNode* p, float y) {
        addToggle(p, "Enable Bot", &g_cheats.bot_on, 40.f, y);
        addButton(p, "Load Macro", menu_selector(ModPanel::onLoadMacro), 40.f, y - 40.f);
        addButton(p, "Record",     menu_selector(ModPanel::onRecord),    40.f, y - 80.f);
    }

    void buildConfigTab(CCNode* p, float y) {
        addButton(p, "Save",   menu_selector(ModPanel::onSave),   40.f, y);
        addButton(p, "Reload", menu_selector(ModPanel::onReload), 40.f, y - 40.f);
    }

    void onLoadMacro(CCObject*) { log::info("load macro"); }
    void onRecord(CCObject*)    { log::info("record"); }
    void onSave(CCObject*)      { log::info("save"); }
    void onReload(CCObject*)    { log::info("reload"); }
};

// ============================================================
//  HOOKS
// ============================================================
class $modify(MenuHook, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        if (auto b = FloatingButton::create()) {
            b->setID("gdmenu-float-btn"_spr);
            this->addChild(b, 9999);
        }
        return true;
    }
};

class $modify(PlayHook, PlayLayer) {
    bool init(GJGameLevel* lvl, bool replay, bool dontCreateObjects) {
        if (!PlayLayer::init(lvl, replay, dontCreateObjects)) return false;
        if (!this->getChildByID("gdmenu-float-btn"_spr)) {
            if (auto b = FloatingButton::create()) {
                b->setID("gdmenu-float-btn"_spr);
                this->addChild(b, 9999);
            }
        }
        return true;
    }
};
