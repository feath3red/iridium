#include "Settings.hpp"

using namespace cocos2d;

namespace iri::opt {
    // ---------- Global ----------
    OptBool speedhack{"speedhack", false};
    OptFloat speedValue{"speedhack.value", 1.0f};
    OptBool speedAudio{"speedhack.audio", true};
    OptInt speedStepMode{"speedhack.step-mode", 0};
    OptBool safeMode{"safe-mode", false};
    OptBool autoSafeMode{"auto-safe-mode", true};
    OptBool fpsBypass{"fps-bypass", false};
    OptInt fpsTarget{"fps-bypass.target", 240};
    OptBool practiceMusic{"practice-music", false};
    OptBool instantRespawn{"instant-respawn", false};
    OptInt respawnDelayMs{"instant-respawn.delay", 0};
    OptBool autoCheckpoints{"auto-checkpoints", false};
    OptFloat autoCheckpointInterval{"auto-checkpoints.interval", 1.0f};
    OptBool checkpointFix{"checkpoint-fix", true};

    // ---------- Player ----------
    OptBool noclip{"noclip", false};
    OptBool noclipAccuracyOverlay{"noclip.accuracy", true};
    OptBool noclipFlash{"noclip.flash", true};
    OptColor noclipFlashColor{"noclip.flash-color", ccc3(255, 40, 60)};
    OptBool noclipHitLimit{"noclip.hit-limit", false};
    OptInt noclipHitLimitCount{"noclip.hit-limit.count", 10};
    OptBool noclipIgnoreWorld{"noclip.ignore-world", true};
    OptBool jumpHack{"jump-hack", false};
    OptBool autoClicker{"autoclicker", false};
    OptInt autoClickerCPS{"autoclicker.cps", 10};
    OptInt autoClickerMode{"autoclicker.mode", 1};
    OptBool autoClickerP1{"autoclicker.p1", true};
    OptBool autoClickerP2{"autoclicker.p2", false};
    OptBool frameStepper{"frame-stepper", false};
    OptInt frameStepHoldSpeed{"frame-stepper.hold-speed", 30};
    OptBool noSpikes{"no-spikes", false};
    OptBool noSolids{"no-solids", false};
    OptBool freezePlayer{"freeze-player", false};
    OptBool forceGamemode{"force-gamemode", false};
    OptInt forceGamemodeType{"force-gamemode.type", 0};
    OptBool forceMini{"force-gamemode.mini", false};
    OptBool hidePlayer{"hide-player", false};
    OptBool ballRotationFix{"ball-rotation-fix", true};

    // ---------- Level ----------
    OptBool hitboxes{"hitboxes", false};
    OptBool hitboxesOnDeath{"hitboxes.on-death", false};
    OptBool hitboxTrail{"hitboxes.trail", false};
    OptFloat hitboxFill{"hitboxes.fill", 0.15f};
    OptFloat hitboxThickness{"hitboxes.thickness", 1.0f};
    OptBool hitboxPracticeOnly{"hitboxes.practice-only", false};
    OptBool hitboxEditor{"hitboxes.editor", true};
    OptBool trajectory{"trajectory", false};
    OptInt trajectoryLength{"trajectory.length", 240};
    OptBool layoutMode{"layout-mode", false};
    OptBool alwaysShowTrail{"always-trail", false};
    OptBool noTrail{"no-trail", false};
    OptBool customWaveTrail{"wave-trail", false};
    OptBool waveTrailSolid{"wave-trail.solid", false};
    OptFloat waveTrailSize{"wave-trail.size", 1.0f};
    OptInt waveTrailColorMode{"wave-trail.color-mode", 0};
    OptColor waveTrailColor{"wave-trail.color", ccc3(120, 200, 255)};
    OptColor waveTrailColor2{"wave-trail.color2", ccc3(200, 120, 255)};
    OptBool ghostOverride{"ghost-trail", false};
    OptInt ghostMode{"ghost-trail.mode", 0};
    OptBool noPulse{"no-pulse", false};
    OptBool customWavePulse{"wave-pulse", false};
    OptFloat wavePulseScale{"wave-pulse.scale", 1.0f};
    OptBool noDeathEffect{"no-death-effect", false};
    OptBool noRespawnFlash{"no-respawn-flash", false};
    OptBool noParticles{"no-particles", false};
    OptBool noShaders{"no-shaders", false};
    OptBool noGlow{"no-glow", false};
    OptBool noMirror{"no-mirror", false};
    OptBool noHideTrigger{"no-hide-trigger", false};
    OptBool noRobotFire{"no-robot-fire", false};
    OptBool noSpiderDash{"no-spider-dash", false};
    OptBool hideAttempts{"hide-attempts", false};
    OptBool customAttemptLabel{"attempt-label", false};
    OptString attemptFormat{"attempt-label.format", "Attempt {}"};
    OptBool transparentPause{"transparent-pause", false};
    OptBool muteLevelOnDeath{"mute-on-death", false};
    OptBool muteSfxOnDeath{"mute-sfx-on-death", false};

    // ---------- Bot ----------
    OptBool botEnabled{"bot", false};
    OptInt botMode{"bot.mode", 0};
    OptBool botPlatformerInputs{"bot.platformer", true};
    OptBool botCheckpointTruncate{"bot.checkpoint-truncate", true};
    OptBool botAutoLoad{"bot.auto-load", false};
    OptBool botDeltaAlign{"bot.delta-align", true};
    OptString botMacroName{"bot.macro-name", "macro"};

    // ---------- Bypass ----------
    OptBool iconUnlocker{"icon-unlocker", false};
    OptBool levelUnlocker{"level-unlocker", false};
    OptBool copyHack{"copy-hack", false};
    OptBool verifyHack{"verify-hack", false};
    OptBool charLimitBypass{"char-limit", false};
    OptBool musicUnlocker{"music-unlocker", false};

    // ---------- Creator ----------
    OptBool objectLimitBypass{"object-limit", false};
    OptBool zoomUnlock{"zoom-unlock", false};
    OptFloat zoomMin{"zoom-unlock.min", 0.02f};
    OptFloat zoomMax{"zoom-unlock.max", 25.0f};
    OptBool sliderUnlock{"slider-unlock", false};
    OptBool freeScroll{"free-scroll", false};
    OptBool customGrid{"custom-grid", false};
    OptFloat gridSize{"custom-grid.size", 15.0f};
    OptBool keepEditorUI{"keep-editor-ui", false};

    // ---------- Labels ----------
    OptBool hudEnabled{"hud", true};
    OptBool labelFps{"hud.fps", false};
    OptBool labelCps{"hud.cps", false};
    OptBool labelNoclip{"hud.noclip", true};
    OptBool labelPercent{"hud.percent", false};
    OptBool labelClock{"hud.clock", false};
    OptBool labelLevelInfo{"hud.level-info", false};
    OptBool labelStatus{"hud.status", false};
    OptFloat hudScale{"hud.scale", 1.0f};
    OptFloat hudOpacity{"hud.opacity", 0.85f};
    OptBool hudBorder{"hud.border", true};
    OptColor hudColor{"hud.color", ccc3(255, 255, 255)};

    // ---------- Shortcuts ----------
    OptInt keyMenu{"key.menu", static_cast<int>(enumKeyCodes::KEY_Tab)};
    OptInt keyNoclip{"key.noclip", 0};
    OptInt keySpeedhack{"key.speedhack", 0};
    OptInt keyHitboxes{"key.hitboxes", 0};
    OptInt keyFrameStep{"key.frame-step", static_cast<int>(enumKeyCodes::KEY_F)};
    OptInt keySaveCheckpoint{"key.save-checkpoint", 0};
    OptInt keyLoadCheckpoint{"key.load-checkpoint", 0};
    OptInt keyToggleHud{"key.toggle-hud", 0};
    OptBool quickActions{"quick-actions", false};
    OptBool quickNoclip{"quick-actions.noclip", true};
    OptBool quickSpeedhack{"quick-actions.speedhack", true};
    OptBool quickStep{"quick-actions.step", true};
    OptBool quickCheckpoint{"quick-actions.checkpoint", true};

    // ---------- Interface ----------
    OptInt theme{"ui.theme", 0};
    OptFloat glassOpacity{"ui.glass-opacity", 0.84f};
    OptColor accentColor{"ui.accent", ccc3(96, 205, 255)};
    OptBool floatButtonPC{"float.pc", false};
    OptBool floatButtonMobile{"float.mobile", true};
    OptFloat floatButtonSize{"float.size", 46.0f};
    OptFloat floatButtonOpacity{"float.opacity", 0.88f};
    OptBool floatButtonLock{"float.lock", false};
    OptBool floatButtonSnap{"float.snap", true};
    OptBool floatButtonAutoHide{"float.auto-hide", true};
    OptFloat floatButtonX{"float.x", -1.0f};
    OptFloat floatButtonY{"float.y", -1.0f};
    OptBool toasts{"ui.toasts", true};
    OptFloat menuScale{"ui.scale", 1.0f};
    OptInt menuLayout{"ui.layout", 0};
    OptFloat menuWidth{"ui.width", 540.f};
    OptFloat menuHeight{"ui.height", 300.f};
    OptFloat columnWidth{"ui.column-width", 116.f};
    OptFloat columnHeight{"ui.column-height", 128.f};
    OptFloat columnPos[9][2] = {
        {{"ui.col.0.x", -1.f}, {"ui.col.0.y", -1.f}}, {{"ui.col.1.x", -1.f}, {"ui.col.1.y", -1.f}},
        {{"ui.col.2.x", -1.f}, {"ui.col.2.y", -1.f}}, {{"ui.col.3.x", -1.f}, {"ui.col.3.y", -1.f}},
        {{"ui.col.4.x", -1.f}, {"ui.col.4.y", -1.f}}, {{"ui.col.5.x", -1.f}, {"ui.col.5.y", -1.f}},
        {{"ui.col.6.x", -1.f}, {"ui.col.6.y", -1.f}}, {{"ui.col.7.x", -1.f}, {"ui.col.7.y", -1.f}},
        {{"ui.col.8.x", -1.f}, {"ui.col.8.y", -1.f}},
    };
    OptBool columnCollapsed[9] = {
        {"ui.col.0.collapsed", false}, {"ui.col.1.collapsed", false}, {"ui.col.2.collapsed", false},
        {"ui.col.3.collapsed", false}, {"ui.col.4.collapsed", false}, {"ui.col.5.collapsed", false},
        {"ui.col.6.collapsed", false}, {"ui.col.7.collapsed", false}, {"ui.col.8.collapsed", false},
    };
    OptFloat toolbarPos[2] = {{"ui.toolbar.x", -1.f}, {"ui.toolbar.y", -1.f}};
    OptFloat sheetPos[2] = {{"ui.sheet.x", -1.f}, {"ui.sheet.y", -1.f}};
    OptString activeProfile{"ui.profile", "Default"};

    OptFloat hudPos[7][2] = {
        {{"hud.pos.fps.x", -1.f}, {"hud.pos.fps.y", -1.f}},
        {{"hud.pos.cps.x", -1.f}, {"hud.pos.cps.y", -1.f}},
        {{"hud.pos.noclip.x", -1.f}, {"hud.pos.noclip.y", -1.f}},
        {{"hud.pos.percent.x", -1.f}, {"hud.pos.percent.y", -1.f}},
        {{"hud.pos.clock.x", -1.f}, {"hud.pos.clock.y", -1.f}},
        {{"hud.pos.level.x", -1.f}, {"hud.pos.level.y", -1.f}},
        {{"hud.pos.status.x", -1.f}, {"hud.pos.status.y", -1.f}},
    };

    // Window state that should not travel with profiles.
    static bool const s_excluded = [] {
        floatButtonX.m_excludeFromProfiles = true;
        floatButtonY.m_excludeFromProfiles = true;
        activeProfile.m_excludeFromProfiles = true;
        botMacroName.m_excludeFromProfiles = true;
        for (auto& p : columnPos) { p[0].m_excludeFromProfiles = true; p[1].m_excludeFromProfiles = true; }
        for (auto& c : columnCollapsed) c.m_excludeFromProfiles = true;
        for (auto& p : toolbarPos) p.m_excludeFromProfiles = true;
        for (auto& p : sheetPos) p.m_excludeFromProfiles = true;
        return true;
    }();
}
