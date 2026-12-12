// Iridium Menu entry point: option loading, keyboard shortcuts, mouse wheel,
// floating button lifecycle and live theme updates.

#include "core/Modules.hpp"
#include "core/Settings.hpp"
#include "core/State.hpp"
#include "hacks/Hacks.hpp"
#include "hud/Hud.hpp"
#include "ui/Menu.hpp"
#include "ui/Overlay.hpp"
#include "ui/Theme.hpp"

#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/utils/Keyboard.hpp>

using namespace geode::prelude;
using namespace iri;

namespace {
    bool s_rebuildQueued = false;

    bool isThemeOption(std::string const& id) {
        return id == "ui.theme" || id == "ui.glass-opacity" || id == "ui.accent" || id == "ui.scale" ||
            id == "ui.layout" || id == "ui.width" || id == "ui.height" ||
            id == "ui.column-width" || id == "ui.column-height";
    }

    bool isFloatOption(std::string const& id) {
        return id.rfind("float.", 0) == 0 && id != "float.x" && id != "float.y";
    }

    void queueMenuRebuild() {
        if (s_rebuildQueued) return;
        s_rebuildQueued = true;
        queueInMainThread([] {
            s_rebuildQueued = false;
            if (auto menu = ui::IridiumMenu::get()) menu->rebuildAll();
        });
    }

    bool isGameplayKey(enumKeyCodes key) {
        switch (key) {
            case enumKeyCodes::KEY_Space:
            case enumKeyCodes::KEY_Up:
            case enumKeyCodes::KEY_W:
            case enumKeyCodes::KEY_Left:
            case enumKeyCodes::KEY_Right:
            case enumKeyCodes::KEY_A:
            case enumKeyCodes::KEY_D:
            case enumKeyCodes::KEY_ArrowUp:
            case enumKeyCodes::KEY_ArrowLeft:
            case enumKeyCodes::KEY_ArrowRight:
                return true;
            default:
                return false;
        }
    }

    void toggleWithToast(OptBool& option, char const* name, int impactWhenOn) {
        option.set(!option.get());
        ui::toast(fmt::format("{} {}", name, option.get() ? "on" : "off"), option.get() ? impactWhenOn : 0);
        if (auto menu = ui::IridiumMenu::get()) {
            menu->refreshStatus();
            menu->rebuildGrid();
        }
    }

    ListenerResult onKey(enumKeyCodes key, KeyboardInputData& data) {
        using Action = KeyboardInputData::Action;
        int code = static_cast<int>(key);

        // Rebinding: the next pressed key becomes the binding (Escape clears).
        if (auto kb = ui::KeyButton::listeningButton()) {
            if (data.action == Action::Press) {
                kb->commitKey(key == enumKeyCodes::KEY_Escape ? 0 : code);
            }
            return ListenerResult::Stop;
        }

        bool menuOpen = ui::IridiumMenu::isOpen();
        bool typing = menuOpen && ui::IridiumMenu::get()->isTyping();

        // Frame stepper key (press + hold).
        if (code != 0 && code == opt::keyFrameStep.get() && opt::frameStepper.get() && PlayLayer::get() && !typing) {
            if (data.action == Action::Press) {
                hacks::requestFrameStep(1);
                state::stepKeyHeld = true;
            }
            else if (data.action == Action::Release) {
                state::stepKeyHeld = false;
            }
            return ListenerResult::Stop;
        }

        if (data.action == Action::Release) {
            return ListenerResult::Propagate;
        }

        if (data.action == Action::Press && code != 0 && code == opt::keyMenu.get() && !typing) {
            ui::IridiumMenu::toggle();
            return ListenerResult::Stop;
        }

        if (menuOpen) {
            if (typing) return ListenerResult::Propagate;
            if (key == enumKeyCodes::KEY_Escape && data.action == Action::Press) {
                ui::IridiumMenu::close();
                return ListenerResult::Stop;
            }
            // Don't let the game jump while the menu is focused.
            if (isGameplayKey(key)) return ListenerResult::Stop;
        }

        if (data.action != Action::Press || code == 0 || typing) return ListenerResult::Propagate;

        if (code == opt::keyNoclip.get()) {
            toggleWithToast(opt::noclip, "Noclip", 2);
            return ListenerResult::Stop;
        }
        if (code == opt::keySpeedhack.get()) {
            opt::speedhack.set(!opt::speedhack.get());
            ui::toast(fmt::format("Speedhack {} ({:.2f}x)", opt::speedhack.get() ? "on" : "off", opt::speedValue.get()), opt::speedhack.get() ? 2 : 0);
            if (auto menu = ui::IridiumMenu::get()) menu->refreshStatus();
            return ListenerResult::Stop;
        }
        if (code == opt::keyHitboxes.get()) {
            toggleWithToast(opt::hitboxes, "Hitboxes", 1);
            return ListenerResult::Stop;
        }
        if (code == opt::keySaveCheckpoint.get() && PlayLayer::get()) {
            hacks::placeCheckpoint();
            return ListenerResult::Stop;
        }
        if (code == opt::keyLoadCheckpoint.get() && PlayLayer::get()) {
            hacks::loadCheckpoint();
            return ListenerResult::Stop;
        }
        if (code == opt::keyToggleHud.get()) {
            state::hudHidden = !state::hudHidden;
            ui::toast(state::hudHidden ? "HUD hidden" : "HUD visible", 0);
            return ListenerResult::Stop;
        }
        return ListenerResult::Propagate;
    }
}

$on_mod(Loaded) {
    loadAllOptions();
    registerModules();
    ui::invalidateTheme();

    addOptionListener([](OptBase* opt) {
        auto const& id = opt->id();
        if (isThemeOption(id)) {
            ui::invalidateTheme();
            queueMenuRebuild();
        }
        if (isFloatOption(id)) {
            queueInMainThread([] { ui::FloatingButton::sync(); });
        }
    });

    KeyboardInputEvent().listen([](enumKeyCodes key, KeyboardInputData& data) {
        return onKey(key, data);
    }).leak();

    ScrollWheelEvent().listen([](double, double y) {
        if (!ui::IridiumMenu::isOpen()) return ListenerResult::Propagate;
        if (ui::IridiumMenu::get()->handleScroll(static_cast<float>(-y * 26.0))) return ListenerResult::Stop;
        return ListenerResult::Propagate;
    }).leak();
}

$on_game(TexturesLoaded) {
    // OverlayManager drops its children when textures reload.
    ui::FloatingButton::sync();
}
