#pragma once

// Runtime (non-persistent) state shared between hacks, HUD and UI.

#include <deque>

namespace iri::state {
    // Noclip statistics for the current attempt.
    inline int noclipHits = 0;          // distinct collisions (hit "events")
    inline int noclipTotalTicks = 0;    // ticks played this attempt
    inline int noclipDeadTicks = 0;     // ticks spent inside a hazard
    inline bool noclipHitThisTick = false;
    inline bool noclipHitLastTick = false;

    // Clicks / CPS.
    inline std::deque<double> clickTimes;
    inline int totalClicks = 0;
    inline int peakCPS = 0;

    // Frame rate measured from real frame deltas.
    inline float fps = 60.f;

    // Physics ticks per second actually simulated (measured).
    inline float tps = 240.f;

    // Frame stepper.
    inline int pendingSteps = 0;
    inline bool stepKeyHeld = false;
    inline double stepHoldAccumulator = 0.0;

    // HUD visibility toggle (shortcut), independent of the HUD option.
    inline bool hudHidden = false;

    // Set while the trajectory predictor simulates fake players.
    inline bool simulating = false;

    // Set while Iridium itself injects inputs (autoclicker, bot playback)
    // so the input hooks can tell real presses from synthetic ones.
    inline bool injectingInput = false;

    // True while the HUD labels are being repositioned.
    inline bool hudEditMode = false;

    // Seconds since the mod was loaded (session playtime).
    inline double sessionTime = 0.0;

    // Whether the real player is currently holding the main button (P1/P2).
    inline bool realHoldP1 = false;
    inline bool realHoldP2 = false;

    double now();
    void resetAttemptStats();
    int currentCPS();
    float noclipAccuracy();
}
