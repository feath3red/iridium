#include "Bot.hpp"

#include "../core/Settings.hpp"
#include "../core/State.hpp"
#include "../ui/Menu.hpp"
#include "../ui/Overlay.hpp"

#include <Geode/Geode.hpp>
#include <Geode/utils/file.hpp>
#include <asp/fs.hpp>

#include <algorithm>
#include <cstring>

using namespace geode::prelude;

namespace iri::bot {

    static Macro s_macro;
    static size_t s_playIndex = 0;
    static bool s_held[2][4] = {};  // [player][button] currently held by the recording

    // ---------------------------------------------------------------- state

    Mode mode() {
        if (!opt::botEnabled.get()) return Mode::Off;
        return opt::botMode.get() == 1 ? Mode::Playback : Mode::Record;
    }

    bool isRecording() {
        return mode() == Mode::Record && PlayLayer::get();
    }

    bool isPlayingBack() {
        return mode() == Mode::Playback && PlayLayer::get();
    }

    Macro& current() {
        return s_macro;
    }

    uint32_t currentFrame(GJBaseGameLayer* layer) {
        return layer ? layer->m_gameState.m_currentProgress : 0;
    }

    void clear() {
        s_macro.inputs.clear();
        s_playIndex = 0;
        std::memset(s_held, 0, sizeof(s_held));
    }

    static void seekPlayback(uint32_t frame) {
        s_playIndex = 0;
        while (s_playIndex < s_macro.inputs.size() && s_macro.inputs[s_playIndex].frame < frame) {
            s_playIndex++;
        }
    }

    // ---------------------------------------------------------------- hooks

    void onLevelStart(PlayLayer* layer) {
        std::memset(s_held, 0, sizeof(s_held));
        s_playIndex = 0;
        if (!layer || !layer->m_level) return;
        int levelID = layer->m_level->m_levelID.value();

        if (opt::botEnabled.get() && opt::botAutoLoad.get()) {
            // Prefer a macro named after the level ID, then the configured name.
            std::string byId = std::to_string(levelID);
            if (load(byId)) {
                ui::toast(fmt::format("Loaded macro {}", byId), 1);
            }
            else if (load(opt::botMacroName.get())) {
                ui::toast(fmt::format("Loaded macro {}", opt::botMacroName.get()), 1);
            }
        }

        if (mode() == Mode::Record) {
            clear();
            s_macro.levelID = levelID;
            s_macro.name = opt::botMacroName.get();
        }
    }

    void onReset(PlayLayer* layer) {
        if (!layer) return;
        uint32_t frame = currentFrame(layer);
        auto m = mode();
        if (m == Mode::Record) {
            bool keepPrefix = layer->m_isPracticeMode && opt::botCheckpointTruncate.get() && frame > 0;
            if (keepPrefix) {
                // Truncate everything after the checkpoint, then append from here.
                auto& in = s_macro.inputs;
                in.erase(std::remove_if(in.begin(), in.end(), [frame](Input const& i) { return i.frame >= frame; }), in.end());
                // Rebuild held state from the remaining inputs and release anything still held.
                std::memset(s_held, 0, sizeof(s_held));
                for (auto const& i : in) s_held[i.player2 ? 1 : 0][std::min<int>(i.button, 3)] = i.down;
                for (int p = 0; p < 2; p++) {
                    for (int b = 1; b <= 3; b++) {
                        if (s_held[p][b]) {
                            in.push_back(Input {frame, static_cast<uint8_t>(b), false, p == 1});
                            s_held[p][b] = false;
                        }
                    }
                }
            }
            else {
                clear();
                s_macro.levelID = layer->m_level ? layer->m_level->m_levelID.value() : 0;
                s_macro.name = opt::botMacroName.get();
            }
        }
        else if (m == Mode::Playback) {
            seekPlayback(frame);
        }
    }

    void onInput(GJBaseGameLayer* layer, bool down, int button, bool player1) {
        if (mode() != Mode::Record || !PlayLayer::get()) return;
        if (button != 1 && !opt::botPlatformerInputs.get()) return;
        if (!player1 && !opt::botPlatformerInputs.get() && !layer->m_gameState.m_isDualMode) return;
        uint32_t frame = currentFrame(layer);
        int b = std::clamp(button, 1, 3);
        int p = player1 ? 0 : 1;
        if (s_held[p][b] == down) return;  // de-duplicate repeated states
        s_held[p][b] = down;
        auto& in = s_macro.inputs;
        Input input {frame, static_cast<uint8_t>(b), down, !player1};
        // Keep the list sorted by frame (inputs normally arrive in order).
        if (in.empty() || in.back().frame <= frame) {
            in.push_back(input);
        }
        else {
            auto it = std::upper_bound(in.begin(), in.end(), frame, [](uint32_t f, Input const& i) { return f < i.frame; });
            in.insert(it, input);
        }
    }

    void onProcessCommands(GJBaseGameLayer* layer) {
        if (mode() != Mode::Playback) return;
        uint32_t frame = currentFrame(layer);
        auto const& in = s_macro.inputs;
        while (s_playIndex < in.size() && in[s_playIndex].frame <= frame) {
            auto const& i = in[s_playIndex++];
            state::injectingInput = true;
            layer->handleButton(i.down, i.button, !i.player2);
            state::injectingInput = false;
        }
    }

    void onLevelComplete(PlayLayer* layer) {
        if (mode() != Mode::Record || s_macro.inputs.empty()) return;
        std::string name = opt::botMacroName.get();
        if (name.empty() && layer && layer->m_level) name = std::to_string(layer->m_level->m_levelID.value());
        if (auto res = save(name)) {
            ui::toast(fmt::format("Macro saved: {} ({} inputs)", name, s_macro.inputs.size()), 0);
        }
        else {
            ui::toast(fmt::format("Macro save failed: {}", res.unwrapErr()), 2);
        }
    }

    void onQuit(PlayLayer*) {
        std::memset(s_held, 0, sizeof(s_held));
    }

    // ---------------------------------------------------------------- storage

    static asp::fs::Path macroDir() {
        auto dir = Mod::get()->getSaveDir() / "macros";
        (void)utils::file::createDirectoryAll(dir);
        return dir;
    }

    static std::string sanitize(std::string name) {
        std::string out;
        for (char c : name) {
            if (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == ' ' || c == '.') out.push_back(c);
        }
        while (!out.empty() && (out.back() == ' ' || out.back() == '.')) out.pop_back();
        if (out.empty()) out = "macro";
        return out;
    }

    static asp::fs::Path macroPath(std::string const& name) {
        return macroDir() / (sanitize(name) + ".iridium");
    }

    template <class T>
    static void put(std::vector<uint8_t>& buf, T value) {
        uint8_t bytes[sizeof(T)];
        std::memcpy(bytes, &value, sizeof(T));
        buf.insert(buf.end(), bytes, bytes + sizeof(T));
    }

    template <class T>
    static bool get(std::vector<uint8_t> const& buf, size_t& pos, T& out) {
        if (pos + sizeof(T) > buf.size()) return false;
        std::memcpy(&out, buf.data() + pos, sizeof(T));
        pos += sizeof(T);
        return true;
    }

    // .iridium binary format (little endian):
    //   "IRDM" | u16 version | u16 flags | f32 tps | i32 levelID | u32 nameLen | name
    //   u32 count | count * (u32 frame | u8 packed[button:4 | down:1 | player2:1])
    static std::vector<uint8_t> serialize(Macro const& m) {
        std::vector<uint8_t> buf;
        buf.reserve(32 + m.inputs.size() * 5);
        buf.insert(buf.end(), {'I', 'R', 'D', 'M'});
        put<uint16_t>(buf, 1);
        put<uint16_t>(buf, 0);
        put<float>(buf, m.tps);
        put<int32_t>(buf, m.levelID);
        put<uint32_t>(buf, static_cast<uint32_t>(m.name.size()));
        buf.insert(buf.end(), m.name.begin(), m.name.end());
        put<uint32_t>(buf, static_cast<uint32_t>(m.inputs.size()));
        for (auto const& i : m.inputs) {
            put<uint32_t>(buf, i.frame);
            uint8_t packed = static_cast<uint8_t>((i.button & 0x0F) | (i.down ? 0x10 : 0) | (i.player2 ? 0x20 : 0));
            put<uint8_t>(buf, packed);
        }
        return buf;
    }

    static Result<Macro> deserialize(std::vector<uint8_t> const& buf) {
        if (buf.size() < 4 || std::memcmp(buf.data(), "IRDM", 4) != 0) return Err("Not an .iridium macro");
        size_t pos = 4;
        uint16_t version = 0, flags = 0;
        Macro m;
        uint32_t nameLen = 0, count = 0;
        if (!get(buf, pos, version) || version != 1) return Err("Unsupported macro version");
        if (!get(buf, pos, flags) || !get(buf, pos, m.tps) || !get(buf, pos, m.levelID) || !get(buf, pos, nameLen)) {
            return Err("Corrupted macro header");
        }
        if (pos + nameLen > buf.size()) return Err("Corrupted macro name");
        m.name.assign(reinterpret_cast<char const*>(buf.data() + pos), nameLen);
        pos += nameLen;
        if (!get(buf, pos, count)) return Err("Corrupted macro body");
        if (count > (buf.size() - pos) / 5) return Err("Corrupted macro inputs");
        m.inputs.reserve(count);
        for (uint32_t k = 0; k < count; k++) {
            Input i;
            uint8_t packed = 0;
            get(buf, pos, i.frame);
            get(buf, pos, packed);
            i.button = static_cast<uint8_t>(std::clamp(packed & 0x0F, 1, 3));
            i.down = (packed & 0x10) != 0;
            i.player2 = (packed & 0x20) != 0;
            m.inputs.push_back(i);
        }
        std::stable_sort(m.inputs.begin(), m.inputs.end(), [](Input const& a, Input const& b) { return a.frame < b.frame; });
        if (m.tps <= 0) m.tps = 240.f;
        return Ok(std::move(m));
    }

    Result<> save(std::string const& name) {
        s_macro.name = sanitize(name);
        auto data = serialize(s_macro);
        auto res = utils::file::writeBinarySafe(macroPath(name), data);
        if (!res) return Err(res.unwrapErr().toString());
        return Ok();
    }

    Result<> load(std::string const& name) {
        auto path = macroPath(name);
        if (!asp::fs::exists(path)) return Err("Macro not found");
        auto data = utils::file::readBinary(path);
        if (!data) return Err(data.unwrapErr().toString());
        auto bytes = std::move(data).unwrap();
        GEODE_UNWRAP_INTO(auto macro, deserialize(std::vector<uint8_t>(bytes.begin(), bytes.end())));
        s_macro = std::move(macro);
        s_macro.name = sanitize(name);
        s_playIndex = 0;
        std::memset(s_held, 0, sizeof(s_held));
        if (auto pl = PlayLayer::get()) seekPlayback(currentFrame(pl));
        return Ok();
    }

    Result<> remove(std::string const& name) {
        auto res = asp::fs::removeFile(macroPath(name));
        if (!res) return Err("Could not delete macro");
        return Ok();
    }

    std::vector<MacroInfo> list() {
        std::vector<MacroInfo> out;
        auto files = utils::file::readDirectory(macroDir());
        if (!files) return out;
        for (auto const& path : files.unwrap()) {
            auto ext = path.extension();
            if (!ext || *ext != "iridium") continue;
            auto stem = path.stem();
            if (!stem) continue;
            MacroInfo info;
            info.name = std::string(*stem);
            if (auto data = utils::file::readBinary(path)) {
                auto bytes = std::move(data).unwrap();
                if (auto m = deserialize(std::vector<uint8_t>(bytes.begin(), bytes.end()))) {
                    auto macro = std::move(m).unwrap();
                    info.inputs = macro.inputs.size();
                    info.duration = macro.durationSeconds();
                    info.levelID = macro.levelID;
                }
            }
            out.push_back(std::move(info));
        }
        std::sort(out.begin(), out.end(), [](MacroInfo const& a, MacroInfo const& b) { return a.name < b.name; });
        return out;
    }

    // ---------------------------------------------------------------- UI

    void buildManagerPanel(ui::PanelBuilder& b) {
        b.section("CURRENT MACRO");
        b.text(fmt::format(
            "{} - {} inputs - {:.2f}s - level {}",
            s_macro.name.empty() ? std::string("(unsaved)") : s_macro.name,
            s_macro.inputs.size(), s_macro.durationSeconds(), s_macro.levelID
        ), false);
        b.input("Name", "macro name", opt::botMacroName.get(), [](std::string const& v) { opt::botMacroName.set(v); });
        b.buttons({
            {"Save", [] {
                auto name = opt::botMacroName.get();
                if (auto res = save(name)) ui::toast(fmt::format("Saved {}", name), 0);
                else ui::toast(fmt::format("Save failed: {}", res.unwrapErr()), 2);
                if (auto menu = ui::IridiumMenu::get()) menu->requestSettingsRebuild();
            }},
            {"Load", [] {
                auto name = opt::botMacroName.get();
                if (auto res = load(name)) ui::toast(fmt::format("Loaded {} ({} inputs)", name, s_macro.inputs.size()), 1);
                else ui::toast(fmt::format("Load failed: {}", res.unwrapErr()), 2);
                if (auto menu = ui::IridiumMenu::get()) menu->requestSettingsRebuild();
            }},
            {"Clear", [] {
                clear();
                ui::toast("Macro cleared", 0);
                if (auto menu = ui::IridiumMenu::get()) menu->requestSettingsRebuild();
            }},
        }, 0);

        b.section("SAVED MACROS");
        auto macros = list();
        if (macros.empty()) {
            b.text("No macros yet. Record a run with the Replay Bot set to Record, then Save.", true);
            return;
        }
        for (auto const& info : macros) {
            auto name = info.name;
            b.listItem(
                name,
                fmt::format("{} inputs - {:.2f}s - level {}", info.inputs, info.duration, info.levelID),
                name == s_macro.name,
                [name] {
                    opt::botMacroName.set(name);
                    if (auto res = load(name)) ui::toast(fmt::format("Loaded {}", name), 1);
                    else ui::toast(fmt::format("Load failed: {}", res.unwrapErr()), 2);
                    if (auto menu = ui::IridiumMenu::get()) menu->requestSettingsRebuild();
                },
                {
                    {ui::Icon::Play, [name] {
                        opt::botMacroName.set(name);
                        if (load(name)) {
                            opt::botEnabled.set(true);
                            opt::botMode.set(1);
                            ui::toast(fmt::format("Playback armed: {}", name), 2);
                        }
                        if (auto menu = ui::IridiumMenu::get()) {
                            menu->refreshStatus();
                            menu->requestSettingsRebuild();
                        }
                    }},
                    {ui::Icon::Trash, [name] {
                        auto popup = createQuickPopup(
                            "Delete macro",
                            fmt::format("Delete <cy>{}</c>? This cannot be undone.", name),
                            "Cancel", "Delete",
                            [name](FLAlertLayer*, bool confirm) {
                                if (!confirm) return;
                                if (remove(name)) ui::toast(fmt::format("Deleted {}", name), 0);
                                if (auto menu = ui::IridiumMenu::get()) menu->requestSettingsRebuild();
                            }
                        );
                        ui::IridiumMenu::suspendFor(popup);
                    }},
                }
            );
        }
    }
}
