#pragma once

// Data-driven module registry. The menu renders every module row and its
// settings sheet from these definitions, and search filters over them.

#include "Options.hpp"

#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace iri::ui {
    class PanelBuilder;
}

namespace iri {

    enum class Category : int {
        Global = 0,
        Level,
        Bypass,
        Player,
        Bot,
        Creator,
        Labels,
        Shortcuts,
        Interface,
        Count,
    };

    char const* categoryName(Category cat);

    // How a module affects gameplay; drives the status indicator.
    enum class Impact {
        Legit,     // pure utility / information
        Cosmetic,  // visual only
        Gameplay,  // changes gameplay or progress
    };

    struct SubOption {
        enum class Kind {
            Toggle,
            Slider,
            IntSlider,
            Choice,
            Color,
            Key,
            Text,
            Button,
            Presets,
            Note,
        };

        Kind kind = Kind::Toggle;
        std::string label;
        OptBool* boolOpt = nullptr;
        OptFloat* floatOpt = nullptr;
        OptInt* intOpt = nullptr;
        OptColor* colorOpt = nullptr;
        OptString* stringOpt = nullptr;
        float min = 0.f;
        float max = 1.f;
        float step = 0.f;
        std::string format = "{:.2f}";
        std::vector<std::string> choices;
        std::vector<std::pair<std::string, float>> presets;
        std::function<void()> action;
    };

    struct ModuleDef {
        std::string id;
        std::string name;
        std::string description;
        Category category = Category::Global;
        Impact impact = Impact::Legit;

        // Checkbox state. nullptr = row without a checkbox (action/panel rows).
        OptBool* toggle = nullptr;

        // Shortcut rows show a key-bind button instead of a gear.
        OptInt* inlineKey = nullptr;

        std::vector<SubOption> subs;

        // Optional fully custom settings sheet (macro manager, profiles, ...).
        std::function<void(ui::PanelBuilder&)> customPanel;

        // Invoked after the checkbox changes.
        std::function<void(bool)> onToggle;

        bool hasSettings() const { return !subs.empty() || static_cast<bool>(customPanel); }
        bool isActive() const { return toggle && toggle->get(); }
    };

    std::vector<ModuleDef>& modules();
    ModuleDef* findModule(std::string const& id);
    void registerModules();

    // Status indicator: Legit (green), Cosmetic (yellow), Gameplay (red).
    Impact currentStatus();

    // True when any module that changes gameplay is active.
    bool gameplayModifiersActive();

    // True when progress must not be saved (Safe Mode or Auto Safe Mode).
    bool safeModeActive();

    // Sub-option builders.
    namespace sub {
        SubOption toggle(std::string label, OptBool& opt);
        SubOption slider(std::string label, OptFloat& opt, float min, float max, float step = 0.f, std::string format = "{:.2f}");
        SubOption intSlider(std::string label, OptInt& opt, int min, int max, std::string format = "{}");
        SubOption choice(std::string label, OptInt& opt, std::vector<std::string> choices);
        SubOption color(std::string label, OptColor& opt);
        SubOption key(std::string label, OptInt& opt);
        SubOption text(std::string label, OptString& opt);
        SubOption button(std::string label, std::function<void()> action);
        SubOption presets(std::string label, OptFloat& opt, std::vector<std::pair<std::string, float>> values);
        SubOption note(std::string text);
    }
}
