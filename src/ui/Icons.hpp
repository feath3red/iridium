#pragma once

#include "Draw.hpp"

namespace iri::ui {

    enum class Icon {
        Global,
        Level,
        Bypass,
        Player,
        Bot,
        Creator,
        Labels,
        Shortcuts,
        Interface,
        Gear,
        Info,
        Close,
        Search,
        Check,
        Back,
        Plus,
        Trash,
        Save,
        Play,
        Record,
        Step,
        Flag,
    };

    // Draws a line-art icon centered at `center` inside a size x size box.
    void drawIcon(Batch& b, Icon icon, CCPoint center, float size, ccColor4F color);

    VecNode* createIcon(Icon icon, float size, ccColor4F color);
}
