// language: C++, file: main.cpp, target: Geode SDK 1.9.1 / GD 2.2091 Android
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/PlayerObject.hpp>
#include <Geode/binding/PlayLayer.hpp>

using namespace geode::prelude;

struct LunarState {
    static inline bool menu_open   = false;
    static inline bool noclip      = true;
    static inline bool auto_jump   = false;
    static inline bool jump_hack   = false;
    static inline bool speed_hack  = false;
    static inline bool god_mode    = false;
    static inline bool hitbox_mult = false;
    static inline bool auto_play   = false;
    static inline bool auto_place  = false;
    static inline bool set_start   = false;
    static inline bool fps_bypass  = false;
    static inline bool discord_rpc = false;
};

// =========================================================
// AUTO PLAY (Blindado)
// =========================================================
class $modify(LunarPlayLayer, PlayLayer) {
    void botJump(PlayerObject* player) {
        if (player && !player->m_isDead) player->pushButton(PlayerButton::Jump);
    }
    void botRelease(PlayerObject* player) {
        if (player && !player->m_isDead) player->releaseButton(PlayerButton::Jump);
    }

    bool willDie(PlayerObject* player) {
        auto objects = this->m_objects;
        if (!objects || objects->count() == 0) return false;
        
        float pX = player->getPositionX();
        
        for (GameObject* obj : geode::cocos::CCArrayExt<GameObject*>(objects)) {
            if (!obj || !obj->m_isActivated) continue;
            float oX = obj->getPositionX();
            if (oX > pX && oX < pX + 60.f) {
                auto rect = obj->getObjectRect();
                if (obj->m_objectType == GameObjectType::Solid && rect.size.height > 20.f) {
                    return true;
                }
            }
        }
        return false;
    }

    void update(float dt) {
        PlayLayer::update(dt);
        
        if (!LunarState::auto_play) return;
        if (!this->m_player1) return;
        
        PlayerObject* p = this->m_player1;
        if (p->m_isDead) return;
        
        if (p->m_isOnGround && this->willDie(p)) {
            this->botJump(p);
        } else {
            this->botRelease(p);
        }
    }
};

// =========================================================
// BOTÃO FLUTUANTE ARRASTÁVEL
// =========================================================
class DraggableButton : public CCMenuItemSpriteExtra {
public:
    bool m_dragging = false;
    CCPoint m_offset;

    static DraggableButton* create(CCNode* normalSprite, CCObject* target, SEL_MenuHandler selector) {
        auto ret = new DraggableButton();
        if (ret && ret->init(normalSprite, nullptr, target, selector)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    virtual void selected() {
        m_dragging = false;
        CCMenuItemSpriteExtra::selected();
    }

    virtual void unselected() {
        if (!m_dragging) {
            CCMenuItemSpriteExtra::unselected();
        }
    }
};

class $modify(ModMenuLayer, MenuLayer) {
    struct Fields {
        CCNode* m_menu_root    = nullptr;
        CCNode* m_content_node = nullptr;
        CCMenu* m_tab_menu     = nullptr;
        DraggableButton* m_float_btn = nullptr;
        CCMenu* m_float_menu   = nullptr;
        int     m_current_tab  = 0;
        
        bool    m_is_dragging  = false;
        CCPoint m_drag_offset;
        CCPoint m_last_touch_pos;
    };

    bool init() {
        if (!MenuLayer::init()) return false;

        auto win = CCDirector::sharedDirector()->getWinSize();

        // --- Botão flutuante ---
        auto floatBtnSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        if (!floatBtnSpr) floatBtnSpr = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        
        m_fields->m_float_btn = DraggableButton::create(
            floatBtnSpr, this, menu_selector(ModMenuLayer::onToggleMenu));
        m_fields->m_float_btn->setScale(0.8f);
        m_fields->m_float_btn->setPosition({ win.width - 30.f, win.height - 30.f });

        m_fields->m_float_menu = CCMenu::create();
        m_fields->m_float_menu->addChild(m_fields->m_float_btn);
        m_fields->m_float_menu->setPosition({ 0, 0 });
        // Habilita toque no menu
        m_fields->m_float_menu->setTouchMode(cocos2d::kCCMenuTouchModeOneByOne);
        this->addChild(m_fields->m_float_menu, 200);

        // Listener de toque global para o arrasto
        auto listener = cocos2d::CCEventListenerTouchOneByOne::create();
        // Como não temos a classe do listener, usamos o truque do scheduler pra ler o toque
        // (O jeito nativo que o GD faz sem classes customizadas)
        this->schedule(schedule_selector(ModMenuLayer::checkDrag), 0.0f);

        // --- Raiz do painel ---
        m_fields->m_menu_root = CCNode::create();
        m_fields->m_menu_root->setPosition({ win.width / 2, win.height / 2 });
        m_fields->m_menu_root->setVisible(false);
        this->addChild(m_fields->m_menu_root, 100);

        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 360.f, 350.f });
        bg->setPosition({ 0, 0 });
        m_fields->m_menu_root->addChild(bg);

        auto title = CCLabelBMFont::create("Mod Menu", "goldFont.fnt");
        title->setScale(0.85f);
        title->setPosition({ 0, 145.f });
        m_fields->m_menu_root->addChild(title);

        m_fields->m_content_node = CCNode::create();
        m_fields->m_content_node->setPosition({ 0, 0 });
        m_fields->m_menu_root->addChild(m_fields->m_content_node);

        m_fields->m_tab_menu = CCMenu::create();
        m_fields->m_tab_menu->setPosition({ 0, 0 });
        m_fields->m_menu_root->addChild(m_fields->m_tab_menu);

        const char* tabs[] = { "Player", "Level", "Misc" };
        float tab_w = 105.f;
        float start_x = -tab_w;
        
        for (int i = 0; i < 3; i++) {
            auto btnSprite = ButtonSprite::create(tabs[i], "bigFont.fnt", "GJ_button_01.png", 0.55f);
            auto tabBtn = CCMenuItemSpriteExtra::create(btnSprite, this, menu_selector(ModMenuLayer::onTab));
            tabBtn->setTag(i);
            tabBtn->setPosition({ start_x + tab_w * i, 105.f });
            m_fields->m_tab_menu->addChild(tabBtn);
        }

        auto line = CCSprite::createWithSpriteFrameName("GJ_line_001.png");
        if (line) {
            line->setScaleX(0.95f);
            line->setPosition({ 0, 75.f });
            m_fields->m_menu_root->addChild(line);
        }

        this->updateTabVisuals();
        this->refreshContent();
        return true;
    }

    // --- NOVO: LÓGICA DE ARRASTO VIA SCHEDULER ---
    void checkDrag(float dt) {
        if (!m_fields->m_float_btn) return;
        
        // Pega a posição do toque (se houver toque na tela)
        auto touch = CCDirector::sharedDirector()->getTouchDispatcher()->getTouch(0); // usa o toque 0 do Android
        if (!touch) {
            if (m_fields->m_is_dragging) {
                m_fields->m_is_dragging = false;
            }
            return;
        }

        auto loc = touch->getLocation();
        auto btnPos = m_fields->m_float_btn->getPosition();
        auto rect = m_fields->m_float_btn->boundingBox();

        // Se tocou dentro do botão (e não tá arrastando ainda), começa
        if (rect.containsPoint(loc)) {
            if (!m_fields->m_is_dragging) {
                m_fields->m_is_dragging = true;
                m_fields->m_drag_offset = loc - btnPos;
                m_fields->m_float_btn->m_dragging = true;
            } else {
                // Move o botão
                auto newPos = loc - m_fields->m_drag_offset;
                m_fields->m_float_btn->setPosition(newPos);
            }
        } else {
            if (m_fields->m_is_dragging) {
                m_fields->m_is_dragging = false;
                m_fields->m_float_btn->m_dragging = false;
            }
        }
    }

    void onToggleMenu(CCObject*) {
        // Só abre se não foi arrastado
        if (m_fields->m_is_dragging) return; 
        
        LunarState::menu_open = !LunarState::menu_open;
        m_fields->m_menu_root->setVisible(LunarState::menu_open);
        
        if (m_fields->m_float_btn) {
            m_fields->m_float_btn->setColor(LunarState::menu_open ? ccColor3B{ 88, 166, 255 } : ccColor3B{ 255, 255, 255 });
        }
    }

    void onTab(CCObject* sender) {
        m_fields->m_current_tab = static_cast<CCNode*>(sender)->getTag();
        this->updateTabVisuals();
        this->refreshContent();
    }

    void updateTabVisuals() {
        if (!m_fields->m_tab_menu) return;
        auto children = m_fields->m_tab_menu->getChildren();
        if (!children) return;
        
        for (unsigned int i = 0; i < children->count(); i++) {
            auto btn = static_cast<CCMenuItemSpriteExtra*>(children->objectAtIndex(i));
            auto spr = static_cast<ButtonSprite*>(btn->getNormalImage());
            spr->setColor((int)i == m_fields->m_current_tab ? ccColor3B{ 255, 255, 255 } : ccColor3B{ 120, 120, 120 });
        }
    }

    void refreshContent() {
        if (!m_fields->m_content_node) return;
        m_fields->m_content_node->removeAllChildren();

        float start_y = 50.f;
        float spacing = -30.f;

        if (m_fields->m_current_tab == 0) {
            this->drawSectionHeader("MOVEMENT", start_y);
            this->drawToggleItem("Noclip",      start_y + spacing,     &LunarState::noclip);
            this->drawToggleItem("Auto Jump",   start_y + spacing * 2, &LunarState::auto_jump);
            this->drawToggleItem("Jump Hack",   start_y + spacing * 3, &LunarState::jump_hack);
            this->drawToggleItem("Speed Hack",  start_y + spacing * 4, &LunarState::speed_hack);
            
            this->drawSectionHeader("GAMEPLAY", start_y + spacing * 5 - 15.f);
            this->drawToggleItem("God Mode",          start_y + spacing * 6 - 15.f, &LunarState::god_mode);
            this->drawToggleItem("Hitbox Multiplier", start_y + spacing * 7 - 15.f, &LunarState::hitbox_mult);
            this->drawToggleItem("Auto Play",         start_y + spacing * 8 - 15.f, &LunarState::auto_play);
        } 
        else if (m_fields->m_current_tab == 1) {
            this->drawSectionHeader("START POS", start_y);
            this->drawToggleItem("Auto Place",    start_y + spacing,     &LunarState::auto_place);
            this->drawToggleItem("Set Start Pos", start_y + spacing * 2, &LunarState::set_start);
        } 
        else {
            this->drawSectionHeader("SYSTEM", start_y);
            this->drawToggleItem("FPS Bypass",  start_y + spacing,     &LunarState::fps_bypass);
            this->drawToggleItem("Discord RPC", start_y + spacing * 2, &LunarState::discord_rpc);
        }
    }

    void drawSectionHeader(const char* text, float y) {
        auto lbl = CCLabelBMFont::create(text, "chatFont.fnt");
        lbl->setScale(0.55f);
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setPosition({ -160.f, y });
        m_fields->m_content_node->addChild(lbl);
    }

    void drawToggleItem(const char* text, float y, bool* state) {
        auto lbl = CCLabelBMFont::create(text, "bigFont.fnt");
        lbl->setScale(0.55f);
        lbl->setAnchorPoint({ 0.f, 0.5f });
        lbl->setPosition({ -160.f, y });
        m_fields->m_content_node->addChild(lbl);

        auto offSpr = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        auto onSpr  = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
        
        auto toggle = CCMenuItemToggler::create(offSpr, onSpr, this, menu_selector(ModMenuLayer::onToggle));
        toggle->setTag(reinterpret_cast<intptr_t>(state));
        toggle->toggle(*state);
        toggle->setScale(0.9f);
        
        auto menu = CCMenu::create();
        menu->addChild(toggle);
        menu->setPosition({ 140.f, y });
        m_fields->m_content_node->addChild(menu);
    }

    void onToggle(CCObject* sender) {
        auto toggle = static_cast<CCMenuItemToggler*>(sender);
        bool* state = reinterpret_cast<bool*>(toggle->getTag());
        if (state) {
            *state = !*state;
            toggle->toggle(*state);
        }
    }
};
