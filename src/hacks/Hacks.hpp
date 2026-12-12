#pragma once

#include <Geode/Geode.hpp>

namespace iri::hacks {
    // Scheduler.cpp
    float targetSpeed();
    float currentSpeed();

    // Trajectory.cpp
    bool isFakePlayer(PlayerObject* player);
    void markFakeDead(PlayerObject* player);
    void updateTrajectory(PlayLayer* layer);
    void clearTrajectory();
    void releaseTrajectory(PlayLayer* layer);

    // Player.cpp: per-frame cosmetic/gameplay overrides for real players.
    void applyPlayerOverrides(PlayLayer* layer, PlayerObject* player);
    void forceGamemode(PlayerObject* player);

    // BaseGameLayer.cpp: whether a layer is the active PlayLayer (not editor, not fake).
    bool isActivePlayLayer(GJBaseGameLayer* layer);

    // Hitbox draw customization (set while GD draws debug hitboxes).
    inline bool g_inDebugDraw = false;

    // Practice helpers (shortcuts / quick actions).
    void placeCheckpoint();
    void loadCheckpoint();
    void requestFrameStep(int steps = 1);
}
