// Speedhack (+ audio pitch sync), FPS bypass and frame-rate measurement.

#include "../core/Modules.hpp"
#include "../core/Settings.hpp"
#include "../core/State.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/fmod/fmod.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace iri::hacks {

    static float s_currentSpeed = 1.f;
    static float s_appliedPitch = 1.f;
    static double s_fpsCheckTimer = 0.0;
    static double s_originalInterval = -1.0;
    static bool s_fpsApplied = false;

    float targetSpeed() {
        if (!opt::speedhack.get()) return 1.f;
        return std::clamp(opt::speedValue.get(), 0.05f, 10.f);
    }

    float currentSpeed() {
        return s_currentSpeed;
    }

    static void applyPitch(float pitch) {
        auto engine = FMODAudioEngine::sharedEngine();
        if (!engine || !engine->m_globalChannel) return;
        if (std::fabs(pitch - s_appliedPitch) < 0.0005f) return;
        engine->m_globalChannel->setPitch(pitch);
        s_appliedPitch = pitch;
    }

    static void applyFpsBypass(double realDt) {
        s_fpsCheckTimer += realDt;
        if (s_fpsCheckTimer < 0.5) return;
        s_fpsCheckTimer = 0.0;

        auto director = CCDirector::sharedDirector();
        if (opt::fpsBypass.get()) {
            int fps = std::clamp(opt::fpsTarget.get(), 15, 1000);
            double wanted = 1.0 / static_cast<double>(fps);
            if (!s_fpsApplied) {
                s_originalInterval = director->getAnimationInterval();
                s_fpsApplied = true;
            }
            if (std::fabs(director->getAnimationInterval() - wanted) > 1e-7) {
                director->setAnimationInterval(wanted);
            }
        }
        else if (s_fpsApplied) {
            s_fpsApplied = false;
            // Let GD re-apply its own (custom FPS / vsync) setting.
            if (auto gm = GameManager::get()) gm->updateCustomFPS();
            else if (s_originalInterval > 0) director->setAnimationInterval(s_originalInterval);
        }
    }
}

using namespace iri;

class $modify(IriScheduler, CCScheduler) {
    void update(float dt) {
        // Real-time bookkeeping happens before scaling.
        state::sessionTime += dt;
        if (dt > 0.f) {
            float instFps = 1.f / dt;
            state::fps = state::fps * 0.9f + instFps * 0.1f;
        }
        hacks::applyFpsBypass(dt);

        float target = hacks::targetSpeed();
        if (opt::speedStepMode.get() == 1) {
            // Smooth: ease towards the target speed.
            hacks::s_currentSpeed += (target - hacks::s_currentSpeed) * std::min(1.f, dt * 6.f);
            if (std::fabs(target - hacks::s_currentSpeed) < 0.001f) hacks::s_currentSpeed = target;
        }
        else {
            hacks::s_currentSpeed = target;
        }

        float pitch = (opt::speedhack.get() && opt::speedAudio.get()) ? hacks::s_currentSpeed : 1.f;
        hacks::applyPitch(pitch);

        CCScheduler::update(dt * hacks::s_currentSpeed);
    }
};
