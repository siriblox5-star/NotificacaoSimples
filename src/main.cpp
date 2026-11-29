#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;

// ================= CONFIG DO OWNER =================
// Coloque aqui o accountID da conta SiriDash01 (aparece na aba Admin).
static constexpr int OWNER_ACCOUNT_ID = 0;
static constexpr char const* OWNER_NAME = "SiriDash01";

static constexpr char const* TAG_FB = "LMFB"; // feedback: jogador -> owner
static constexpr char const* TAG_RE = "LMRE"; // resposta: owner -> jogador

// ================= ESTADO + SAVE =================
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

$on_mod(Loaded) { LM::load(); }

// ================= HELPERS =================
static std::string cfgString() {
    return fmt::format(
        "noclip={} infJump={} invisible={} autoClick={} jumpPower={} speedOn={}\nspeed={:.2f} jumpMult={:.2f} cps={:.0f}",
        LM::noclip, LM::infJump, LM::invisible, LM::autoClick, LM::jumpPower, LM::speedOn,
        LM::speed, LM::jumpMult, LM::cps);
}

static int myAccountID() { return GJAccountManager::get()->m_accountID; }
static std::string myUsername() { return std::string(GJAccountManager::get()->m_username); }

static bool isOwner() {
    if (OWNER_ACCOUNT_ID > 0) return myAccountID() == OWNER_ACCOUNT_ID;
    return myUsername() == OWNER_NAME;
}

static char const* statusText(std::string const& s) {
    if (s == "accepted") return "Aceito";
    if (s == "refused") return "Recusado";
    return "Pendente";
}

// ---------- Decodificação (o GD guarda assunto/corpo codificados) ----------
static std::string b64urlDecode(std::string const& in) {
    static std::string const chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string out;
    int val = 0, bits = -8;
    for (unsigned char c : in) {
        if (c == '=') break;
        char cc = c == '+' ? '-' : (c == '/' ? '_' : (char)c);
        auto p = chars.find(cc);
        if (p == std::string::npos) return {};
        val = (val << 6) + (int)p;
        bits += 6;
        if (bits >= 0) {
            out.push_back((char)((val >> bits) & 0xFF));
            bits -= 8;
        }
    }
    return out;
}

static bool isB64Charset(std::string const& s) {
    for (unsigned char c : s) {
        if (!(std::isalnum(c) || c == '-' || c == '_' || c == '=' || c == '+' || c == '/')) return false;
    }
    return true;
}

static bool isPrintable(std::string const& s) {
    if (s.empty()) return false;
    for (unsigned char c : s) {
        if (c < 0x20 && c != '\n') return false;
        if (c == 0x7f) return false;
    }
    return true;
}

static std::string smartTitle(std::string const& raw) {
    if (raw.find('|') != std::string::npos) return raw;
    auto d = b64urlDecode(raw);
    return (!d.empty() && isPrintable(d)) ? d : raw;
}

static std::string smartBody(std::string const& raw) {
    if (raw.empty() || !isB64Charset(raw)) return raw;
    auto d = b64urlDecode(raw);
    if (d.empty()) return raw;
    static std::string const key = "14251";
    for (size_t i = 0; i < d.size(); i++) d[i] ^= key[i % key.size()];
    return isPrintable(d) ? d : raw;
}

static bool senderIsOwner(GJUserMessage* m) {
    if (OWNER_ACCOUNT_ID > 0) return m->m_accountID == OWNER_ACCOUNT_ID;
    return std::string(m->m_username) == OWNER_NAME;
}

// ---------- Envio de feedback (mensagem privada do GD) ----------
struct SendDelegate : public UploadMessageDelegate {
    void uploadMessageFinished(int) override {
        Notification::create("Enviado! Veja a resposta em Respostas", NotificationIcon::Success, 2.f)->show();
    }
    void uploadMessageFailed(int) override {
        Notification::create("Falha ao enviar (limite do GD ou conta bloqueada)", NotificationIcon::Error, 2.5f)->show();
    }
};
static SendDelegate s_sendDelegate;

static bool sendFeedback(std::string const& type, std::string const& msg) {
    using namespace std::chrono;
    static steady_clock::time_point last{};

    if (msg.empty()) {
        Notification::create("Escreva uma mensagem primeiro", NotificationIcon::Warning, 2.f)->show();
        return false;
    }
    if (OWNER_ACCOUNT_ID <= 0) {
        Notification::create("OWNER_ACCOUNT_ID não configurado no mod", NotificationIcon::Error, 2.f)->show();
        return false;
    }
    if (myAccountID() <= 0) {
        Notification::create("Faça login na conta do GD para enviar", NotificationIcon::Warning, 2.f)->show();
        return false;
    }
    if (myAccountID() == OWNER_ACCOUNT_ID) {
        Notification::create("Você é o owner, não precisa enviar", NotificationIcon::Info, 2.f)->show();
        return false;
    }
    auto now = steady_clock::now();
    if (last.time_since_epoch().count() != 0 && now - last < seconds(60)) {
        Notification::create("Aguarde 60s para enviar de novo", NotificationIcon::Warning, 2.f)->show();
        return false;
    }
    last = now;

    auto glm = GameLevelManager::get();
    glm->m_uploadMessageDelegate = &s_sendDelegate;
    glm->uploadUserMessage(OWNER_ACCOUNT_ID, fmt::format("{}|{}", TAG_FB, type), msg);
    return true;
}

// ================= POPUP: CAIXA DE FEEDBACKS =================
// admin = true  -> owner vê feedbacks (LMFB), aceita/recusa e responde
// admin = false -> jogador vê as respostas (LMRE) enviadas pelo owner
class InboxPopup : public Popup, public MessageListDelegate, public DownloadMessageDelegate, public UploadMessageDelegate {
protected:
    bool m_admin = false;
    std::string m_tag;
    std::vector<Ref<GJUserMessage>> m_msgs;
    std::map<int, std::string> m_bodies;
    std::set<int> m_requested;
    int m_idx = 0;
    int m_page = 0;
    bool m_hasMore = false;
    bool m_loading = false;
    bool m_pendingAccept = false;
    int m_pendingID = 0;
    CCLabelBMFont* m_head = nullptr;
    CCLabelBMFont* m_body = nullptr;
    CCLabelBMFont* m_status = nullptr;
    TextInput* m_input = nullptr;

    CCLabelBMFont* makeText(char const* font, float scale, float wrap, float x, float y) {
        auto l = CCLabelBMFont::create("", font);
        l->setScale(scale);
        if (wrap > 0.f) {
            l->setWidth(wrap / scale);
            l->setAlignment(kCCTextAlignmentCenter);
        }
        l->setPosition({x, y});
        m_mainLayer->addChild(l, 2);
        return l;
    }

    bool init(bool admin) {
        if (!Popup::init(360.f, 240.f)) return false;
        m_admin = admin;
        m_tag = admin ? TAG_FB : TAG_RE;
        this->setTitle(admin ? "View Feedback" : "Minhas respostas");

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_mainLayer->addChild(menu, 3);

        m_head = makeText("bigFont.fnt", 0.4f, 0.f, 180.f, 195.f);
        m_body = makeText("chatFont.fnt", 0.6f, 270.f, 180.f, 150.f);
        m_status = makeText("bigFont.fnt", 0.4f, 0.f, 180.f, 108.f);

        auto addArrow = [&](bool right, float x) {
            auto spr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
            spr->setFlipX(right);
            auto b = CCMenuItemExt::createSpriteExtra(spr, [this, right](auto) { this->go(right ? 1 : -1); });
            b->setPosition({x, 140.f});
            menu->addChild(b);
        };
        addArrow(false, 22.f);
        addArrow(true, 338.f);

        if (admin) {
            m_input = TextInput::create(300.f, "Mensagem para o usuário...", "chatFont.fnt");
            m_input->setMaxCharCount(200);
            m_input->setPosition({180.f, 74.f});
            m_mainLayer->addChild(m_input, 2);

            auto ok = ButtonSprite::create("Aceitar", 80, true, "bigFont.fnt", "GJ_button_01.png", 24.f, 0.5f);
            auto okBtn = CCMenuItemExt::createSpriteExtra(ok, [this](auto) { this->decide(true); });
            okBtn->setPosition({110.f, 32.f});
            menu->addChild(okBtn);

            auto no = ButtonSprite::create("Recusar", 80, true, "bigFont.fnt", "GJ_button_06.png", 24.f, 0.5f);
            auto noBtn = CCMenuItemExt::createSpriteExtra(no, [this](auto) { this->decide(false); });
            noBtn->setPosition({250.f, 32.f});
            menu->addChild(noBtn);
        }

        this->loadPage();
        this->refresh();
        return true;
    }

    ~InboxPopup() {
        auto glm = GameLevelManager::get();
        if (glm->m_messageListDelegate == static_cast<MessageListDelegate*>(this)) glm->m_messageListDelegate = nullptr;
        if (glm->m_downloadMessageDelegate == static_cast<DownloadMessageDelegate*>(this)) glm->m_downloadMessageDelegate = nullptr;
        if (glm->m_uploadMessageDelegate == static_cast<UploadMessageDelegate*>(this)) glm->m_uploadMessageDelegate = nullptr;
    }

    std::string decidedStatus(int id) {
        auto acc = Mod::get()->getSavedValue<std::vector<int>>("lm_accepted", std::vector<int>{});
        auto ref = Mod::get()->getSavedValue<std::vector<int>>("lm_refused", std::vector<int>{});
        if (std::find(acc.begin(), acc.end(), id) != acc.end()) return "accepted";
        if (std::find(ref.begin(), ref.end(), id) != ref.end()) return "refused";
        return "pending";
    }

    void loadPage() {
        m_loading = true;
        auto glm = GameLevelManager::get();
        glm->m_messageListDelegate = this;
        glm->getUserMessages(false, m_page, 0);
    }

    void go(int d) {
        if (m_msgs.empty()) return;
        int ni = m_idx + d;
        if (ni < 0) return;
        if (ni >= (int)m_msgs.size()) {
            if (m_hasMore && !m_loading) {
                m_page++;
                this->loadPage();
            }
            return;
        }
        m_idx = ni;
        if (m_input) m_input->setString("");
        this->refresh();
    }

    void refresh() {
        if (m_msgs.empty()) {
            m_head->setString(m_loading ? "Carregando..." : (m_admin ? "Nenhum feedback" : "Nenhuma resposta"));
            m_body->setString("");
            m_status->setString("");
            return;
        }

        auto msg = m_msgs[m_idx];
        std::string title = smartTitle(std::string(msg->m_title));
        std::string tail = title.size() > 5 ? title.substr(5) : "";

        if (m_admin) {
            m_head->setString(fmt::format("{}/{} - {} - {}", m_idx + 1, m_msgs.size(),
                std::string(msg->m_username), tail).c_str());
            m_status->setString(fmt::format("Status: {}", statusText(decidedStatus(msg->m_messageID))).c_str());
        } else {
            m_head->setString(fmt::format("{}/{} - Admin", m_idx + 1, m_msgs.size()).c_str());
            m_status->setString(fmt::format("Status: {}", statusText(tail)).c_str());
        }

        int id = msg->m_messageID;
        auto it = m_bodies.find(id);
        if (it != m_bodies.end()) {
            m_body->setString(it->second.c_str());
        } else {
            m_body->setString("Carregando...");
            if (!m_requested.contains(id)) {
                m_requested.insert(id);
                auto glm = GameLevelManager::get();
                glm->m_downloadMessageDelegate = this;
                glm->downloadUserMessage(id, false);
            }
        }
    }

    void decide(bool accept) {
        if (m_msgs.empty()) return;
        std::string reply = m_input->getString();
        if (reply.empty()) {
            Notification::create("Escreva uma mensagem para o usuário", NotificationIcon::Warning, 2.f)->show();
            return;
        }
        auto msg = m_msgs[m_idx];
        m_pendingAccept = accept;
        m_pendingID = msg->m_messageID;

        auto glm = GameLevelManager::get();
        glm->m_uploadMessageDelegate = this;
        glm->uploadUserMessage(
            msg->m_accountID,
            fmt::format("{}|{}", TAG_RE, accept ? "accepted" : "refused"),
            reply);
    }

public:
    // ---------- Delegates do GD ----------
    void loadMessagesFinished(CCArray* arr, char const*) override {
        m_loading = false;
        int count = arr ? (int)arr->count() : 0;
        m_hasMore = count >= 10;

        for (int i = 0; i < count; i++) {
            auto msg = static_cast<GJUserMessage*>(arr->objectAtIndex(i));
            if (!msg) continue;
            std::string title = smartTitle(std::string(msg->m_title));
            if (!title.starts_with(m_tag)) continue;
            if (!m_admin && !senderIsOwner(msg)) continue; // só vale resposta vinda do owner
            bool dup = false;
            for (auto& e : m_msgs) if (e->m_messageID == msg->m_messageID) { dup = true; break; }
            if (!dup) m_msgs.push_back(msg);
        }
        if (m_page == 0) m_idx = 0;
        this->refresh();
    }

    void loadMessagesFailed(char const*, GJErrorCode) override {
        m_loading = false;
        m_head->setString("Falha ao carregar");
    }

    void downloadMessageFinished(GJUserMessage* msg) override {
        if (!msg) return;
        m_bodies[msg->m_messageID] = smartBody(std::string(msg->m_content));
        if (!m_msgs.empty() && m_msgs[m_idx]->m_messageID == msg->m_messageID) this->refresh();
    }

    void downloadMessageFailed(int id) override {
        m_requested.erase(id);
        if (!m_msgs.empty() && m_msgs[m_idx]->m_messageID == id) m_body->setString("Falha ao carregar");
    }

    void uploadMessageFinished(int) override {
        auto key = m_pendingAccept ? "lm_accepted" : "lm_refused";
        auto v = Mod::get()->getSavedValue<std::vector<int>>(key, std::vector<int>{});
        v.push_back(m_pendingID);
        Mod::get()->setSavedValue(key, v);
        Notification::create(m_pendingAccept ? "Aceito e resposta enviada!" : "Recusado e resposta enviada!",
            NotificationIcon::Success, 2.f)->show();
        if (m_input) m_input->setString("");
        this->refresh();
    }

    void uploadMessageFailed(int) override {
        Notification::create("Falha ao enviar a resposta", NotificationIcon::Error, 2.f)->show();
    }

    static InboxPopup* create(bool admin) {
        auto ret = new InboxPopup();
        if (ret->init(admin)) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
};

// ================= POPUP: MENU PRINCIPAL =================
class LunarPopup : public Popup {
protected:
    static constexpr float CX = 265.f; // centro da área de conteúdo

    std::vector<CCNode*> m_tabs;
    std::vector<ButtonSprite*> m_tabBtns;
    CCLabelBMFont* m_speedLabel = nullptr;
    CCLabelBMFont* m_jumpLabel = nullptr;
    CCLabelBMFont* m_cfgLabel = nullptr;

    bool init() {
        if (!Popup::init(440.f, 260.f)) return false;
        this->setTitle("Lunar Menu");

        float h = 260.f;
        bool owner = isOwner();
        int count = owner ? 5 : 4;

        // ---------- Abas (esquerda) ----------
        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({0, 0});
        m_mainLayer->addChild(tabMenu, 5);

        char const* names[] = {"Player", "Visual", "Feedback", "Config", "Admin"};
        for (int i = 0; i < count; i++) {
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
        if (owner) this->buildAdmin(m_tabs[4]);
        this->showTab(0);
        return true;
    }

    void showTab(int idx) {
        for (int i = 0; i < (int)m_tabs.size(); i++) {
            m_tabs[i]->setVisible(i == idx);
            m_tabBtns[i]->updateBGImage(i == idx ? "GJ_button_01.png" : "GJ_button_04.png");
        }
        if (idx == 3 && m_cfgLabel) m_cfgLabel->setString(cfgString().c_str());
    }

    // ---------- Componentes ----------
    CCMenu* newMenu(CCNode* parent, int z = 1) {
        auto m = CCMenu::create();
        m->setPosition({0, 0});
        parent->addChild(m, z);
        return m;
    }

    CCLabelBMFont* addLabel(CCNode* tab, char const* text, float x, float y, bool left, float scale = 0.5f) {
        auto lbl = CCLabelBMFont::create(text, "bigFont.fnt");
        lbl->setScale(scale);
        if (left) lbl->setAnchorPoint({0, 0.5f});
        lbl->setPosition({x, y});
        tab->addChild(lbl);
        return lbl;
    }

    // Toggle
    void addToggle(CCNode* tab, CCMenu* menu, char const* name, bool* value, float y) {
        this->addLabel(tab, name, 120.f, y, true, 0.42f);
        auto t = CCMenuItemExt::createTogglerWithStandardSprites(0.5f, [value](CCMenuItemToggler* t) {
            *value = !t->isToggled();
            LM::save();
        });
        t->toggle(*value);
        t->setPosition({395.f, y});
        menu->addChild(t);
    }

    // Slide em linha (fica embaixo do toggle)
    CCLabelBMFont* addSliderRow(CCNode* tab, SEL_MenuHandler cb, float norm, float y) {
        auto lbl = this->addLabel(tab, "", 135.f, y, true, 0.35f);
        auto sl = Slider::create(this, cb, 0.5f);
        sl->setValue(norm);
        sl->setPosition({335.f, y});
        tab->addChild(sl);
        return lbl;
    }

    void refreshSliderLabels() {
        m_jumpLabel->setString(fmt::format("Power: {:.2f}x", LM::jumpMult).c_str());
        m_speedLabel->setString(fmt::format("Speed: {:.2f}x", LM::speed).c_str());
    }

    void onJump(CCObject* s) {
        LM::jumpMult = 0.5f + static_cast<SliderThumb*>(s)->getValue() * 2.5f;
        this->refreshSliderLabels();
        LM::save();
    }

    void onSpeed(CCObject* s) {
        LM::speed = 0.1f + static_cast<SliderThumb*>(s)->getValue() * 2.9f;
        this->refreshSliderLabels();
        LM::save();
    }

    // Textbox: CPS
    void addCpsInput(CCNode* tab, float y) {
        this->addLabel(tab, "Auto Click CPS", 120.f, y, true, 0.45f);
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

    // Parágrafo (centralizado, quebra linha sozinho)
    CCLabelBMFont* addParagraph(CCNode* tab, std::string const& text, float y, float scale = 0.8f) {
        auto l = CCLabelBMFont::create(text.c_str(), "chatFont.fnt");
        l->setScale(scale);
        l->setWidth(290.f / scale);
        l->setAlignment(kCCTextAlignmentCenter);
        l->setPosition({CX, y});
        tab->addChild(l);
        return l;
    }

    // Code (ver) + copiar
    CCLabelBMFont* addCode(CCNode* tab, CCMenu* menu, std::function<std::string()> getText, float y) {
        auto bg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
        bg->setContentSize({300, 62});
        bg->setColor({0, 0, 0});
        bg->setOpacity(160);
        bg->setPosition({CX, y});
        tab->addChild(bg);

        auto l = CCLabelBMFont::create(getText().c_str(), "chatFont.fnt");
        l->setScale(0.6f);
        l->setWidth(280.f / 0.6f);
        l->setAlignment(kCCTextAlignmentCenter);
        l->setPosition({CX, y});
        tab->addChild(l);

        auto spr = ButtonSprite::create("Copiar", 70, true, "bigFont.fnt", "GJ_button_01.png", 24.f, 0.5f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [getText](auto) {
            geode::utils::clipboard::write(getText());
            Notification::create("Copiado!", NotificationIcon::Success, 1.f)->show();
        });
        btn->setPosition({CX, y - 50});
        menu->addChild(btn);
        return l;
    }

    // ---------- Abas ----------
    void buildPlayer(CCNode* tab) {
        auto m = newMenu(tab);
        this->addToggle(tab, m, "Noclip", &LM::noclip, 205);
        this->addToggle(tab, m, "Infinite Jump", &LM::infJump, 181);
        this->addToggle(tab, m, "Invisible (Fake)", &LM::invisible, 157);
        this->addToggle(tab, m, "Auto Click", &LM::autoClick, 133);

        // Jump Power: toggle + slide embaixo
        this->addToggle(tab, m, "Jump Power", &LM::jumpPower, 109);
        m_jumpLabel = this->addSliderRow(tab, menu_selector(LunarPopup::onJump), (LM::jumpMult - 0.5f) / 2.5f, 87);

        // Speed: toggle + slide embaixo
        this->addToggle(tab, m, "Speed", &LM::speedOn, 63);
        m_speedLabel = this->addSliderRow(tab, menu_selector(LunarPopup::onSpeed), (LM::speed - 0.1f) / 2.9f, 41);

        this->refreshSliderLabels();
    }

    void buildVisual(CCNode* tab) {
        auto m = newMenu(tab);
        this->addToggle(tab, m, "Show Hitbox", &LM::hitbox, 205);
        this->addParagraph(tab, "Mostra as hitboxes de jogador e objetos durante a gameplay. Útil para estudar fases e achar onde você morre.", 150);
    }

    void buildFeedback(CCNode* tab) {
        auto m = newMenu(tab, 2);
        this->addParagraph(tab, "Descreva o que está acontecendo: bug, erro, crash ou qualquer coisa. Vai como mensagem privada do GD para o admin, que responde aqui em Respostas.", 205, 0.55f);

        static char const* types[] = {"Bug", "Erro", "Crash", "Outro"};
        auto type = std::make_shared<int>(0);

        this->addLabel(tab, "Tipo:", 120.f, 165.f, true, 0.45f);
        this->addDropdown(tab, 345.f, 165.f, {"Bug", "Erro", "Crash", "Outro"}, [type](int i) {
            *type = i;
        });

        auto input = TextInput::create(290.f, "Escreva aqui...", "chatFont.fnt");
        input->setMaxCharCount(200);
        input->setPosition({CX, 105.f});
        tab->addChild(input);

        auto sendSpr = ButtonSprite::create("Enviar", 80, true, "bigFont.fnt", "GJ_button_01.png", 24.f, 0.5f);
        auto sendBtn = CCMenuItemExt::createSpriteExtra(sendSpr, [input, type](auto) {
            if (sendFeedback(types[*type], input->getString())) input->setString("");
        });
        sendBtn->setPosition({CX - 60.f, 55.f});
        m->addChild(sendBtn);

        auto repSpr = ButtonSprite::create("Respostas", 100, true, "bigFont.fnt", "GJ_button_04.png", 24.f, 0.5f);
        auto repBtn = CCMenuItemExt::createSpriteExtra(repSpr, [](auto) {
            if (myAccountID() <= 0) {
                Notification::create("Faça login na conta do GD", NotificationIcon::Warning, 2.f)->show();
                return;
            }
            InboxPopup::create(false)->show();
        });
        repBtn->setPosition({CX + 65.f, 55.f});
        m->addChild(repBtn);
    }

    void buildConfig(CCNode* tab) {
        auto m = newMenu(tab, 2);
        this->addCpsInput(tab, 195);
        this->addParagraph(tab, "Configuração atual (ver e copiar):", 155, 0.7f);
        m_cfgLabel = this->addCode(tab, m, [] { return cfgString(); }, 105);
    }

    void buildAdmin(CCNode* tab) {
        auto m = newMenu(tab, 2);
        this->addParagraph(tab,
            OWNER_ACCOUNT_ID > 0
                ? "Painel do owner. Aqui você vê os feedbacks que chegaram na sua caixa de mensagens do GD, aceita ou recusa e responde ao usuário."
                : "Coloque o accountID abaixo em OWNER_ACCOUNT_ID no main.cpp e recompile para ligar o sistema de feedback.",
            190, 0.6f);
        this->addLabel(tab, fmt::format("Seu accountID: {}", myAccountID()).c_str(), CX, 135.f, false, 0.5f);

        auto spr = ButtonSprite::create("View Feedback", 150, true, "bigFont.fnt", "GJ_button_01.png", 26.f, 0.55f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [](auto) {
            if (OWNER_ACCOUNT_ID <= 0) {
                Notification::create("Configure OWNER_ACCOUNT_ID primeiro", NotificationIcon::Warning, 2.f)->show();
                return;
            }
            InboxPopup::create(true)->show();
        });
        btn->setPosition({CX, 85.f});
        m->addChild(btn);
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
        CCScheduler::update((LM::speedOn && inGame && !paused) ? dt * LM::speed : dt);
    }
};
