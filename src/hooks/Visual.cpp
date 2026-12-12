// Misc visual hooks: transparent pause menu, no pulse, no shaders,
// and re-attaching the floating button when menus are created.

#include "../core/Settings.hpp"
#include "../hud/Hud.hpp"
#include "../ui/Overlay.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/ShaderLayer.hpp>

using namespace geode::prelude;
using namespace iri;

class $modify(IriPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        hud::onPause();
        if (opt::transparentPause.get()) {
            this->setOpacity(0);
            if (auto bg = this->getChildByID("background")) bg->setVisible(false);
        }
    }
};

class $modify(IriAudioEngine, FMODAudioEngine) {
    void update(float dt) {
        FMODAudioEngine::update(dt);
        if (opt::noPulse.get() && PlayLayer::get()) {
            m_pulse1 = 0.f;
            m_pulse2 = 0.f;
            m_pulse3 = 0.f;
        }
    }
};

class $modify(IriShaderLayer, ShaderLayer) {
    void visit() {
        if (opt::noShaders.get() && PlayLayer::get()) {
            this->resetAllShaders();
        }
        ShaderLayer::visit();
    }
};

class $modify(IriMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        // OverlayManager may have been cleared (texture reload): make sure the button exists.
        ui::FloatingButton::sync();
        return true;
    }
};
