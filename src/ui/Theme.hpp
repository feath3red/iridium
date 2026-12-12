#pragma once

#include "Draw.hpp"

namespace iri::ui {

    struct Theme {
        char const* name;
        bool light;

        ccColor4F windowTop;      // main acrylic window
        ccColor4F windowBottom;
        ccColor4F sidebar;        // navigation rail
        ccColor4F header;         // header bar
        ccColor4F card;           // module row
        ccColor4F cardHover;
        ccColor4F cardBorderTop;
        ccColor4F cardBorderBottom;
        ccColor4F borderTop;      // window hairline
        ccColor4F borderBottom;
        ccColor4F text;
        ccColor4F subtext;
        ccColor4F accent;
        ccColor4F onAccent;       // text/icon drawn on accent fills
        ccColor4F control;        // unchecked checkbox / track fill
        ccColor4F controlBorder;
        ccColor4F pill;           // selected sidebar item
        ccColor4F tooltip;
        ccColor4F scrim;          // dim behind the window
        float sheen;
    };

    // Current theme derived from the Interface options.
    Theme const& theme();
    void invalidateTheme();

    char const* themeName(int index);
    int themeCount();

    cocos2d::ccColor3B toColor3B(ccColor4F c);

    ccColor4F statusColor(int impact);

    GlassStyle windowStyle();
    GlassStyle cardStyle(bool hovered);
}
