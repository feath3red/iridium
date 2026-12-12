// PlayerObject hooks and per-frame player overrides.

#include "../core/Settings.hpp"
#include "../core/State.hpp"
#include "../hacks/Hacks.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <cmath>

using namespace geode::prelude;
using namespace iri;

namespace {
    bool isRealPlayer(PlayerObject* p) {
        if (!p || state::simulating || hacks::isFakePlayer(p)) return false;
        auto pl = PlayLayer::get();
        return pl && (p == pl->m_player1 || p == pl->m_player2);
    }

    ccColor3B hsv(float h) {
        float s = 0.75f, v = 1.f;
        float c = v * s;
        float hp = std::fmod(h, 360.f) / 60.f;
        float x = c * (1 - std::fabs(std::fmod(hp, 2.f) - 1));
        float r = 0, g = 0, b = 0;
        if (hp < 1) { r = c; g = x; }
        else if (hp < 2) { r = x; g = c; }
        else if (hp < 3) { g = c; b = x; }
        else if (hp < 4) { g = x; b = c; }
        else if (hp < 5) { r = x; b = c; }
        else { r = c; b = x; }
        float m = v - c;
        return ccc3(static_cast<GLubyte>((r + m) * 255), static_cast<GLubyte>((g + m) * 255), static_cast<GLubyte>((b + m) * 255));
    }

    ccColor3B lerp3(ccColor3B a, ccColor3B b, float t) {
        return ccc3(
            static_cast<GLubyte>(a.r + (b.r - a.r) * t),
            static_cast<GLubyte>(a.g + (b.g - a.g) * t),
            static_cast<GLubyte>(a.b + (b.b - a.b) * t)
        );
    }

    void setParticlesVisible(PlayerObject* p, bool visible) {
        for (auto* ps : {p->m_playerGroundParticles, p->m_trailingParticles, p->m_shipClickParticles,
                         p->m_vehicleGroundParticles, p->m_ufoClickParticles, p->m_robotBurstParticles,
                         p->m_dashParticles}) {
            if (ps) ps->setVisible(visible);
        }
    }
}

namespace iri::hacks {

    void forceGamemode(PlayerObject* p) {
        if (!opt::forceGamemode.get() || !p || p->m_isDead) return;
        int type = opt::forceGamemodeType.get();
        bool want[8] = {};
        if (type >= 0 && type < 8) want[type] = true;
        // 0 cube, 1 ship, 2 ball, 3 ufo, 4 wave, 5 robot, 6 spider, 7 swing
        bool cur[8] = {
            !(p->m_isShip || p->m_isBall || p->m_isBird || p->m_isDart || p->m_isRobot || p->m_isSpider || p->m_isSwing),
            p->m_isShip, p->m_isBall, p->m_isBird, p->m_isDart, p->m_isRobot, p->m_isSpider, p->m_isSwing,
        };
        if (!cur[type]) {
            // Leave the current mode, then enter the forced one.
            if (p->m_isShip) p->toggleFlyMode(false, true);
            if (p->m_isBall) p->toggleRollMode(false, true);
            if (p->m_isBird) p->toggleBirdMode(false, true);
            if (p->m_isDart) p->toggleDartMode(false, true);
            if (p->m_isRobot) p->toggleRobotMode(false, true);
            if (p->m_isSpider) p->toggleSpiderMode(false, true);
            if (p->m_isSwing) p->toggleSwingMode(false, true);
            switch (type) {
                case 1: p->toggleFlyMode(true, true); break;
                case 2: p->toggleRollMode(true, true); break;
                case 3: p->toggleBirdMode(true, true); break;
                case 4: p->toggleDartMode(true, true); break;
                case 5: p->toggleRobotMode(true, true); break;
                case 6: p->toggleSpiderMode(true, true); break;
                case 7: p->toggleSwingMode(true, true); break;
                default: break;
            }
        }
        bool mini = opt::forceMini.get();
        bool isMini = p->m_vehicleSize < 0.9f;
        if (mini != isMini) p->togglePlayerScale(mini, true);
    }

    void applyPlayerOverrides(PlayLayer* layer, PlayerObject* p) {
        static bool s_hiddenByUs[2] = {false, false};
        static bool s_trailHiddenByUs[2] = {false, false};
        static bool s_particlesHiddenByUs[2] = {false, false};
        int idx = p == layer->m_player2 ? 1 : 0;

        // Hide player.
        if (opt::hidePlayer.get()) {
            p->setVisible(false);
            s_hiddenByUs[idx] = true;
        }
        else if (s_hiddenByUs[idx]) {
            p->setVisible(true);
            s_hiddenByUs[idx] = false;
        }

        // Trails.
        if (p->m_regularTrail) {
            if (opt::noTrail.get()) {
                p->m_regularTrail->setVisible(false);
                s_trailHiddenByUs[idx] = true;
            }
            else {
                if (s_trailHiddenByUs[idx]) {
                    p->m_regularTrail->setVisible(true);
                    s_trailHiddenByUs[idx] = false;
                }
                p->m_alwaysShowStreak = opt::alwaysShowTrail.get();
            }
        }

        // Custom wave trail.
        if (p->m_waveTrail && opt::customWaveTrail.get()) {
            p->m_waveTrail->m_isSolid = opt::waveTrailSolid.get();
            p->m_waveTrail->m_waveSize = std::clamp(opt::waveTrailSize.get(), 0.1f, 5.f);
            ccColor3B color = opt::waveTrailColor.get();
            float t = static_cast<float>(state::sessionTime);
            switch (opt::waveTrailColorMode.get()) {
                case 1: color = hsv(t * 120.f); break;
                case 2: color = lerp3(opt::waveTrailColor.get(), opt::waveTrailColor2.get(), 0.5f + 0.5f * std::sin(t * 2.5f)); break;
                default: break;
            }
            p->m_waveTrail->setColor(color);
        }
        if (p->m_waveTrail && opt::customWavePulse.get()) {
            p->m_waveTrail->m_pulseSize = std::clamp(opt::wavePulseScale.get(), 0.f, 5.f);
        }

        // Robot fire.
        if (p->m_robotFire && opt::noRobotFire.get()) p->m_robotFire->setVisible(false);

        // Player particles.
        if (opt::noParticles.get()) {
            setParticlesVisible(p, false);
            s_particlesHiddenByUs[idx] = true;
        }
        else if (s_particlesHiddenByUs[idx]) {
            setParticlesVisible(p, true);
            s_particlesHiddenByUs[idx] = false;
        }
    }
}

class $modify(IriPlayerObject, PlayerObject) {
    void update(float dt) {
        if (opt::freezePlayer.get() && isRealPlayer(this)) {
            auto pl = PlayLayer::get();
            if (pl && pl->m_started && !this->m_isDead) return;
        }
        PlayerObject::update(dt);
    }

    void updateJump(float dt) {
        if (opt::jumpHack.get() && isRealPlayer(this)) {
            auto it = m_holdingButtons.find(1);
            if (it != m_holdingButtons.end() && it->second) {
                m_isOnGround = true;
            }
        }
        PlayerObject::updateJump(dt);
    }

    void playDeathEffect() {
        if (opt::noDeathEffect.get() && !hacks::isFakePlayer(this)) return;
        PlayerObject::playDeathEffect();
    }

    void playSpawnEffect() {
        if (opt::noRespawnFlash.get()) return;
        PlayerObject::playSpawnEffect();
    }

    void toggleGhostEffect(GhostType type) {
        if (opt::ghostOverride.get()) {
            type = opt::ghostMode.get() == 0 ? GhostType::Enabled : GhostType::Disabled;
        }
        PlayerObject::toggleGhostEffect(type);
    }

    void playSpiderDashEffect(CCPoint from, CCPoint to) {
        if (opt::noSpiderDash.get() || state::simulating) return;
        PlayerObject::playSpiderDashEffect(from, to);
    }

    void toggleVisibility(bool visible) {
        if (opt::noHideTrigger.get() && !visible && isRealPlayer(this)) visible = true;
        PlayerObject::toggleVisibility(visible);
    }

    bool collidedWithObjectInternal(float dt, GameObject* object, CCRect rect, bool skipCheck) {
        if (opt::noSolids.get() && object && object->m_objectType == GameObjectType::Solid && (isRealPlayer(this) || state::simulating)) {
            return false;
        }
        return PlayerObject::collidedWithObjectInternal(dt, object, rect, skipCheck);
    }

    void collidedWithSlopeInternal(float dt, GameObject* object, bool forced) {
        if (opt::noSolids.get() && (isRealPlayer(this) || state::simulating)) return;
        PlayerObject::collidedWithSlopeInternal(dt, object, forced);
    }
};
