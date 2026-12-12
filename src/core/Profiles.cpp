#include "Profiles.hpp"

#include "Settings.hpp"
#include "../ui/Menu.hpp"
#include "../ui/Overlay.hpp"

#include <Geode/Geode.hpp>
#include <Geode/utils/file.hpp>
#include <asp/fs.hpp>

#include <algorithm>

using namespace geode::prelude;

namespace iri::profiles {

    static asp::fs::Path profileDir() {
        auto dir = Mod::get()->getSaveDir() / "profiles";
        (void)utils::file::createDirectoryAll(dir);
        return dir;
    }

    static std::string sanitize(std::string const& name) {
        std::string out;
        for (char c : name) {
            if (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == ' ') out.push_back(c);
        }
        while (!out.empty() && out.back() == ' ') out.pop_back();
        if (out.empty()) out = "Profile";
        return out;
    }

    static asp::fs::Path pathFor(std::string const& name) {
        return profileDir() / (sanitize(name) + ".json");
    }

    std::vector<std::string> list() {
        std::vector<std::string> out;
        auto files = utils::file::readDirectory(profileDir());
        if (!files) return out;
        for (auto const& path : files.unwrap()) {
            auto ext = path.extension();
            if (!ext || *ext != "json") continue;
            if (auto stem = path.stem()) out.emplace_back(*stem);
        }
        std::sort(out.begin(), out.end());
        return out;
    }

    Result<> save(std::string const& name) {
        auto json = serializeOptions();
        auto res = utils::file::writeStringSafe(pathFor(name), json.dump());
        if (!res) return Err(res.unwrapErr().toString());
        opt::activeProfile.set(sanitize(name));
        return Ok();
    }

    Result<> load(std::string const& name) {
        auto res = utils::file::readJson(pathFor(name));
        if (!res) return Err(res.unwrapErr());
        applyOptions(res.unwrap());
        opt::activeProfile.set(sanitize(name));
        return Ok();
    }

    Result<> rename(std::string const& from, std::string const& to) {
        auto target = pathFor(to);
        if (asp::fs::exists(target)) return Err("A profile with that name already exists");
        if (!asp::fs::rename(pathFor(from), target)) return Err("Rename failed");
        if (opt::activeProfile.get() == sanitize(from)) opt::activeProfile.set(sanitize(to));
        return Ok();
    }

    Result<> duplicate(std::string const& name) {
        std::string base = sanitize(name) + " copy";
        std::string candidate = base;
        for (int i = 2; asp::fs::exists(pathFor(candidate)); i++) candidate = fmt::format("{} {}", base, i);
        if (!asp::fs::copy(pathFor(name), pathFor(candidate))) return Err("Duplicate failed");
        return Ok();
    }

    Result<> remove(std::string const& name) {
        if (!asp::fs::removeFile(pathFor(name))) return Err("Delete failed");
        return Ok();
    }

    void resetDefaults() {
        resetAllOptions();
        opt::activeProfile.set("Default");
    }

    void applyPreset(std::string const& preset) {
        resetAllOptions();
        if (preset == "Legit") {
            opt::hudEnabled.set(true);
            opt::labelFps.set(true);
            opt::labelCps.set(true);
            opt::labelPercent.set(true);
            opt::checkpointFix.set(true);
            opt::practiceMusic.set(true);
        }
        else if (preset == "Showcase") {
            opt::noclip.set(true);
            opt::noclipAccuracyOverlay.set(false);
            opt::noclipFlash.set(false);
            opt::hidePlayer.set(false);
            opt::noRespawnFlash.set(true);
            opt::noDeathEffect.set(true);
            opt::hideAttempts.set(true);
            opt::hudEnabled.set(false);
            opt::safeMode.set(true);
        }
        else if (preset == "Bot/TAS") {
            opt::botEnabled.set(true);
            opt::botMode.set(0);
            opt::botDeltaAlign.set(true);
            opt::botCheckpointTruncate.set(true);
            opt::frameStepper.set(false);
            opt::autoCheckpoints.set(true);
            opt::hitboxes.set(true);
            opt::hitboxTrail.set(true);
            opt::labelFps.set(true);
            opt::labelPercent.set(true);
            opt::safeMode.set(true);
        }
        else if (preset == "Mobile") {
            opt::floatButtonMobile.set(true);
            opt::floatButtonAutoHide.set(true);
            opt::floatButtonSize.set(44.f);
            opt::quickActions.set(true);
            opt::menuScale.set(1.1f);
            opt::labelFps.set(true);
        }
        opt::activeProfile.set(preset);
    }

    static void refreshMenu() {
        if (auto menu = ui::IridiumMenu::get()) {
            menu->refreshStatus();
            menu->requestSettingsRebuild();
        }
    }

    void buildPanel(ui::PanelBuilder& b) {
        b.section("ACTIVE PROFILE");
        b.text(fmt::format("Current: {}", opt::activeProfile.get()), false);

        static std::string s_nameDraft;
        if (s_nameDraft.empty()) s_nameDraft = opt::activeProfile.get();
        b.input("Profile name", "My profile", s_nameDraft, [](std::string const& v) { s_nameDraft = v; });
        b.buttons({
            {"Save", [] {
                if (auto res = save(s_nameDraft)) ui::toast(fmt::format("Saved profile {}", s_nameDraft), 0);
                else ui::toast(fmt::format("Save failed: {}", res.unwrapErr()), 2);
                refreshMenu();
            }},
            {"Rename", [] {
                auto from = opt::activeProfile.get();
                if (auto res = rename(from, s_nameDraft)) ui::toast(fmt::format("Renamed to {}", s_nameDraft), 0);
                else ui::toast(fmt::format("Rename failed: {}", res.unwrapErr()), 2);
                refreshMenu();
            }},
            {"Reset", [] {
                resetDefaults();
                s_nameDraft = "Default";
                ui::toast("All options reset to defaults", 0);
                refreshMenu();
            }},
        }, 0);

        b.section("PRESETS");
        b.buttons({
            {"Legit", [] { applyPreset("Legit"); s_nameDraft = "Legit"; ui::toast("Preset: Legit", 0); refreshMenu(); }},
            {"Showcase", [] { applyPreset("Showcase"); s_nameDraft = "Showcase"; ui::toast("Preset: Showcase", 2); refreshMenu(); }},
            {"Bot/TAS", [] { applyPreset("Bot/TAS"); s_nameDraft = "Bot TAS"; ui::toast("Preset: Bot/TAS", 2); refreshMenu(); }},
            {"Mobile", [] { applyPreset("Mobile"); s_nameDraft = "Mobile"; ui::toast("Preset: Mobile", 0); refreshMenu(); }},
        });

        b.section("SAVED PROFILES");
        auto profiles = list();
        if (profiles.empty()) {
            b.text("No saved profiles yet. Type a name above and press Save.", true);
            return;
        }
        for (auto const& name : profiles) {
            b.listItem(
                name, "", name == opt::activeProfile.get(),
                [name] {
                    if (auto res = load(name)) ui::toast(fmt::format("Loaded profile {}", name), 0);
                    else ui::toast(fmt::format("Load failed: {}", res.unwrapErr()), 2);
                    s_nameDraft = name;
                    refreshMenu();
                },
                {
                    {ui::Icon::Plus, [name] {
                        if (auto res = duplicate(name)) ui::toast(fmt::format("Duplicated {}", name), 0);
                        else ui::toast(fmt::format("Duplicate failed: {}", res.unwrapErr()), 2);
                        refreshMenu();
                    }},
                    {ui::Icon::Trash, [name] {
                        auto popup = createQuickPopup(
                            "Delete profile",
                            fmt::format("Delete <cy>{}</c>? This cannot be undone.", name),
                            "Cancel", "Delete",
                            [name](FLAlertLayer*, bool confirm) {
                                if (!confirm) return;
                                if (remove(name)) ui::toast(fmt::format("Deleted {}", name), 0);
                                refreshMenu();
                            }
                        );
                        ui::IridiumMenu::suspendFor(popup);
                    }},
                }
            );
        }
    }
}
