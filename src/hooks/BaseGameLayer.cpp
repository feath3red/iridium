// GJBaseGameLayer hooks: frame stepper, autoclicker, input capture for the
// bot/CPS counters, mirror/particle toggles, hitbox styling and the guards
// that keep trajectory simulation from touching real game state.

#include "../bot/Bot.hpp"
#include "../core/Modules.hpp"
#include "../core/Settings.hpp"
#include "../core/State.hpp"
#include "../hacks/Hacks.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCDrawNode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;
using namespace iri;

namespace iri::hacks {
    bool isActivePlayLayer(GJBaseGameLayer* layer) {
        auto pl = PlayLayer::get();
        return pl && static_cast<GJBaseGameLayer*>(pl) == layer;
    }

    void requestFrameStep(int steps) {
        state::pendingSteps += std::max(1, steps);
    }
}

namespace {
    constexpr double TICK = 1.0 / 240.0;

    struct AutoClickState {
        double timer = 0.0;
        bool down = false;
    };
    AutoClickState s_autoClick;
    double s_alignAccumulator = 0.0;
    double s_stepHoldTime = 0.0;

    void injectButton(GJBaseGameLayer* layer, bool down, int button, bool player1) {
        state::injectingInput = true;
        layer->handleButton(down, button, player1);
        state::injectingInput = false;
    }

    void runAutoClicker(GJBaseGameLayer* layer, float dt) {
        bool enabled = opt::autoClicker.get() && !bot::isPlayingBack();
        if (!enabled) {
            if (s_autoClick.down) {
                if (opt::autoClickerP1.get()) injectButton(layer, false, 1, true);
                if (opt::autoClickerP2.get()) injectButton(layer, false, 1, false);
                s_autoClick.down = false;
            }
            s_autoClick.timer = 0;
            return;
        }
        bool holdMode = opt::autoClickerMode.get() == 1;
        bool active = !holdMode || state::realHoldP1 || state::realHoldP2;
        if (!active) {
            if (s_autoClick.down) {
                if (opt::autoClickerP1.get()) injectButton(layer, false, 1, true);
                if (opt::autoClickerP2.get()) injectButton(layer, false, 1, false);
                s_autoClick.down = false;
            }
            s_autoClick.timer = 0;
            return;
        }
        int cps = std::clamp(opt::autoClickerCPS.get(), 1, 60);
        double half = 0.5 / cps;
        s_autoClick.timer += dt;
        while (s_autoClick.timer >= half) {
            s_autoClick.timer -= half;
            s_autoClick.down = !s_autoClick.down;
            if (opt::autoClickerP1.get()) injectButton(layer, s_autoClick.down, 1, true);
            if (opt::autoClickerP2.get()) injectButton(layer, s_autoClick.down, 1, false);
        }
    }
}

class $modify(IriBaseGameLayer, GJBaseGameLayer) {
    void update(float dt) {
        if (!hacks::isActivePlayLayer(this)) {
            return GJBaseGameLayer::update(dt);
        }

        // ---- Frame stepper (TAS): physics only advances on request.
        if (opt::frameStepper.get() && m_started) {
            int steps = state::pendingSteps;
            state::pendingSteps = 0;
            if (state::stepKeyHeld) {
                s_stepHoldTime += dt;
                if (s_stepHoldTime > 0.25) {
                    state::stepHoldAccumulator += dt * std::clamp(opt::frameStepHoldSpeed.get(), 1, 240);
                    int extra = static_cast<int>(state::stepHoldAccumulator);
                    state::stepHoldAccumulator -= extra;
                    steps += extra;
                }
            }
            else {
                s_stepHoldTime = 0.0;
                state::stepHoldAccumulator = 0.0;
            }
            steps = std::min(steps, 240);
            for (int i = 0; i < steps; i++) {
                runAutoClicker(this, static_cast<float>(TICK));
                GJBaseGameLayer::update(static_cast<float>(TICK) + 1e-6f);
            }
            return;
        }
        state::pendingSteps = 0;

        runAutoClicker(this, dt);

        // ---- Frame-perfect delta alignment for the bot: whole ticks only.
        if (opt::botEnabled.get() && opt::botDeltaAlign.get() && bot::mode() != bot::Mode::Off) {
            s_alignAccumulator += dt;
            int ticks = static_cast<int>(std::floor(s_alignAccumulator / TICK + 1e-6));
            s_alignAccumulator -= ticks * TICK;
            ticks = std::min(ticks, 60);
            GJBaseGameLayer::update(static_cast<float>(ticks * TICK) + (ticks > 0 ? 1e-6f : 0.f));
            return;
        }
        s_alignAccumulator = 0.0;

        GJBaseGameLayer::update(dt);
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        bool active = hacks::isActivePlayLayer(this);
        if (active && !state::injectingInput) {
            // Real input. During bot playback the macro owns the controls.
            if (bot::isPlayingBack()) return;
            if (button == 1) {
                if (isPlayer1) state::realHoldP1 = down;
                else state::realHoldP2 = down;
                if (down) {
                    state::clickTimes.push_back(state::now());
                    state::totalClicks++;
                    state::currentCPS();
                }
                // Hold-mode autoclicker generates the clicks itself.
                if (opt::autoClicker.get() && opt::autoClickerMode.get() == 1) {
                    if ((isPlayer1 && opt::autoClickerP1.get()) || (!isPlayer1 && opt::autoClickerP2.get())) return;
                }
            }
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        if (active) bot::onInput(this, down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (hacks::isActivePlayLayer(this)) bot::onProcessCommands(this);
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }

    void toggleFlipped(bool flip, bool noEffects) {
        if (state::simulating) return;
        if (opt::noMirror.get() && flip) flip = false;
        GJBaseGameLayer::toggleFlipped(flip, noEffects);
    }

    CCParticleSystemQuad* spawnParticle(char const* plist, int zOrder, tCCPositionType positionType, CCPoint position) {
        auto particle = GJBaseGameLayer::spawnParticle(plist, zOrder, positionType, position);
        if (particle && opt::noParticles.get()) particle->setVisible(false);
        return particle;
    }

    void updateDebugDraw() {
        hacks::g_inDebugDraw = true;
        GJBaseGameLayer::updateDebugDraw();
        hacks::g_inDebugDraw = false;
    }

    // ---- Trajectory simulation guards.
    void destroyObject(GameObject* object) {
        if (state::simulating) return;
        GJBaseGameLayer::destroyObject(object);
    }

    void pickupItem(EffectGameObject* object) {
        if (state::simulating) return;
        GJBaseGameLayer::pickupItem(object);
    }

    void toggleDualMode(GameObject* object, bool dual, PlayerObject* player, bool noEffects) {
        if (state::simulating) return;
        GJBaseGameLayer::toggleDualMode(object, dual, player, noEffects);
    }

    void playerTouchedTrigger(PlayerObject* player, EffectGameObject* object) {
        if (state::simulating) return;
        GJBaseGameLayer::playerTouchedTrigger(player, object);
    }

    void shakeCamera(float duration, float strength, float interval) {
        if (state::simulating) return;
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }

    void gameEventTriggered(GJGameEvent event, int material, int playerID) {
        if (state::simulating) return;
        GJBaseGameLayer::gameEventTriggered(event, material, playerID);
    }

    void activateSFXTrigger(SFXTriggerGameObject* object) {
        if (state::simulating) return;
        GJBaseGameLayer::activateSFXTrigger(object);
    }

    void checkCameraLimitAfterTeleport(PlayerObject* player, float yOffset) {
        if (state::simulating) return;
        GJBaseGameLayer::checkCameraLimitAfterTeleport(player, yOffset);
    }

    void updateDualGround(PlayerObject* player, int mode, bool instant, float duration) {
        if (state::simulating) return;
        GJBaseGameLayer::updateDualGround(player, mode, instant, duration);
    }

    void playExitDualEffect(PlayerObject* player) {
        if (state::simulating) return;
        GJBaseGameLayer::playExitDualEffect(player);
    }
};

// Editor hitboxes (playtest + build mode) honour the Iridium option too.
class $modify(IriEditorLayer, LevelEditorLayer) {
    bool init(GJGameLevel* level, bool noUI) {
        if (opt::objectLimitBypass.get() && level) {
            level->m_unlimitedObjectsEnabled = true;
            level->m_highObjectsEnabled = true;
        }
        return LevelEditorLayer::init(level, noUI);
    }

    bool shouldDrawDebugHitboxes() {
        if (opt::hitboxes.get() && opt::hitboxEditor.get()) return true;
        return LevelEditorLayer::shouldDrawDebugHitboxes();
    }

    void updateDebugDraw() {
        hacks::g_inDebugDraw = true;
        LevelEditorLayer::updateDebugDraw();
        hacks::g_inDebugDraw = false;
    }
};

// Hitbox fill opacity / line thickness while GD draws its debug geometry.
class $modify(IriDrawNode, CCDrawNode) {
    bool drawPolygon(CCPoint* verts, unsigned int count, ccColor4F const& fill, float borderWidth, ccColor4F const& border, BorderAlignment alignment) {
        if (hacks::g_inDebugDraw && opt::hitboxes.get()) {
            ccColor4F newFill = border;
            newFill.a = std::clamp(opt::hitboxFill.get(), 0.f, 1.f) * border.a;
            float width = borderWidth * std::clamp(opt::hitboxThickness.get(), 0.1f, 5.f);
            return CCDrawNode::drawPolygon(verts, count, newFill, width, border, alignment);
        }
        return CCDrawNode::drawPolygon(verts, count, fill, borderWidth, border, alignment);
    }

    bool drawCircle(CCPoint const& center, float radius, ccColor4F const& fill, float borderWidth, ccColor4F const& border, unsigned int segments) {
        if (hacks::g_inDebugDraw && opt::hitboxes.get()) {
            ccColor4F newFill = border;
            newFill.a = std::clamp(opt::hitboxFill.get(), 0.f, 1.f) * border.a;
            float width = borderWidth * std::clamp(opt::hitboxThickness.get(), 0.1f, 5.f);
            return CCDrawNode::drawCircle(center, radius, newFill, width, border, segments);
        }
        return CCDrawNode::drawCircle(center, radius, fill, borderWidth, border, segments);
    }
};
