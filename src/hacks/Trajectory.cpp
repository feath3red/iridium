// Show Trajectory: simulates a hidden copy of each player for N physics ticks
// (once holding, once released) and draws both predicted paths. Works for all
// gamemodes because it runs GD's own PlayerObject physics + collision code.

#include "Hacks.hpp"

#include "../core/Settings.hpp"
#include "../core/State.hpp"
#include "../ui/Theme.hpp"

#include <Geode/Geode.hpp>

using namespace geode::prelude;
using namespace iri;

namespace {
    Ref<PlayerObject> s_fake;
    Ref<CCDrawNode> s_draw;
    PlayLayer* s_owner = nullptr;
    bool s_fakeDead = false;

    void hideFake(PlayerObject* p) {
        p->setVisible(false);
        if (p->m_regularTrail) p->m_regularTrail->setVisible(false);
        if (p->m_waveTrail) p->m_waveTrail->setVisible(false);
        if (p->m_ghostTrail) p->m_ghostTrail->setVisible(false);
        if (p->m_robotFire) p->m_robotFire->setVisible(false);
        for (auto* ps : {p->m_playerGroundParticles, p->m_trailingParticles, p->m_shipClickParticles,
                         p->m_vehicleGroundParticles, p->m_ufoClickParticles, p->m_robotBurstParticles,
                         p->m_dashParticles}) {
            if (ps) ps->setVisible(false);
        }
    }

    bool ensure(PlayLayer* pl) {
        if (s_owner != pl) {
            s_fake = nullptr;
            s_draw = nullptr;
            s_owner = pl;
        }
        if (!pl->m_objectLayer) return false;
        if (!s_fake) {
            state::simulating = true;
            auto fake = PlayerObject::create(1, 1, pl, pl->m_objectLayer, true);
            state::simulating = false;
            if (!fake) return false;
            fake->setID("trajectory-player"_spr);
            pl->m_objectLayer->addChild(fake, -100);
            hideFake(fake);
            s_fake = fake;
        }
        if (!s_draw) {
            auto draw = CCDrawNode::create();
            draw->setID("trajectory-draw"_spr);
            pl->m_objectLayer->addChild(draw, 9999);
            s_draw = draw;
        }
        return true;
    }

    void simulate(PlayLayer* pl, PlayerObject* real, bool hold, std::vector<CCPoint>& out, int steps) {
        auto fake = s_fake.data();
        fake->copyAttributes(real);
        fake->setPosition(real->getPosition());
        fake->m_yVelocity = real->m_yVelocity;
        fake->m_isDead = false;
        fake->m_isLocked = false;
        hideFake(fake);
        s_fakeDead = false;

        state::simulating = true;
        if (hold) fake->pushButton(PlayerButton::Jump);
        else fake->releaseButton(PlayerButton::Jump);

        float dt = 0.25f * (pl->m_gameState.m_timeWarp > 0 ? pl->m_gameState.m_timeWarp : 1.f);
        out.clear();
        out.push_back(fake->getPosition());
        for (int i = 0; i < steps; i++) {
            fake->update(dt);
            pl->checkCollisions(fake, dt, false);
            if (s_fakeDead || fake->m_isDead) break;
            fake->updateRotation(dt);
            out.push_back(fake->getPosition());
        }
        fake->releaseButton(PlayerButton::Jump);
        state::simulating = false;
        hideFake(fake);
    }
}

namespace iri::hacks {

    bool isFakePlayer(PlayerObject* player) {
        return player && s_fake && player == s_fake.data();
    }

    void markFakeDead(PlayerObject* player) {
        if (isFakePlayer(player)) s_fakeDead = true;
    }

    void clearTrajectory() {
        if (s_draw) s_draw->clear();
    }

    void releaseTrajectory(PlayLayer* layer) {
        if (s_owner == layer) {
            if (s_draw) s_draw->removeFromParent();
            if (s_fake) s_fake->removeFromParent();
            s_draw = nullptr;
            s_fake = nullptr;
            s_owner = nullptr;
        }
    }

    void updateTrajectory(PlayLayer* pl) {
        if (!opt::trajectory.get()) {
            if (s_draw && s_owner == pl) s_draw->clear();
            return;
        }
        if (!pl || !pl->m_started || pl->m_isPaused) return;
        if (!ensure(pl)) return;

        s_draw->clear();
        int steps = std::clamp(opt::trajectoryLength.get(), 30, 720);
        auto accent = ui::theme().accent;
        ccColor4F releaseColor = accent;
        releaseColor.a = 0.85f;
        ccColor4F holdColor {0.25f, 0.95f, 0.45f, 0.85f};

        std::vector<CCPoint> path;
        for (auto* real : {pl->m_player1, pl->m_player2}) {
            if (!real || real->m_isDead) continue;
            if (real == pl->m_player2 && !pl->m_gameState.m_isDualMode) continue;
            for (bool hold : {false, true}) {
                simulate(pl, real, hold, path, steps);
                auto color = hold ? holdColor : releaseColor;
                for (size_t i = 1; i < path.size(); i++) {
                    s_draw->drawSegment(path[i - 1], path[i], 0.9f, color);
                }
                if (s_fakeDead && !path.empty()) {
                    // Mark the predicted death point.
                    auto p = path.back();
                    ccColor4F red {1.f, 0.3f, 0.35f, 0.95f};
                    s_draw->drawSegment(p + CCPoint(-4, -4), p + CCPoint(4, 4), 1.1f, red);
                    s_draw->drawSegment(p + CCPoint(-4, 4), p + CCPoint(4, -4), 1.1f, red);
                }
            }
        }
    }
}
