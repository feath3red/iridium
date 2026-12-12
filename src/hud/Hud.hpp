#pragma once

// Draggable Liquid Glass HUD labels + Android quick-action pills.

#include <Geode/Geode.hpp>

namespace iri::hud {
    void attach(PlayLayer* layer);
    void detach();
    void update(PlayLayer* layer, float dt);

    // Hides the on-screen quick actions (called when the pause menu opens).
    void onPause();

    // Enter/leave the drag-to-position mode for HUD labels.
    void setEditMode(bool enabled);
    void resetPositions();
}
