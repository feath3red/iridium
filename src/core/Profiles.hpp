#pragma once

// Profile / config manager: JSON snapshots of all options stored in
// Mod::get()->getSaveDir()/profiles/<name>.json, plus built-in presets.

#include <Geode/Result.hpp>

#include <string>
#include <vector>

namespace iri::ui {
    class PanelBuilder;
}

namespace iri::profiles {
    std::vector<std::string> list();
    geode::Result<> save(std::string const& name);
    geode::Result<> load(std::string const& name);
    geode::Result<> rename(std::string const& from, std::string const& to);
    geode::Result<> duplicate(std::string const& name);
    geode::Result<> remove(std::string const& name);

    // Built-in presets: "Legit", "Showcase", "Bot/TAS", "Mobile".
    void applyPreset(std::string const& preset);
    void resetDefaults();

    void buildPanel(ui::PanelBuilder& builder);
}
