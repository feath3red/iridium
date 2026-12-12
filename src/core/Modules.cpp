#include "Modules.hpp"

#include "Profiles.hpp"
#include "Settings.hpp"
#include "../bot/Bot.hpp"
#include "../hacks/Hacks.hpp"
#include "../hud/Hud.hpp"
#include "../ui/Menu.hpp"
#include "../ui/Overlay.hpp"
#include "../ui/Theme.hpp"

#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace iri {

    char const* categoryName(Category cat) {
        switch (cat) {
            case Category::Global: return "Global";
            case Category::Level: return "Level";
            case Category::Bypass: return "Bypass";
            case Category::Player: return "Player";
            case Category::Bot: return "Bot";
            case Category::Creator: return "Creator";
            case Category::Labels: return "Labels";
            case Category::Shortcuts: return "Shortcuts";
            case Category::Interface: return "Interface";
            default: return "";
        }
    }

    std::vector<ModuleDef>& modules() {
        static std::vector<ModuleDef> list;
        return list;
    }

    ModuleDef* findModule(std::string const& id) {
        for (auto& m : modules()) {
            if (m.id == id) return &m;
        }
        return nullptr;
    }

    bool gameplayModifiersActive() {
        for (auto const& m : modules()) {
            if (m.impact == Impact::Gameplay && m.isActive()) return true;
        }
        return false;
    }

    bool safeModeActive() {
        if (opt::safeMode.get()) return true;
        return opt::autoSafeMode.get() && gameplayModifiersActive();
    }

    Impact currentStatus() {
        bool cosmetic = false;
        for (auto const& m : modules()) {
            if (!m.isActive()) continue;
            if (m.impact == Impact::Gameplay) return Impact::Gameplay;
            if (m.impact == Impact::Cosmetic) cosmetic = true;
        }
        return cosmetic ? Impact::Cosmetic : Impact::Legit;
    }

    namespace sub {
        SubOption toggle(std::string label, OptBool& opt) {
            SubOption s;
            s.kind = SubOption::Kind::Toggle;
            s.label = std::move(label);
            s.boolOpt = &opt;
            return s;
        }
        SubOption slider(std::string label, OptFloat& opt, float min, float max, float step, std::string format) {
            SubOption s;
            s.kind = SubOption::Kind::Slider;
            s.label = std::move(label);
            s.floatOpt = &opt;
            s.min = min;
            s.max = max;
            s.step = step;
            s.format = std::move(format);
            return s;
        }
        SubOption intSlider(std::string label, OptInt& opt, int min, int max, std::string format) {
            SubOption s;
            s.kind = SubOption::Kind::IntSlider;
            s.label = std::move(label);
            s.intOpt = &opt;
            s.min = static_cast<float>(min);
            s.max = static_cast<float>(max);
            s.step = 1.f;
            s.format = std::move(format);
            return s;
        }
        SubOption choice(std::string label, OptInt& opt, std::vector<std::string> choices) {
            SubOption s;
            s.kind = SubOption::Kind::Choice;
            s.label = std::move(label);
            s.intOpt = &opt;
            s.choices = std::move(choices);
            return s;
        }
        SubOption color(std::string label, OptColor& opt) {
            SubOption s;
            s.kind = SubOption::Kind::Color;
            s.label = std::move(label);
            s.colorOpt = &opt;
            return s;
        }
        SubOption key(std::string label, OptInt& opt) {
            SubOption s;
            s.kind = SubOption::Kind::Key;
            s.label = std::move(label);
            s.intOpt = &opt;
            return s;
        }
        SubOption text(std::string label, OptString& opt) {
            SubOption s;
            s.kind = SubOption::Kind::Text;
            s.label = std::move(label);
            s.stringOpt = &opt;
            return s;
        }
        SubOption button(std::string label, std::function<void()> action) {
            SubOption s;
            s.kind = SubOption::Kind::Button;
            s.label = std::move(label);
            s.action = std::move(action);
            return s;
        }
        SubOption presets(std::string label, OptFloat& opt, std::vector<std::pair<std::string, float>> values) {
            SubOption s;
            s.kind = SubOption::Kind::Presets;
            s.label = std::move(label);
            s.floatOpt = &opt;
            s.presets = std::move(values);
            return s;
        }
        SubOption note(std::string text) {
            SubOption s;
            s.kind = SubOption::Kind::Note;
            s.label = std::move(text);
            return s;
        }
    }

    // Small builder to keep the registry readable.
    struct Def {
        ModuleDef m;
        Def(Category cat, std::string id, std::string name, Impact impact, std::string desc) {
            m.category = cat;
            m.id = std::move(id);
            m.name = std::move(name);
            m.impact = impact;
            m.description = std::move(desc);
        }
        Def& toggle(OptBool& o) { m.toggle = &o; return *this; }
        Def& key(OptInt& o) { m.inlineKey = &o; return *this; }
        Def& subs(std::vector<SubOption> s) { m.subs = std::move(s); return *this; }
        Def& panel(std::function<void(ui::PanelBuilder&)> p) { m.customPanel = std::move(p); return *this; }
        Def& onToggle(std::function<void(bool)> f) { m.onToggle = std::move(f); return *this; }
        void add() { modules().push_back(std::move(m)); }
    };

    void registerModules() {
        auto& list = modules();
        if (!list.empty()) return;
        using C = Category;
        using I = Impact;

        // ===================================================== Global
        Def(C::Global, "speedhack", "Speedhack", I::Gameplay,
            "Changes the game speed from 0.05x to 10x. Audio pitch can follow the speed.")
            .toggle(opt::speedhack)
            .subs({
                sub::slider("Multiplier", opt::speedValue, 0.05f, 10.f, 0.05f),
                sub::presets("Presets", opt::speedValue, {{"0.25x", 0.25f}, {"0.5x", 0.5f}, {"1x", 1.f}, {"1.5x", 1.5f}, {"2x", 2.f}}),
                sub::toggle("Audio pitch sync", opt::speedAudio),
                sub::choice("Step mode", opt::speedStepMode, {"Classic", "Smooth"}),
            }).add();
        Def(C::Global, "safe-mode", "Safe Mode", I::Legit,
            "Prevents any progress, stars or completions from being saved.")
            .toggle(opt::safeMode).add();
        Def(C::Global, "auto-safe-mode", "Auto Safe Mode", I::Legit,
            "Automatically enables Safe Mode while any gameplay-altering module is active.")
            .toggle(opt::autoSafeMode).add();
        Def(C::Global, "fps-bypass", "FPS Bypass", I::Legit,
            "Unlocks the frame rate cap and sets a custom target FPS.")
            .toggle(opt::fpsBypass)
            .subs({sub::intSlider("Target FPS", opt::fpsTarget, 30, 1000)}).add();
        Def(C::Global, "practice-music", "Practice Music Sync", I::Legit,
            "Plays the real level song in practice mode, synced to your position.")
            .toggle(opt::practiceMusic).add();
        Def(C::Global, "instant-respawn", "Instant Respawn", I::Legit,
            "Respawns right after dying instead of waiting a second.")
            .toggle(opt::instantRespawn)
            .subs({sub::intSlider("Delay (ms)", opt::respawnDelayMs, 0, 2000)}).add();
        Def(C::Global, "auto-checkpoints", "Auto Practice Checkpoints", I::Legit,
            "Places practice checkpoints automatically while you are grounded.")
            .toggle(opt::autoCheckpoints)
            .subs({sub::slider("Interval (s)", opt::autoCheckpointInterval, 0.2f, 10.f, 0.1f)}).add();
        Def(C::Global, "checkpoint-fix", "Smart Checkpoint Fix", I::Legit,
            "Restores exact player velocity and rotation when respawning at a practice checkpoint.")
            .toggle(opt::checkpointFix).add();

        // ===================================================== Level
        Def(C::Level, "hitboxes", "Show Hitboxes", I::Cosmetic,
            "Draws 2.2091-accurate hazard, solid, slope, portal and player hitboxes.")
            .toggle(opt::hitboxes)
            .subs({
                sub::toggle("Only on death", opt::hitboxesOnDeath),
                sub::toggle("Trail hitboxes", opt::hitboxTrail),
                sub::slider("Fill opacity", opt::hitboxFill, 0.f, 1.f, 0.05f),
                sub::slider("Line thickness", opt::hitboxThickness, 0.25f, 4.f, 0.05f),
                sub::toggle("Practice mode only", opt::hitboxPracticeOnly),
                sub::toggle("Show in editor", opt::hitboxEditor),
            }).add();
        Def(C::Level, "trajectory", "Show Trajectory", I::Cosmetic,
            "Predicts your path for both holding and releasing, for every gamemode.")
            .toggle(opt::trajectory)
            .subs({sub::intSlider("Length (ticks)", opt::trajectoryLength, 30, 720)}).add();
        Def(C::Level, "layout-mode", "Layout Mode", I::Cosmetic,
            "Hides decoration and recolors the level into clean blocks and spikes. Applies on level load.")
            .toggle(opt::layoutMode).add();
        Def(C::Level, "always-trail", "Always Show Trail", I::Cosmetic,
            "Keeps the player trail visible at all times.")
            .toggle(opt::alwaysShowTrail).add();
        Def(C::Level, "no-trail", "No Trail", I::Cosmetic,
            "Hides the player trail completely.")
            .toggle(opt::noTrail).add();
        Def(C::Level, "wave-trail", "Custom Wave Trail", I::Cosmetic,
            "Customizes the wave trail: solid, size and static/rainbow/gradient color.")
            .toggle(opt::customWaveTrail)
            .subs({
                sub::toggle("Solid trail", opt::waveTrailSolid),
                sub::slider("Size multiplier", opt::waveTrailSize, 0.2f, 4.f, 0.05f),
                sub::choice("Color", opt::waveTrailColorMode, {"Static", "Rainbow", "Gradient"}),
                sub::color("Primary color", opt::waveTrailColor),
                sub::color("Gradient color", opt::waveTrailColor2),
            }).add();
        Def(C::Level, "ghost-trail", "Force / No Ghost Trail", I::Cosmetic,
            "Overrides the ghost trail effect: always on, or never.")
            .toggle(opt::ghostOverride)
            .subs({sub::choice("Mode", opt::ghostMode, {"Force ghost", "No ghost"})}).add();
        Def(C::Level, "no-pulse", "No Pulse", I::Cosmetic,
            "Stops objects from pulsing to the music.")
            .toggle(opt::noPulse).add();
        Def(C::Level, "wave-pulse", "Custom Wave Pulse", I::Cosmetic,
            "Scales the wave trail pulse.")
            .toggle(opt::customWavePulse)
            .subs({sub::slider("Pulse scale", opt::wavePulseScale, 0.f, 3.f, 0.05f)}).add();
        Def(C::Level, "no-death-effect", "No Death Effect", I::Cosmetic,
            "Removes the death explosion.")
            .toggle(opt::noDeathEffect).add();
        Def(C::Level, "no-respawn-flash", "No Respawn Flash", I::Cosmetic,
            "Removes the flash when the player respawns.")
            .toggle(opt::noRespawnFlash).add();
        Def(C::Level, "no-particles", "No Particle Effects", I::Cosmetic,
            "Hides player, object and spawned particles.")
            .toggle(opt::noParticles).add();
        Def(C::Level, "no-shaders", "No Shaders (2.2 Post-FX)", I::Cosmetic,
            "Disables shader triggers like glitch, blur, chromatic and pixelate.")
            .toggle(opt::noShaders).add();
        Def(C::Level, "no-glow", "No Glow", I::Cosmetic,
            "Removes object glow. Applies on level load.")
            .toggle(opt::noGlow).add();
        Def(C::Level, "no-mirror", "No Mirror Portal", I::Gameplay,
            "Ignores mirror portals so the screen never flips.")
            .toggle(opt::noMirror).add();
        Def(C::Level, "no-hide-trigger", "No Hide Trigger", I::Cosmetic,
            "Keeps the player visible when the level tries to hide it.")
            .toggle(opt::noHideTrigger).add();
        Def(C::Level, "no-robot-fire", "No Robot Fire", I::Cosmetic,
            "Hides the robot boost fire.")
            .toggle(opt::noRobotFire).add();
        Def(C::Level, "no-spider-dash", "No Spider Dash", I::Cosmetic,
            "Hides the spider teleport dash effect.")
            .toggle(opt::noSpiderDash).add();
        Def(C::Level, "hide-attempts", "Hide Attempt Text", I::Cosmetic,
            "Hides the in-level attempt counter.")
            .toggle(opt::hideAttempts).add();
        Def(C::Level, "attempt-label", "Custom Attempt Label", I::Cosmetic,
            "Replaces the attempt text. Use {} for the attempt number.")
            .toggle(opt::customAttemptLabel)
            .subs({sub::text("Format", opt::attemptFormat)}).add();
        Def(C::Level, "transparent-pause", "Transparent Pause Menu", I::Cosmetic,
            "Removes the dark background of the pause menu.")
            .toggle(opt::transparentPause).add();
        Def(C::Level, "mute-on-death", "Mute Level Audio on Death", I::Cosmetic,
            "Pauses the level music the moment you die.")
            .toggle(opt::muteLevelOnDeath).add();
        Def(C::Level, "mute-sfx-on-death", "Mute Rewards SFX on Death", I::Cosmetic,
            "Stops orb/reward and other sound effects when you die.")
            .toggle(opt::muteSfxOnDeath).add();

        // ===================================================== Bypass
        Def(C::Bypass, "icon-unlocker", "Icon Unlocker", I::Cosmetic,
            "Unlocks every icon, color, trail, death effect, ship fire and jetpack.")
            .toggle(opt::iconUnlocker).add();
        Def(C::Bypass, "level-unlocker", "Main Levels & Tower Unlocker", I::Gameplay,
            "Unlocks coin-locked main levels and the Tower floors.")
            .toggle(opt::levelUnlocker).add();
        Def(C::Bypass, "copy-hack", "Copy Hack & No Password", I::Legit,
            "Lets you copy any online level without a password.")
            .toggle(opt::copyHack).add();
        Def(C::Bypass, "verify-hack", "Verify Unlocker", I::Gameplay,
            "Lets you upload levels without verifying them.")
            .toggle(opt::verifyHack).add();
        Def(C::Bypass, "char-limit", "Character Limit & Filter Unlocker", I::Legit,
            "Removes length limits and character filters from vanilla text fields.")
            .toggle(opt::charLimitBypass).add();
        Def(C::Bypass, "music-unlocker", "Music Offset & Playback Unlocker", I::Legit,
            "Unlocks the Practice Music Sync shop item and real music playback in practice.")
            .toggle(opt::musicUnlocker).add();

        // ===================================================== Player
        Def(C::Player, "noclip", "Noclip", I::Gameplay,
            "Makes you invincible. Tracks accuracy and hits, can flash red and auto-respawn after a hit limit.")
            .toggle(opt::noclip)
            .subs({
                sub::toggle("Accuracy overlay", opt::noclipAccuracyOverlay),
                sub::toggle("Red screen flash", opt::noclipFlash),
                sub::color("Flash color", opt::noclipFlashColor),
                sub::toggle("Hit limit", opt::noclipHitLimit),
                sub::intSlider("Max hits", opt::noclipHitLimitCount, 1, 200),
                sub::toggle("Ignore ground/ceiling/edges", opt::noclipIgnoreWorld),
            }).add();
        Def(C::Player, "jump-hack", "Jump Hack", I::Gameplay,
            "Lets you jump again in mid-air while holding (infinite jump).")
            .toggle(opt::jumpHack).add();
        Def(C::Player, "autoclicker", "AutoClicker", I::Gameplay,
            "Clicks automatically at 1-60 CPS, always or while you hold.")
            .toggle(opt::autoClicker)
            .subs({
                sub::intSlider("Clicks per second", opt::autoClickerCPS, 1, 60),
                sub::choice("Mode", opt::autoClickerMode, {"Toggle", "Hold"}),
                sub::toggle("Player 1", opt::autoClickerP1),
                sub::toggle("Player 2", opt::autoClickerP2),
            }).add();
        Def(C::Player, "frame-stepper", "Frame Stepper (TAS)", I::Gameplay,
            "Freezes physics and advances one 240 Hz tick per press of the step key. Hold to step continuously.")
            .toggle(opt::frameStepper)
            .subs({
                sub::intSlider("Hold-step speed (tps)", opt::frameStepHoldSpeed, 1, 240),
                sub::key("Step key", opt::keyFrameStep),
                sub::button("Step one tick", [] { hacks::requestFrameStep(1); }),
            }).add();
        Def(C::Player, "no-spikes", "No Spikes", I::Gameplay,
            "Hazards like spikes and saws no longer kill you.")
            .toggle(opt::noSpikes).add();
        Def(C::Player, "no-solids", "No Solids", I::Gameplay,
            "Lets you pass through blocks and slopes.")
            .toggle(opt::noSolids).add();
        Def(C::Player, "freeze-player", "Freeze Player", I::Gameplay,
            "Stops the player in place while the level keeps running.")
            .toggle(opt::freezePlayer).add();
        Def(C::Player, "force-gamemode", "Force Gamemode & Size", I::Gameplay,
            "Keeps you in a chosen gamemode and size regardless of portals.")
            .toggle(opt::forceGamemode)
            .subs({
                sub::choice("Mode", opt::forceGamemodeType, {"Cube", "Ship", "Ball", "UFO", "Wave", "Robot", "Spider", "Swing"}),
                sub::toggle("Mini size", opt::forceMini),
            }).add();
        Def(C::Player, "hide-player", "Hide Player", I::Cosmetic,
            "Makes the player icon invisible.")
            .toggle(opt::hidePlayer).add();
        Def(C::Player, "ball-fix", "Ball Rotation Bug Fix", I::Legit,
            "Resets stale ball rotation when you respawn.")
            .toggle(opt::ballRotationFix).add();

        // ===================================================== Bot
        Def(C::Bot, "bot", "Replay Bot", I::Gameplay,
            "Frame-accurate 240 tps macro recorder and player. Record a run, save it, play it back.")
            .toggle(opt::botEnabled)
            .subs({
                sub::choice("Mode", opt::botMode, {"Record", "Playback"}),
                sub::note("Playback takes over the controls. Practice checkpoints truncate and continue the recording."),
            })
            .onToggle([](bool) {
                if (auto pl = PlayLayer::get()) bot::onReset(pl);
            }).add();
        Def(C::Bot, "macro-manager", "Macro Manager", I::Legit,
            "Save, load and delete .iridium macros and see their length and input count.")
            .panel([](ui::PanelBuilder& b) { bot::buildManagerPanel(b); }).add();
        Def(C::Bot, "bot-platformer", "Dual / Platformer Inputs", I::Legit,
            "Records left/right and player 2 inputs as well as jumps.")
            .toggle(opt::botPlatformerInputs).add();
        Def(C::Bot, "bot-truncate", "Checkpoint Truncate & Append", I::Legit,
            "When you respawn at a practice checkpoint, inputs after it are cut and recording continues.")
            .toggle(opt::botCheckpointTruncate).add();
        Def(C::Bot, "bot-autoload", "Auto-Load Macro", I::Legit,
            "Loads <level id>.iridium (or the current macro name) when entering a level.")
            .toggle(opt::botAutoLoad).add();
        Def(C::Bot, "bot-delta", "Frame-Perfect Delta Alignment", I::Legit,
            "Feeds physics whole 240 Hz ticks while the bot is active so recordings replay identically.")
            .toggle(opt::botDeltaAlign).add();

        // ===================================================== Creator
        Def(C::Creator, "object-limit", "Custom Object Limit Unlocker", I::Legit,
            "Enables the high/unlimited object limits for levels opened in the editor.")
            .toggle(opt::objectLimitBypass).add();
        Def(C::Creator, "zoom-unlock", "Infinite Editor Zoom", I::Legit,
            "Removes the editor zoom limits.")
            .toggle(opt::zoomUnlock)
            .subs({
                sub::slider("Min zoom", opt::zoomMin, 0.01f, 0.1f, 0.01f),
                sub::slider("Max zoom", opt::zoomMax, 4.f, 100.f, 1.f),
            }).add();
        Def(C::Creator, "slider-unlock", "Slider Limit Unlocker", I::Legit,
            "Lets vanilla sliders go past their ends.")
            .toggle(opt::sliderUnlock).add();
        Def(C::Creator, "free-scroll", "Free Scroll", I::Legit,
            "Removes the editor camera bounds.")
            .toggle(opt::freeScroll).add();
        Def(C::Creator, "custom-grid", "Grid Snap Utilities", I::Legit,
            "Uses a custom grid size for object placement.")
            .toggle(opt::customGrid)
            .subs({sub::slider("Grid size", opt::gridSize, 1.f, 60.f, 0.5f)}).add();
        Def(C::Creator, "keep-editor-ui", "No Editor Preview Hide", I::Legit,
            "Keeps the editor UI visible while playtesting.")
            .toggle(opt::keepEditorUI).add();

        // ===================================================== Labels
        Def(C::Labels, "hud", "HUD Labels", I::Legit,
            "Master switch for the glass HUD pills. Drag them anywhere with Edit Layout.")
            .toggle(opt::hudEnabled)
            .subs({
                sub::slider("Scale", opt::hudScale, 0.5f, 2.f, 0.05f),
                sub::slider("Opacity", opt::hudOpacity, 0.1f, 1.f, 0.05f),
                sub::toggle("Border", opt::hudBorder),
                sub::color("Text color", opt::hudColor),
                sub::button("Edit layout (drag labels)", [] {
                    ui::IridiumMenu::close();
                    hud::setEditMode(true);
                }),
                sub::button("Reset positions", [] { hud::resetPositions(); }),
            }).add();
        Def(C::Labels, "label-fps", "FPS / TPS Counter", I::Legit, "Frames and physics ticks per second.")
            .toggle(opt::labelFps).add();
        Def(C::Labels, "label-cps", "CPS & Total Clicks", I::Legit, "Clicks per second, total clicks and peak CPS.")
            .toggle(opt::labelCps).add();
        Def(C::Labels, "label-noclip", "Noclip Accuracy & Hits", I::Legit, "Shown while Noclip is enabled.")
            .toggle(opt::labelNoclip).add();
        Def(C::Labels, "label-percent", "Best Run & Percentage", I::Legit, "Current percentage (XX.XX%) and best run.")
            .toggle(opt::labelPercent).add();
        Def(C::Labels, "label-clock", "Clock & Session Playtime", I::Legit, "Local time and how long you have been playing.")
            .toggle(opt::labelClock).add();
        Def(C::Labels, "label-level", "Level / Song ID / Objects", I::Legit, "Level ID, song ID and object count.")
            .toggle(opt::labelLevelInfo).add();
        Def(C::Labels, "label-status", "Status Indicator Dot", I::Legit, "Green legit, yellow cosmetic, red modified.")
            .toggle(opt::labelStatus).add();

        // ===================================================== Shortcuts
        Def(C::Shortcuts, "key-menu", "Open Menu", I::Legit, "Opens and closes Iridium. Default: Tab.").key(opt::keyMenu).add();
        Def(C::Shortcuts, "key-noclip", "Toggle Noclip", I::Legit, "").key(opt::keyNoclip).add();
        Def(C::Shortcuts, "key-speedhack", "Toggle Speedhack", I::Legit, "").key(opt::keySpeedhack).add();
        Def(C::Shortcuts, "key-hitboxes", "Toggle Hitboxes", I::Legit, "").key(opt::keyHitboxes).add();
        Def(C::Shortcuts, "key-step", "Frame Step", I::Legit, "Advances one tick while Frame Stepper is on.").key(opt::keyFrameStep).add();
        Def(C::Shortcuts, "key-save-cp", "Save Checkpoint", I::Legit, "Places a practice checkpoint.").key(opt::keySaveCheckpoint).add();
        Def(C::Shortcuts, "key-load-cp", "Load Checkpoint", I::Legit, "Respawns at the last checkpoint.").key(opt::keyLoadCheckpoint).add();
        Def(C::Shortcuts, "key-hud", "Toggle HUD", I::Legit, "Shows or hides all HUD labels.").key(opt::keyToggleHud).add();
        Def(C::Shortcuts, "quick-actions", "On-screen Quick Actions", I::Legit,
            "Tappable pills in levels for Noclip, Speedhack, Frame Step and Checkpoint (for Android).")
            .toggle(opt::quickActions)
            .subs({
                sub::toggle("Noclip pill", opt::quickNoclip),
                sub::toggle("Speedhack pill", opt::quickSpeedhack),
                sub::toggle("Step pill", opt::quickStep),
                sub::toggle("Checkpoint pill", opt::quickCheckpoint),
            }).add();

        // ===================================================== Interface
        Def(C::Interface, "profiles", "Profile / Config Manager", I::Legit,
            "Save, load, rename, duplicate and reset configs, or apply the Legit, Showcase, Bot/TAS and Mobile presets.")
            .panel([](ui::PanelBuilder& b) { profiles::buildPanel(b); }).add();
        Def(C::Interface, "theme", "Theme & Glass", I::Legit,
            "Liquid Obsidian, Frosted Light Glass, Fluent Sapphire or a custom accent, plus glass opacity and menu scale.")
            .subs({
                sub::choice("Theme", opt::theme, {"Obsidian", "Frosted", "Sapphire", "Custom"}),
                sub::color("Custom accent", opt::accentColor),
                sub::slider("Glass opacity", opt::glassOpacity, 0.5f, 1.f, 0.01f),
                sub::slider("Menu scale", opt::menuScale, 0.6f, 1.6f, 0.05f),
            }).add();
        {
            std::vector<SubOption> layout;
#ifdef GEODE_IS_DESKTOP
            layout.push_back(sub::choice("Layout (PC)", opt::menuLayout, {"MegaHack columns", "Two-pane"}));
            layout.push_back(sub::slider("Column width", opt::columnWidth, 90.f, 180.f, 2.f));
            layout.push_back(sub::slider("Column height", opt::columnHeight, 60.f, 300.f, 4.f));
            layout.push_back(sub::button("Reset column positions", [] {
                for (auto& p : opt::columnPos) { p[0].set(-1.f); p[1].set(-1.f); }
                for (auto& c : opt::columnCollapsed) c.set(false);
                opt::toolbarPos[0].set(-1.f);
                opt::toolbarPos[1].set(-1.f);
                opt::sheetPos[0].set(-1.f);
                opt::sheetPos[1].set(-1.f);
                if (auto menu = ui::IridiumMenu::get()) queueInMainThread([] {
                    if (auto m = ui::IridiumMenu::get()) m->rebuildAll();
                });
            }));
#endif
            layout.push_back(sub::slider("Window width", opt::menuWidth, 380.f, 760.f, 4.f));
            layout.push_back(sub::slider("Window height", opt::menuHeight, 220.f, 440.f, 4.f));
            layout.push_back(sub::note("Window width/height apply to the two-pane layout. Menu scale applies to both."));
            Def(C::Interface, "layout", "Menu Layout & Size", I::Legit,
                "PC: MegaHack-style draggable glass columns (one per category) or the two-pane window. Android always uses two-pane.")
                .subs(std::move(layout)).add();
        }
        Def(C::Interface, "float-button", "Floating Button", I::Legit,
            "The draggable black glass button that opens the menu. On by default on Android.")
            .subs({
                sub::toggle("Show on Android", opt::floatButtonMobile),
                sub::toggle("Show on PC", opt::floatButtonPC),
                sub::slider("Size", opt::floatButtonSize, 34.f, 64.f, 1.f),
                sub::slider("Opacity", opt::floatButtonOpacity, 0.2f, 1.f, 0.02f),
                sub::toggle("Lock position", opt::floatButtonLock),
                sub::toggle("Snap to edges", opt::floatButtonSnap),
                sub::toggle("Auto-hide while playing", opt::floatButtonAutoHide),
                sub::button("Reset position", [] {
                    opt::floatButtonX.set(-1.f);
                    opt::floatButtonY.set(-1.f);
                    if (auto btn = ui::FloatingButton::get()) btn->removeFromParent();
                    ui::FloatingButton::sync();
                }),
            }).add();
        Def(C::Interface, "toasts", "Toast Notifications", I::Legit,
            "Small glass notifications when shortcuts toggle modules or macros save.")
            .toggle(opt::toasts).add();
    }
}
