#include "Hud.hpp"

#include "../core/Modules.hpp"
#include "../core/Settings.hpp"
#include "../core/State.hpp"
#include "../hacks/Hacks.hpp"
#include "../ui/Overlay.hpp"
#include "../ui/Widgets.hpp"

#include <algorithm>
#include <ctime>

using namespace geode::prelude;
using namespace iri;

namespace {
    constexpr int LABEL_COUNT = 7;

    OptBool* labelOption(int i) {
        switch (i) {
            case 0: return &opt::labelFps;
            case 1: return &opt::labelCps;
            case 2: return &opt::labelNoclip;
            case 3: return &opt::labelPercent;
            case 4: return &opt::labelClock;
            case 5: return &opt::labelLevelInfo;
            default: return &opt::labelStatus;
        }
    }

    struct Pill {
        CCNodeRGBA* node = nullptr;
        ui::GlassRect* bg = nullptr;
        geode::Label* label = nullptr;
        ui::VecNode* dot = nullptr;
        std::string text;
        bool active = false;
    };

    class HudLayer : public CCLayer {
    public:
        static HudLayer* create() {
            auto ret = new HudLayer();
            if (ret->init()) {
                ret->autorelease();
                return ret;
            }
            delete ret;
            return nullptr;
        }

        bool init() override {
            if (!CCLayer::init()) return false;
            this->setID("iridium-hud"_spr);
            auto win = CCDirector::sharedDirector()->getWinSize();
            this->setContentSize(win);
            for (int i = 0; i < LABEL_COUNT; i++) m_pills[i] = this->makePill(i == 6);
            const char* names[4] = {"Noclip", "Speed", "Step", "Checkpoint"};
            for (int i = 0; i < 4; i++) {
                m_quick[i] = this->makePill(false);
                this->setPillText(m_quick[i], names[i]);
            }
            m_done = this->makePill(false);
            this->setPillText(m_done, "Done - drag labels to move them");
            this->setTouchEnabled(true);
            return true;
        }

        void registerWithTouchDispatcher() override {
            CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -9990, true);
        }

        Pill makePill(bool withDot) {
            Pill p;
            p.node = CCNodeRGBA::create();
            p.node->setCascadeOpacityEnabled(true);
            p.node->setAnchorPoint({0.5f, 0.5f});
            p.node->ignoreAnchorPointForPosition(false);
            p.bg = ui::GlassRect::create({40, 16}, ui::windowStyle());
            p.bg->setAnchorPoint({0, 0});
            p.node->addChild(p.bg);
            p.label = ui::makeLabel("", 0.42f, ui::rgba(0xFFFFFF));
            p.label->setAnchorPoint({0, 0.5f});
            p.node->addChild(p.label, 1);
            if (withDot) {
                p.dot = ui::VecNode::create([](ui::Batch& b, CCSize const& sz) {
                    auto c = ui::statusColor(static_cast<int>(currentStatus()));
                    b.circle(CCPoint(sz.width / 2, sz.height / 2), 4.f, ui::withAlpha(c, 0.25f));
                    b.circle(CCPoint(sz.width / 2, sz.height / 2), 2.4f, c);
                });
                p.dot->setContentSize({10, 10});
                p.node->addChild(p.dot, 1);
            }
            p.node->setVisible(false);
            this->addChild(p.node);
            return p;
        }

        void setPillText(Pill& p, std::string const& text, bool highlight = false) {
            bool changed = text != p.text || highlight != p.active;
            p.text = text;
            p.active = highlight;
            if (!changed) return;
            p.label->setText(text);
            float pad = p.dot ? 18.f : 7.f;
            auto ls = p.label->getScaledContentSize();
            CCSize size(ls.width + pad + 7.f, 16.f);
            p.node->setContentSize(size);
            p.bg->setContentSize(size);
            auto style = ui::windowStyle();
            style.radius = size.height / 2;
            style.shadowSpread = 4.f;
            style.borderWidth = opt::hudBorder.get() ? 1.f : 0.f;
            if (highlight) {
                style.top = ui::withAlpha(ui::theme().accent, 0.85f);
                style.bottom = ui::withAlpha(ui::theme().accent, 0.7f);
            }
            p.bg->setStyle(style);
            p.label->setPosition({pad, size.height / 2 + 0.5f});
            if (p.dot) p.dot->setPosition({10.f, size.height / 2});
        }

        static bool hit(Pill const& p, CCPoint world) {
            if (!p.node->isVisible()) return false;
            auto local = p.node->convertToNodeSpace(world);
            auto sz = p.node->getContentSize();
            return local.x >= -4 && local.y >= -4 && local.x <= sz.width + 4 && local.y <= sz.height + 4;
        }

        bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
            auto pt = touch->getLocation();
            m_dragIndex = -1;
            if (state::hudEditMode) {
                if (hit(m_done, pt)) {
                    hud::setEditMode(false);
                    return true;
                }
                for (int i = 0; i < LABEL_COUNT; i++) {
                    if (hit(m_pills[i], pt)) {
                        m_dragIndex = i;
                        m_dragOffset = m_pills[i].node->getPosition() - pt;
                        return true;
                    }
                }
                return true;  // swallow everything while editing
            }
            for (int i = 0; i < 4; i++) {
                if (hit(m_quick[i], pt)) {
                    this->onQuickAction(i);
                    return true;
                }
            }
            return false;
        }

        void ccTouchMoved(CCTouch* touch, CCEvent*) override {
            if (m_dragIndex < 0) return;
            auto win = CCDirector::sharedDirector()->getWinSize();
            auto pos = touch->getLocation() + m_dragOffset;
            pos.x = std::clamp(pos.x, 0.f, win.width);
            pos.y = std::clamp(pos.y, 0.f, win.height);
            m_pills[m_dragIndex].node->setPosition(pos);
        }

        void ccTouchEnded(CCTouch*, CCEvent*) override {
            if (m_dragIndex < 0) return;
            auto win = CCDirector::sharedDirector()->getWinSize();
            auto pos = m_pills[m_dragIndex].node->getPosition();
            opt::hudPos[m_dragIndex][0].set(pos.x / win.width);
            opt::hudPos[m_dragIndex][1].set(pos.y / win.height);
            m_dragIndex = -1;
        }

        void onQuickAction(int i) {
            switch (i) {
                case 0:
                    opt::noclip.set(!opt::noclip.get());
                    ui::toast(fmt::format("Noclip {}", opt::noclip.get() ? "on" : "off"), opt::noclip.get() ? 2 : 0);
                    break;
                case 1:
                    opt::speedhack.set(!opt::speedhack.get());
                    ui::toast(fmt::format("Speedhack {} ({:.2f}x)", opt::speedhack.get() ? "on" : "off", opt::speedValue.get()), opt::speedhack.get() ? 2 : 0);
                    break;
                case 2:
                    if (!opt::frameStepper.get()) {
                        opt::frameStepper.set(true);
                        ui::toast("Frame stepper on", 2);
                    }
                    else {
                        hacks::requestFrameStep(1);
                    }
                    break;
                case 3:
                    hacks::placeCheckpoint();
                    break;
            }
        }

        void hideQuickActions() {
            for (auto& p : m_quick) p.node->setVisible(false);
        }

        CCPoint defaultPosition(int i, CCSize const& size, CCSize const& win) {
            float margin = 6.f;
            float rowH = (size.height + 3.f);
            switch (i) {
                case 0: case 1: case 2: case 3: {
                    // Stack top-left in order, skipping disabled labels.
                    int slot = 0;
                    for (int k = 0; k < i; k++) {
                        if (labelOption(k)->get() && opt::hudPos[k][0].get() < 0) slot++;
                    }
                    return {margin + size.width / 2, win.height - margin - size.height / 2 - slot * rowH};
                }
                case 4: case 5: {
                    int slot = (i == 5 && opt::labelClock.get() && opt::hudPos[4][0].get() < 0) ? 1 : 0;
                    return {win.width - margin - size.width / 2, win.height - margin - size.height / 2 - slot * rowH - 22.f};
                }
                default:
                    return {margin + size.width / 2, margin + size.height / 2};
            }
        }

        void refresh(PlayLayer* pl, float dt) {
            auto win = CCDirector::sharedDirector()->getWinSize();
            bool show = opt::hudEnabled.get() && !state::hudHidden;
            float scale = std::clamp(opt::hudScale.get(), 0.4f, 2.5f);
            auto opacity = static_cast<GLubyte>(std::clamp(opt::hudOpacity.get(), 0.05f, 1.f) * 255);
            auto textColor = opt::hudColor.get();

            // Measured physics ticks per second.
            m_tpsTimer += dt;
            uint32_t progress = pl->m_gameState.m_currentProgress;
            if (m_tpsTimer >= 0.5f) {
                uint32_t delta = progress >= m_lastProgress ? progress - m_lastProgress : 0;
                state::tps = state::tps * 0.5f + (delta / m_tpsTimer) * 0.5f;
                m_tpsTimer = 0.f;
                m_lastProgress = progress;
            }

            for (int i = 0; i < LABEL_COUNT; i++) {
                auto& p = m_pills[i];
                bool enabled = show && labelOption(i)->get();
                if (i == 2 && !opt::noclip.get()) enabled = enabled && state::hudEditMode;
                p.node->setVisible(enabled || (state::hudEditMode && labelOption(i)->get()));
                if (!p.node->isVisible()) continue;

                std::string text;
                switch (i) {
                    case 0:
                        text = fmt::format("{} FPS  |  {:.0f} TPS", static_cast<int>(state::fps + 0.5f), std::min(state::tps, 999.f));
                        break;
                    case 1:
                        text = fmt::format("{} CPS  |  {} clicks  |  peak {}", state::currentCPS(), state::totalClicks, state::peakCPS);
                        break;
                    case 2:
                        text = opt::noclipAccuracyOverlay.get()
                            ? fmt::format("Noclip {:.2f}%  |  {} hits", state::noclipAccuracy(), state::noclipHits)
                            : fmt::format("Noclip  |  {} hits", state::noclipHits);
                        break;
                    case 3: {
                        int best = pl->m_level ? pl->m_level->m_normalPercent.value() : 0;
                        if (pl->m_isPracticeMode && pl->m_level) best = pl->m_level->m_practicePercent;
                        text = fmt::format("{:.2f}%  |  best {}%", pl->getCurrentPercent(), best);
                        break;
                    }
                    case 4: {
                        std::time_t t = std::time(nullptr);
                        std::tm tm {};
#ifdef GEODE_IS_WINDOWS
                        localtime_s(&tm, &t);
#else
                        localtime_r(&t, &tm);
#endif
                        int session = static_cast<int>(state::sessionTime);
                        text = fmt::format("{:02}:{:02}  |  session {}:{:02}:{:02}", tm.tm_hour, tm.tm_min, session / 3600, (session / 60) % 60, session % 60);
                        break;
                    }
                    case 5: {
                        int id = pl->m_level ? pl->m_level->m_levelID.value() : 0;
                        int song = pl->m_level ? (pl->m_level->m_songID != 0 ? pl->m_level->m_songID : pl->m_level->m_audioTrack) : 0;
                        int objects = pl->m_level ? pl->m_level->m_objectCount.value() : 0;
                        text = fmt::format("ID {}  |  Song {}  |  {} obj", id, song, objects);
                        break;
                    }
                    default: {
                        auto status = currentStatus();
                        text = status == Impact::Gameplay ? "Modified" : (status == Impact::Cosmetic ? "Cosmetic" : "Legit");
                        if (p.dot) p.dot->markDirty();
                        break;
                    }
                }
                this->setPillText(p, text, false);
                p.node->setScale(scale);
                p.node->setOpacity(opacity);
                p.label->setColor(textColor);

                float nx = opt::hudPos[i][0].get();
                float ny = opt::hudPos[i][1].get();
                CCSize scaled = p.node->getContentSize() * scale;
                if (m_dragIndex == i) continue;
                if (nx < 0 || ny < 0) p.node->setPosition(this->defaultPosition(i, scaled, win));
                else p.node->setPosition({nx * win.width, ny * win.height});
            }

            // Quick actions (mobile-first, optional on PC).
            bool quick = opt::quickActions.get() && !pl->m_isPaused && !state::hudEditMode;
            bool quickVis[4] = {opt::quickNoclip.get(), opt::quickSpeedhack.get(), opt::quickStep.get(), opt::quickCheckpoint.get()};
            bool quickActive[4] = {opt::noclip.get(), opt::speedhack.get(), opt::frameStepper.get(), false};
            float y = win.height * 0.62f;
            for (int i = 0; i < 4; i++) {
                auto& p = m_quick[i];
                bool visible = quick && quickVis[i] && (i != 3 || pl->m_isPracticeMode);
                p.node->setVisible(visible);
                if (!visible) continue;
                this->setPillText(p, p.text, quickActive[i]);
                p.node->setScale(1.15f);
                p.node->setOpacity(220);
                auto sz = p.node->getContentSize() * 1.15f;
                p.node->setPosition({win.width - 8.f - sz.width / 2, y});
                y -= sz.height + 6.f;
            }

            m_done.node->setVisible(state::hudEditMode);
            if (state::hudEditMode) {
                this->setPillText(m_done, m_done.text, true);
                m_done.node->setScale(1.2f);
                m_done.node->setPosition({win.width / 2, 28.f});
            }
        }

    private:
        Pill m_pills[LABEL_COUNT];
        Pill m_quick[4];
        Pill m_done;
        int m_dragIndex = -1;
        CCPoint m_dragOffset;
        float m_tpsTimer = 0.f;
        uint32_t m_lastProgress = 0;
    };

    Ref<HudLayer> s_hud;
}

namespace iri::hud {
    void attach(PlayLayer* layer) {
        detach();
        if (!layer) return;
        auto hud = HudLayer::create();
        layer->addChild(hud, 9500);
        s_hud = hud;
    }

    void detach() {
        if (s_hud) s_hud->removeFromParent();
        s_hud = nullptr;
        state::hudEditMode = false;
    }

    void update(PlayLayer* layer, float dt) {
        if (!s_hud || s_hud->getParent() != layer) return;
        s_hud->refresh(layer, dt);
    }

    void onPause() {
        if (s_hud) s_hud->hideQuickActions();
    }

    void setEditMode(bool enabled) {
        state::hudEditMode = enabled && s_hud;
        if (enabled && !s_hud) ui::toast("Open a level to edit the HUD layout", 1);
        else if (enabled) ui::toast("Drag labels to move them, tap Done when finished", 0);
    }

    void resetPositions() {
        for (auto& pos : opt::hudPos) {
            pos[0].set(-1.f);
            pos[1].set(-1.f);
        }
    }
}
