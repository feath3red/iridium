#pragma once

// Iridium Replay Bot: frame-accurate (240 tps) input recorder & player.

#include <Geode/Geode.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace iri::ui {
    class PanelBuilder;
}

namespace iri::bot {

    struct Input {
        uint32_t frame = 0;
        uint8_t button = 1;   // 1 jump, 2 left, 3 right
        bool down = false;
        bool player2 = false;
    };

    struct Macro {
        std::string name;
        int levelID = 0;
        float tps = 240.f;
        std::vector<Input> inputs;

        uint32_t lastFrame() const { return inputs.empty() ? 0 : inputs.back().frame; }
        double durationSeconds() const { return lastFrame() / static_cast<double>(tps); }
    };

    struct MacroInfo {
        std::string name;
        size_t inputs = 0;
        double duration = 0;
        int levelID = 0;
    };

    enum class Mode { Off, Record, Playback };

    Mode mode();
    bool isRecording();
    bool isPlayingBack();
    Macro& current();

    uint32_t currentFrame(GJBaseGameLayer* layer);

    // Hooks.
    void onLevelStart(PlayLayer* layer);
    void onReset(PlayLayer* layer);
    void onInput(GJBaseGameLayer* layer, bool down, int button, bool player1);
    void onProcessCommands(GJBaseGameLayer* layer);
    void onLevelComplete(PlayLayer* layer);
    void onQuit(PlayLayer* layer);

    // Storage (Mod::get()->getSaveDir()/macros/<name>.iridium).
    geode::Result<> save(std::string const& name);
    geode::Result<> load(std::string const& name);
    geode::Result<> remove(std::string const& name);
    std::vector<MacroInfo> list();
    void clear();

    void buildManagerPanel(ui::PanelBuilder& builder);
}
