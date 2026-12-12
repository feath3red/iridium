#pragma once

#include "Options.hpp"

// All persistent Iridium options. Defined in Settings.cpp.
namespace iri::opt {
    // ---------- Global ----------
    extern OptBool speedhack;
    extern OptFloat speedValue;
    extern OptBool speedAudio;
    extern OptInt speedStepMode; // 0 = classic (instant), 1 = smooth (eased)
    extern OptBool safeMode;
    extern OptBool autoSafeMode;
    extern OptBool fpsBypass;
    extern OptInt fpsTarget;
    extern OptBool practiceMusic;
    extern OptBool instantRespawn;
    extern OptInt respawnDelayMs;
    extern OptBool autoCheckpoints;
    extern OptFloat autoCheckpointInterval;
    extern OptBool checkpointFix;

    // ---------- Player ----------
    extern OptBool noclip;
    extern OptBool noclipAccuracyOverlay;
    extern OptBool noclipFlash;
    extern OptColor noclipFlashColor;
    extern OptBool noclipHitLimit;
    extern OptInt noclipHitLimitCount;
    extern OptBool noclipIgnoreWorld;
    extern OptBool jumpHack;
    extern OptBool autoClicker;
    extern OptInt autoClickerCPS;
    extern OptInt autoClickerMode; // 0 = toggle (always), 1 = hold (while holding)
    extern OptBool autoClickerP1;
    extern OptBool autoClickerP2;
    extern OptBool frameStepper;
    extern OptInt frameStepHoldSpeed; // ticks per second while holding the step key
    extern OptBool noSpikes;
    extern OptBool noSolids;
    extern OptBool freezePlayer;
    extern OptBool forceGamemode;
    extern OptInt forceGamemodeType; // 0 cube .. 7 swing
    extern OptBool forceMini;
    extern OptBool hidePlayer;
    extern OptBool ballRotationFix;

    // ---------- Level ----------
    extern OptBool hitboxes;
    extern OptBool hitboxesOnDeath;
    extern OptBool hitboxTrail;
    extern OptFloat hitboxFill;
    extern OptFloat hitboxThickness;
    extern OptBool hitboxPracticeOnly;
    extern OptBool hitboxEditor;
    extern OptBool trajectory;
    extern OptInt trajectoryLength;
    extern OptBool layoutMode;
    extern OptBool alwaysShowTrail;
    extern OptBool noTrail;
    extern OptBool customWaveTrail;
    extern OptBool waveTrailSolid;
    extern OptFloat waveTrailSize;
    extern OptInt waveTrailColorMode; // 0 static, 1 rainbow, 2 gradient
    extern OptColor waveTrailColor;
    extern OptColor waveTrailColor2;
    extern OptBool ghostOverride;
    extern OptInt ghostMode; // 0 force on, 1 force off
    extern OptBool noPulse;
    extern OptBool customWavePulse;
    extern OptFloat wavePulseScale;
    extern OptBool noDeathEffect;
    extern OptBool noRespawnFlash;
    extern OptBool noParticles;
    extern OptBool noShaders;
    extern OptBool noGlow;
    extern OptBool noMirror;
    extern OptBool noHideTrigger;
    extern OptBool noRobotFire;
    extern OptBool noSpiderDash;
    extern OptBool hideAttempts;
    extern OptBool customAttemptLabel;
    extern OptString attemptFormat;
    extern OptBool transparentPause;
    extern OptBool muteLevelOnDeath;
    extern OptBool muteSfxOnDeath;

    // ---------- Bot ----------
    extern OptBool botEnabled;
    extern OptInt botMode; // 0 record, 1 playback
    extern OptBool botPlatformerInputs;
    extern OptBool botCheckpointTruncate;
    extern OptBool botAutoLoad;
    extern OptBool botDeltaAlign;
    extern OptString botMacroName;

    // ---------- Bypass ----------
    extern OptBool iconUnlocker;
    extern OptBool levelUnlocker;
    extern OptBool copyHack;
    extern OptBool verifyHack;
    extern OptBool charLimitBypass;
    extern OptBool musicUnlocker;

    // ---------- Creator ----------
    extern OptBool objectLimitBypass;
    extern OptBool zoomUnlock;
    extern OptFloat zoomMin;
    extern OptFloat zoomMax;
    extern OptBool sliderUnlock;
    extern OptBool freeScroll;
    extern OptBool customGrid;
    extern OptFloat gridSize;
    extern OptBool keepEditorUI;

    // ---------- Labels ----------
    extern OptBool hudEnabled;
    extern OptBool labelFps;
    extern OptBool labelCps;
    extern OptBool labelNoclip;
    extern OptBool labelPercent;
    extern OptBool labelClock;
    extern OptBool labelLevelInfo;
    extern OptBool labelStatus;
    extern OptFloat hudScale;
    extern OptFloat hudOpacity;
    extern OptBool hudBorder;
    extern OptColor hudColor;

    // ---------- Shortcuts ----------
    extern OptInt keyMenu;
    extern OptInt keyNoclip;
    extern OptInt keySpeedhack;
    extern OptInt keyHitboxes;
    extern OptInt keyFrameStep;
    extern OptInt keySaveCheckpoint;
    extern OptInt keyLoadCheckpoint;
    extern OptInt keyToggleHud;
    extern OptBool quickActions;
    extern OptBool quickNoclip;
    extern OptBool quickSpeedhack;
    extern OptBool quickStep;
    extern OptBool quickCheckpoint;

    // ---------- Interface ----------
    extern OptInt theme; // 0 obsidian, 1 frosted light, 2 sapphire, 3 custom
    extern OptFloat glassOpacity;
    extern OptColor accentColor;
    extern OptBool floatButtonPC;
    extern OptBool floatButtonMobile;
    extern OptFloat floatButtonSize;
    extern OptFloat floatButtonOpacity;
    extern OptBool floatButtonLock;
    extern OptBool floatButtonSnap;
    extern OptBool floatButtonAutoHide;
    extern OptFloat floatButtonX;
    extern OptFloat floatButtonY;
    extern OptBool toasts;
    extern OptFloat menuScale;
    extern OptInt menuLayout;      // 0 = MegaHack columns (PC only), 1 = two-pane
    extern OptFloat menuWidth;     // two-pane window size (points)
    extern OptFloat menuHeight;
    extern OptFloat columnWidth;   // column layout
    extern OptFloat columnHeight;  // max list height per column
    extern OptFloat columnPos[9][2];   // normalized top-left, -1 = auto
    extern OptBool columnCollapsed[9];
    extern OptFloat toolbarPos[2];     // normalized center, -1 = auto
    extern OptFloat sheetPos[2];       // normalized center, -1 = auto
    extern OptString activeProfile;

    // HUD positions (normalized 0..1 screen coordinates, -1 = default corner).
    extern OptFloat hudPos[7][2];
}
