// PlayLayer hooks: noclip, safe mode, respawn, checkpoints, visuals, labels.

#include "../bot/Bot.hpp"
#include "../core/Modules.hpp"
#include "../core/Settings.hpp"
#include "../core/State.hpp"
#include "../hacks/Hacks.hpp"
#include "../hud/Hud.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <unordered_map>

using namespace geode::prelude;
using namespace iri;

namespace {
    struct PlayerSnapshot {
        CCPoint position;
        double yVelocity = 0;
        float rotation = 0;
        bool valid = false;
    };

    PlayerSnapshot snapshot(PlayerObject* p) {
        PlayerSnapshot s;
        if (!p) return s;
        s.position = p->getPosition();
        s.yVelocity = p->m_yVelocity;
        s.rotation = p->getRotation();
        s.valid = true;
        return s;
    }

    void restore(PlayerObject* p, PlayerSnapshot const& s) {
        if (!p || !s.valid) return;
        p->m_yVelocity = s.yVelocity;
        p->setRotation(s.rotation);
    }

    bool isHazard(GameObject* obj) {
        if (!obj) return false;
        return obj->m_objectType == GameObjectType::Hazard || obj->m_objectType == GameObjectType::AnimatedHazard;
    }
}

class $modify(IriPlayLayer, PlayLayer) {
    struct Fields {
        bool originalTestMode = false;
        bool forcingSafeMode = false;
        int skipVanillaResets = 0;
        int deathSerial = 0;
        float autoCheckpointTimer = 0.f;
        std::unordered_map<CheckpointObject*, std::pair<PlayerSnapshot, PlayerSnapshot>> checkpointStates;
        Ref<CCLayerColor> flash;
        bool hitboxesWereForced = false;
        bool attemptLabelCustomized = false;
        bool playersHidden = false;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        m_fields->originalTestMode = m_isTestMode;
        state::resetAttemptStats();

        if (opt::practiceMusic.get() || opt::musicUnlocker.get()) m_practiceMusicSync = true;

        auto win = CCDirector::sharedDirector()->getWinSize();
        auto flash = CCLayerColor::create(ccc4(255, 0, 0, 0), win.width, win.height);
        flash->setID("noclip-flash"_spr);
        this->addChild(flash, 9000);
        m_fields->flash = flash;

        hud::attach(this);
        bot::onLevelStart(this);
        return true;
    }

    void updateSafeMode() {
        bool force = safeModeActive();
        auto f = m_fields.self();
        if (force) {
            m_isTestMode = true;
            f->forcingSafeMode = true;
        }
        else if (f->forcingSafeMode) {
            m_isTestMode = f->originalTestMode;
            f->forcingSafeMode = false;
        }
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto f = m_fields.self();

        this->updateSafeMode();
        if (opt::practiceMusic.get() || opt::musicUnlocker.get()) m_practiceMusicSync = true;

        // Noclip bookkeeping (per frame): accuracy, rising-edge hit counting, flash.
        if (m_started && !m_player1->m_isDead && !m_hasCompletedLevel && !m_isPaused) {
            state::noclipTotalTicks++;
            if (state::noclipHitThisTick) state::noclipDeadTicks++;
        }
        if (state::noclipHitThisTick && !state::noclipHitLastTick && opt::noclipFlash.get() && f->flash) {
            auto c = opt::noclipFlashColor.get();
            f->flash->stopAllActions();
            f->flash->setColor(c);
            f->flash->setOpacity(90);
            f->flash->runAction(CCFadeTo::create(0.35f, 0));
        }
        state::noclipHitLastTick = state::noclipHitThisTick;
        state::noclipHitThisTick = false;

        // Auto practice checkpoints.
        if (opt::autoCheckpoints.get() && m_isPracticeMode && m_started && !m_player1->m_isDead && !m_isPaused) {
            f->autoCheckpointTimer += dt;
            float interval = std::clamp(opt::autoCheckpointInterval.get(), 0.1f, 30.f);
            bool grounded = m_player1->m_isOnGround || m_player1->isFlying();
            if (f->autoCheckpointTimer >= interval && grounded) {
                f->autoCheckpointTimer = 0.f;
                this->markCheckpoint();
            }
        }

        // Hitboxes: clear the debug node once when they are turned off.
        bool drawing = this->shouldDrawDebugHitboxes();
        if (f->hitboxesWereForced && !drawing && m_debugDrawNode) {
            m_debugDrawNode->clear();
        }
        f->hitboxesWereForced = drawing && opt::hitboxes.get();
        if (drawing && opt::hitboxes.get()) {
            m_isDebugDrawEnabled = true;
        }

        // Force gamemode & per-player cosmetics.
        for (auto* p : {m_player1, m_player2}) {
            if (!p) continue;
            hacks::forceGamemode(p);
            hacks::applyPlayerOverrides(this, p);
        }

        // Attempt label.
        if (m_attemptLabel) {
            if (opt::hideAttempts.get()) m_attemptLabel->setVisible(false);
            else if (f->attemptLabelCustomized && !opt::customAttemptLabel.get()) {
                f->attemptLabelCustomized = false;
                m_attemptLabel->setString(fmt::format("Attempt {}", m_attempts).c_str());
            }
        }

        // No-shaders: keep post-processing reset every frame.
        if (opt::noShaders.get() && m_shaderLayer) {
            m_shaderLayer->resetAllShaders();
        }

        hacks::updateTrajectory(this);
        hud::update(this, dt);
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (state::simulating || hacks::isFakePlayer(player)) {
            hacks::markFakeDead(player);
            return;
        }
        // The anticheat spike must always reach the original implementation.
        if (object && object == m_anticheatSpike) {
            return PlayLayer::destroyPlayer(player, object);
        }

        bool ignore = false;
        if (opt::noclip.get()) {
            ignore = object ? true : opt::noclipIgnoreWorld.get();
        }
        else if (opt::noSpikes.get() && isHazard(object)) {
            ignore = true;
        }

        if (ignore && opt::noclip.get()) {
            if (!state::noclipHitLastTick && !state::noclipHitThisTick) state::noclipHits++;
            state::noclipHitThisTick = true;
            if (opt::noclipHitLimit.get() && state::noclipHits > std::max(0, opt::noclipHitLimitCount.get())) {
                ignore = false;
            }
        }
        if (ignore) return;

        bool wasDead = player && player->m_isDead;
        PlayLayer::destroyPlayer(player, object);
        if (!player || wasDead || !player->m_isDead) return;

        // A real death happened.
        auto f = m_fields.self();
        f->deathSerial++;

        auto engine = FMODAudioEngine::sharedEngine();
        if (opt::muteLevelOnDeath.get() && engine) engine->pauseAllMusic(true);
        if (opt::muteSfxOnDeath.get() && engine) engine->stopAllEffects();

        if (opt::instantRespawn.get() && !m_hasCompletedLevel) {
            f->skipVanillaResets++;
            int serial = f->deathSerial;
            float delay = std::clamp(opt::respawnDelayMs.get(), 0, 2000) / 1000.f;
            Ref<PlayLayer> self = this;
            this->runAction(CCSequence::create(
                CCDelayTime::create(delay),
                CallFuncExt::create([self, serial]() {
                    auto pl = static_cast<IriPlayLayer*>(self.data());
                    if (PlayLayer::get() != pl) return;
                    if (pl->m_fields->deathSerial != serial) return;
                    if (!pl->m_player1->m_isDead && !(pl->m_player2 && pl->m_player2->m_isDead)) return;
                    pl->resetLevel();
                }),
                nullptr
            ));
        }
    }

    void delayedResetLevel() {
        auto f = m_fields.self();
        if (f->skipVanillaResets > 0) {
            f->skipVanillaResets--;
            if (opt::instantRespawn.get()) return;
        }
        PlayLayer::delayedResetLevel();
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        auto f = m_fields.self();
        if (!opt::instantRespawn.get()) f->skipVanillaResets = 0;
        f->autoCheckpointTimer = 0.f;
        state::resetAttemptStats();
        if (f->flash) {
            f->flash->stopAllActions();
            f->flash->setOpacity(0);
        }

        if (opt::ballRotationFix.get()) {
            bool fromCheckpoint = m_isPracticeMode && m_checkpointArray && m_checkpointArray->count() > 0;
            for (auto* p : {m_player1, m_player2}) {
                if (!p || !p->m_isBall) continue;
                p->stopRotation(false, 0);
                if (!fromCheckpoint) p->setRotation(0.f);
            }
        }

        hacks::clearTrajectory();
        bot::onReset(this);
    }

    void levelComplete() {
        if (safeModeActive()) {
            m_isTestMode = true;
            m_fields->forcingSafeMode = true;
        }
        bot::onLevelComplete(this);
        PlayLayer::levelComplete();
    }

    void updateAttempts() {
        PlayLayer::updateAttempts();
        if (!m_attemptLabel) return;
        if (opt::hideAttempts.get()) {
            m_attemptLabel->setVisible(false);
        }
        else if (opt::customAttemptLabel.get()) {
            auto fmtStr = opt::attemptFormat.get();
            std::string text;
            auto pos = fmtStr.find("{}");
            if (pos != std::string::npos) {
                text = fmtStr.substr(0, pos) + std::to_string(m_attempts) + fmtStr.substr(pos + 2);
            }
            else {
                text = fmtStr;
            }
            m_attemptLabel->setString(text.c_str());
            m_fields->attemptLabelCustomized = true;
        }
    }

    void togglePracticeMode(bool practice) {
        if (opt::practiceMusic.get() || opt::musicUnlocker.get()) m_practiceMusicSync = true;
        PlayLayer::togglePracticeMode(practice);
        m_fields->checkpointStates.clear();
    }

    void storeCheckpoint(CheckpointObject* checkpoint) {
        PlayLayer::storeCheckpoint(checkpoint);
        if (opt::checkpointFix.get() && checkpoint) {
            m_fields->checkpointStates[checkpoint] = {snapshot(m_player1), snapshot(m_player2)};
        }
    }

    void loadFromCheckpoint(CheckpointObject* checkpoint) {
        PlayLayer::loadFromCheckpoint(checkpoint);
        if (!opt::checkpointFix.get() || !checkpoint) return;
        auto it = m_fields->checkpointStates.find(checkpoint);
        if (it == m_fields->checkpointStates.end()) return;
        restore(m_player1, it->second.first);
        restore(m_player2, it->second.second);
    }

    void removeCheckpoint(bool first) {
        // Drop the snapshot of the checkpoint that is about to be removed.
        if (m_checkpointArray && m_checkpointArray->count() > 0) {
            auto cp = static_cast<CheckpointObject*>(first ? m_checkpointArray->objectAtIndex(0) : m_checkpointArray->lastObject());
            m_fields->checkpointStates.erase(cp);
        }
        PlayLayer::removeCheckpoint(first);
    }

    bool shouldDrawDebugHitboxes() {
        bool vanilla = PlayLayer::shouldDrawDebugHitboxes();
        if (!opt::hitboxes.get()) return vanilla;
        if (opt::hitboxPracticeOnly.get() && !m_isPracticeMode) return vanilla;
        if (opt::hitboxesOnDeath.get()) {
            bool dead = (m_player1 && m_player1->m_isDead) || (m_player2 && m_player2->m_isDead);
            return vanilla || dead;
        }
        return true;
    }

    bool shouldDrawHitboxTrail() {
        if (opt::hitboxes.get() && opt::hitboxTrail.get()) return true;
        return PlayLayer::shouldDrawHitboxTrail();
    }

    bool shouldRecordHitboxTrail() {
        if (opt::hitboxes.get() && opt::hitboxTrail.get()) return true;
        return PlayLayer::shouldRecordHitboxTrail();
    }

    void updateTestModeLabel() {
        PlayLayer::updateTestModeLabel();
        auto f = m_fields.self();
        if (f->forcingSafeMode && !f->originalTestMode && m_statusLabel) {
            m_statusLabel->setString("Safe Mode");
            m_statusLabel->setVisible(true);
        }
    }

    void addObject(GameObject* object) {
        if (object) {
            if (opt::noGlow.get() || opt::layoutMode.get()) object->m_hasNoGlow = true;
            if (opt::noParticles.get()) object->m_hasNoParticles = true;
            // Layout mode: hide pure decoration, keep everything you can interact with.
            if (opt::layoutMode.get() && object->m_objectType == GameObjectType::Decoration) {
                object->m_isHide = true;
            }
        }
        PlayLayer::addObject(object);
    }

    void updateColor(
        ccColor3B& color, float fadeTime, int colorID, bool blending, float opacity, ccHSVValue& copyHSV,
        int colorIDToCopy, bool copyOpacity, EffectGameObject* callerObject, int unk1, int unk2
    ) {
        if (opt::layoutMode.get()) {
            switch (colorID) {
                case 1000: color = ccc3(40, 42, 48); break;            // BG
                case 1001: case 1009: color = ccc3(28, 30, 34); break; // ground
                case 1013: case 1014: color = ccc3(36, 38, 44); break; // middleground
                case 1002: color = ccc3(255, 255, 255); break;         // line
                case 1005: case 1006: break;                            // player colors
                default:
                    if (colorID > 0 && colorID < 1000) color = ccc3(255, 255, 255);
                    break;
            }
            blending = false;
        }
        PlayLayer::updateColor(color, fadeTime, colorID, blending, opacity, copyHSV, colorIDToCopy, copyOpacity, callerObject, unk1, unk2);
    }

    void onQuit() {
        bot::onQuit(this);
        hud::detach();
        hacks::releaseTrajectory(this);
        PlayLayer::onQuit();
    }
};

namespace iri::hacks {
    void placeCheckpoint() {
        auto pl = PlayLayer::get();
        if (!pl || !pl->m_isPracticeMode) return;
        pl->markCheckpoint();
    }

    void loadCheckpoint() {
        auto pl = PlayLayer::get();
        if (!pl) return;
        pl->resetLevel();
    }
}
