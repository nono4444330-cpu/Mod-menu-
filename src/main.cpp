#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameStatsManager.hpp>

#if __has_include(<Geode/ui/OverlayManager.hpp>)
#include <Geode/ui/OverlayManager.hpp>
#define MF_HAS_OVERLAY 1
#endif

using namespace geode::prelude;

// ---------------------------------------------------------------------------
//  Estado de los hacks (cacheado en memoria para no leer el JSON cada frame)
// ---------------------------------------------------------------------------
namespace State {
    inline bool noclip    = false;
    inline bool speedhack = false;
    inline bool hitbox    = false;
    inline bool jump      = false;
    inline bool copyLevel = false;
    inline bool icons     = false;
    inline float speed    = 1.0f;

    inline void load() {
        auto mod = Mod::get();
        noclip    = mod->getSavedValue<bool>("noclip", false);
        speedhack = mod->getSavedValue<bool>("speedhack", false);
        hitbox    = mod->getSavedValue<bool>("hitbox", false);
        jump      = mod->getSavedValue<bool>("jump", false);
        copyLevel = mod->getSavedValue<bool>("copylevel", false);
        icons     = mod->getSavedValue<bool>("icons", false);
        speed     = mod->getSavedValue<float>("speed", 1.0f);
    }

    inline void applySpeed() {
        float scale = speedhack ? speed : 1.0f;
        CCDirector::get()->getScheduler()->setTimeScale(scale);
    }
}

$on_mod(Loaded) {
    State::load();
}

// ---------------------------------------------------------------------------
//  Botón flotante + panel de opciones
// ---------------------------------------------------------------------------
class FloatingMenu : public CCLayer {
protected:
    static constexpr float BTN_RADIUS = 22.f;
    static constexpr float PANEL_W    = 240.f;
    static constexpr float ROW_H      = 30.f;

    CCNode*         m_panel      = nullptr;
    CCLabelBMFont*  m_speedLabel = nullptr;
    CCPoint         m_touchStart = {0, 0};
    CCPoint         m_nodeStart  = {0, 0};
    bool            m_touching   = false;
    bool            m_dragging   = false;
    bool            m_open       = false;

    struct Entry { char const* label; char const* key; };
    static constexpr Entry ENTRIES[6] = {
        {"Noclip",             "noclip"},
        {"Speedhack",          "speedhack"},
        {"Hitbox",             "hitbox"},
        {"SaltaHack",          "jump"},
        {"CopyLevel",          "copylevel"},
        {"Icons Unlocked All", "icons"},
    };

    static bool getFlag(int idx) {
        switch (idx) {
            case 0: return State::noclip;
            case 1: return State::speedhack;
            case 2: return State::hitbox;
            case 3: return State::jump;
            case 4: return State::copyLevel;
            case 5: return State::icons;
        }
        return false;
    }

    static void setFlag(int idx, bool on) {
        switch (idx) {
            case 0: State::noclip    = on; break;
            case 1: State::speedhack = on; State::applySpeed(); break;
            case 2: State::hitbox    = on; break;
            case 3: State::jump      = on; break;
            case 4: State::copyLevel = on; break;
            case 5: State::icons     = on; break;
        }
        Mod::get()->setSavedValue<bool>(ENTRIES[idx].key, on);
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        this->setTouchEnabled(true);

        auto winSize = CCDirector::get()->getWinSize();

        // Botón circular
        auto label = CCLabelBMFont::create("M", "bigFont.fnt");
        label->setScale(0.8f);
        auto btnSprite = CircleButtonSprite::create(label, CircleBaseColor::Green, CircleBaseSize::Medium);
        btnSprite->setScale(0.7f);
        this->addChild(btnSprite, 1);

        // Panel
        this->buildPanel();

        // Posición guardada (o por defecto, borde derecho)
        float x = Mod::get()->getSavedValue<float>("pos-x", winSize.width - 40.f);
        float y = Mod::get()->getSavedValue<float>("pos-y", winSize.height / 2.f);
        this->setPosition(this->clampToScreen({x, y}));

        return true;
    }

    void buildPanel() {
        float h = ROW_H * 8 + 16.f;

        m_panel = CCNode::create();
        m_panel->setContentSize({PANEL_W, h});
        m_panel->setVisible(false);
        this->addChild(m_panel, 0);

        auto bg = CCScale9Sprite::create("GJ_square01.png", {0, 0, 80, 80});
        bg->setContentSize({PANEL_W, h});
        bg->setPosition({PANEL_W / 2.f, h / 2.f});
        bg->setOpacity(235);
        m_panel->addChild(bg);

        auto title = CCLabelBMFont::create("Menu", "goldFont.fnt");
        title->setScale(0.7f);
        title->setPosition({PANEL_W / 2.f, h - ROW_H * 0.6f});
        m_panel->addChild(title);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_panel->addChild(menu);

        for (int i = 0; i < 6; i++) {
            float y = h - ROW_H * (i + 1.6f);

            auto name = CCLabelBMFont::create(ENTRIES[i].label, "bigFont.fnt");
            name->setScale(0.45f);
            name->setAnchorPoint({0.f, 0.5f});
            name->setPosition({16.f, y});
            m_panel->addChild(name);

            auto toggler = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(FloatingMenu::onToggle), 0.6f
            );
            toggler->setTag(i);
            toggler->toggle(getFlag(i));
            toggler->setPosition({PANEL_W - 28.f, y});
            menu->addChild(toggler);
        }

        // Fila de velocidad: [-]  Velocidad: 1.00x  [+]
        float sy = h - ROW_H * 7.6f;

        auto minusSpr = ButtonSprite::create("-", 20, true, "bigFont.fnt", "GJ_button_01.png", 25.f, 0.6f);
        auto minusBtn = CCMenuItemSpriteExtra::create(minusSpr, this, menu_selector(FloatingMenu::onSpeedDown));
        minusBtn->setPosition({30.f, sy});
        menu->addChild(minusBtn);

        auto plusSpr = ButtonSprite::create("+", 20, true, "bigFont.fnt", "GJ_button_01.png", 25.f, 0.6f);
        auto plusBtn = CCMenuItemSpriteExtra::create(plusSpr, this, menu_selector(FloatingMenu::onSpeedUp));
        plusBtn->setPosition({PANEL_W - 30.f, sy});
        menu->addChild(plusBtn);

        m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_speedLabel->setScale(0.45f);
        m_speedLabel->setPosition({PANEL_W / 2.f, sy});
        m_panel->addChild(m_speedLabel);
        this->updateSpeedLabel();
    }

    void updateSpeedLabel() {
        if (m_speedLabel) {
            m_speedLabel->setString(fmt::format("Velocidad: {:.2f}x", State::speed).c_str());
        }
    }

    void onToggle(CCObject* sender) {
        auto toggler = static_cast<CCMenuItemToggler*>(sender);
        // El callback se llama antes de que el toggler cambie de estado
        bool on = !toggler->isToggled();
        setFlag(toggler->getTag(), on);
    }

    void changeSpeed(float delta) {
        float s = std::round((State::speed + delta) * 100.f) / 100.f;
        State::speed = std::clamp(s, 0.1f, 10.f);
        Mod::get()->setSavedValue<float>("speed", State::speed);
        State::applySpeed();
        this->updateSpeedLabel();
    }

    void onSpeedDown(CCObject*) { this->changeSpeed(State::speed > 1.f ? -0.25f : -0.1f); }
    void onSpeedUp(CCObject*)   { this->changeSpeed(State::speed >= 1.f ? 0.25f : 0.1f); }

    CCPoint clampToScreen(CCPoint p) {
        auto win = CCDirector::get()->getWinSize();
        p.x = std::clamp(p.x, BTN_RADIUS, win.width - BTN_RADIUS);
        p.y = std::clamp(p.y, BTN_RADIUS, win.height - BTN_RADIUS);
        return p;
    }

    // Coloca el panel al lado del botón, dentro de la pantalla
    void placePanel() {
        auto win = CCDirector::get()->getWinSize();
        auto pos = this->getPosition();
        auto size = m_panel->getContentSize();

        bool right = pos.x + BTN_RADIUS + 6.f + size.width <= win.width;
        bool down  = pos.y + BTN_RADIUS - size.height >= 0.f;

        m_panel->setAnchorPoint({right ? 0.f : 1.f, down ? 1.f : 0.f});
        m_panel->setPosition({
            right ? BTN_RADIUS + 6.f : -(BTN_RADIUS + 6.f),
            down  ? BTN_RADIUS       : -BTN_RADIUS
        });
    }

    void setOpen(bool open) {
        m_open = open;
        if (open) this->placePanel();
        m_panel->setVisible(open);
    }

    // --- Toques: tocar = abrir/cerrar, arrastrar = mover ---
    void registerWithTouchDispatcher() override {
        CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -600, true);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (!this->isVisible()) return false;
        auto local = this->convertToNodeSpace(touch->getLocation());
        if (local.x * local.x + local.y * local.y > BTN_RADIUS * BTN_RADIUS) return false;

        m_touching   = true;
        m_dragging   = false;
        m_touchStart = touch->getLocation();
        m_nodeStart  = this->getPosition();
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_touching) return;
        auto delta = touch->getLocation() - m_touchStart;
        if (!m_dragging && delta.x * delta.x + delta.y * delta.y > 64.f) {
            m_dragging = true;
        }
        if (m_dragging) {
            this->setPosition(this->clampToScreen(m_nodeStart + delta));
            if (m_open) this->placePanel();
        }
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        if (!m_touching) return;
        m_touching = false;
        if (m_dragging) {
            auto pos = this->getPosition();
            Mod::get()->setSavedValue<float>("pos-x", pos.x);
            Mod::get()->setSavedValue<float>("pos-y", pos.y);
        } else {
            this->setOpen(!m_open);
        }
        m_dragging = false;
    }

    void ccTouchCancelled(CCTouch*, CCEvent*) override {
        m_touching = false;
        m_dragging = false;
    }

public:
    static FloatingMenu* create() {
        auto ret = new FloatingMenu();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// Crear el botón flotante una sola vez y mantenerlo entre escenas
class $modify(FloatMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        static FloatingMenu* menu = nullptr;
        if (!menu) {
            menu = FloatingMenu::create();
            if (menu) {
#ifdef MF_HAS_OVERLAY
                OverlayManager::get()->addChild(menu, 10000);
#else
                if (auto notif = CCDirector::get()->getNotificationNode()) {
                    notif->addChild(menu, 10000);
                }
#endif
            }
        }
        State::applySpeed();
        return true;
    }
};

// ---------------------------------------------------------------------------
//  Noclip + Hitbox
// ---------------------------------------------------------------------------
class $modify(HackPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (State::noclip && object != m_anticheatSpike) return;
        PlayLayer::destroyPlayer(player, object);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        static bool wasOn = false;
        if (State::hitbox) {
            m_isDebugDrawEnabled = true;
            this->updateDebugDraw();
            wasOn = true;
        } else if (wasOn) {
            m_isDebugDrawEnabled = false;
            if (m_debugDrawNode) m_debugDrawNode->clear();
            wasOn = false;
        }
    }
};

// ---------------------------------------------------------------------------
//  SaltaHack (salto infinito: siempre "en el suelo" al pulsar)
// ---------------------------------------------------------------------------
class $modify(HackPlayerObject, PlayerObject) {
    bool pushButton(PlayerButton btn) {
        if (State::jump) m_isOnGround = true;
        return PlayerObject::pushButton(btn);
    }
};

// ---------------------------------------------------------------------------
//  CopyLevel (muestra el botón de clonar en cualquier nivel)
// ---------------------------------------------------------------------------
class $modify(HackLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        if (State::copyLevel && m_cloneBtn) m_cloneBtn->setVisible(true);
        return true;
    }

    void levelDownloadFinished(GJGameLevel* level) {
        LevelInfoLayer::levelDownloadFinished(level);
        if (State::copyLevel && m_cloneBtn) m_cloneBtn->setVisible(true);
    }
};

// ---------------------------------------------------------------------------
//  Icons Unlocked All
// ---------------------------------------------------------------------------
class $modify(HackGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (State::icons) return true;
        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        if (State::icons) return true;
        return GameManager::isColorUnlocked(id, type);
    }
};

class $modify(HackGameStatsManager, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int id) {
        if (State::icons) return true;
        return GameStatsManager::isItemUnlocked(type, id);
    }
};
