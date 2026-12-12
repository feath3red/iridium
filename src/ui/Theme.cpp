#include "Theme.hpp"

#include "../core/Settings.hpp"

#include <algorithm>

using namespace cocos2d;

namespace iri::ui {

    static bool s_dirty = true;
    static Theme s_theme;

    static char const* const THEME_NAMES[] = {
        "Liquid Obsidian",
        "Frosted Light Glass",
        "Fluent Sapphire",
        "Custom",
    };

    char const* themeName(int index) {
        if (index < 0 || index >= themeCount()) return THEME_NAMES[0];
        return THEME_NAMES[index];
    }

    int themeCount() {
        return static_cast<int>(sizeof(THEME_NAMES) / sizeof(THEME_NAMES[0]));
    }

    void invalidateTheme() {
        s_dirty = true;
    }

    ccColor3B toColor3B(ccColor4F c) {
        return ccc3(
            static_cast<GLubyte>(std::clamp(c.r, 0.f, 1.f) * 255),
            static_cast<GLubyte>(std::clamp(c.g, 0.f, 1.f) * 255),
            static_cast<GLubyte>(std::clamp(c.b, 0.f, 1.f) * 255)
        );
    }

    static Theme obsidian(float glass) {
        Theme t {};
        t.name = THEME_NAMES[0];
        t.light = false;
        t.windowTop = rgba(0x1A1D25, glass);
        t.windowBottom = rgba(0x0B0D12, glass);
        t.sidebar = rgba(0x000000, 0.22f);
        t.header = rgba(0xFFFFFF, 0.035f);
        t.card = rgba(0xFFFFFF, 0.045f);
        t.cardHover = rgba(0xFFFFFF, 0.085f);
        t.cardBorderTop = rgba(0xFFFFFF, 0.10f);
        t.cardBorderBottom = rgba(0xFFFFFF, 0.03f);
        t.borderTop = rgba(0xFFFFFF, 0.16f);
        t.borderBottom = rgba(0xFFFFFF, 0.05f);
        t.text = rgba(0xF2F4F8);
        t.subtext = rgba(0x9AA3B2);
        t.accent = rgba(0x60CDFF);
        t.onAccent = rgba(0x061018);
        t.control = rgba(0xFFFFFF, 0.06f);
        t.controlBorder = rgba(0xFFFFFF, 0.38f);
        t.pill = rgba(0xFFFFFF, 0.075f);
        t.tooltip = rgba(0x20242D, 0.96f);
        t.scrim = rgba(0x000000, 0.28f);
        t.sheen = 0.07f;
        return t;
    }

    static Theme frosted(float glass) {
        Theme t {};
        t.name = THEME_NAMES[1];
        t.light = true;
        t.windowTop = rgba(0xFBFCFE, glass);
        t.windowBottom = rgba(0xE6EAF1, glass);
        t.sidebar = rgba(0xFFFFFF, 0.35f);
        t.header = rgba(0xFFFFFF, 0.30f);
        t.card = rgba(0xFFFFFF, 0.55f);
        t.cardHover = rgba(0xFFFFFF, 0.80f);
        t.cardBorderTop = rgba(0xFFFFFF, 0.90f);
        t.cardBorderBottom = rgba(0x000000, 0.06f);
        t.borderTop = rgba(0xFFFFFF, 0.95f);
        t.borderBottom = rgba(0x000000, 0.10f);
        t.text = rgba(0x1B1F27);
        t.subtext = rgba(0x5E6675);
        t.accent = rgba(0x005FB8);
        t.onAccent = rgba(0xFFFFFF);
        t.control = rgba(0xFFFFFF, 0.70f);
        t.controlBorder = rgba(0x000000, 0.45f);
        t.pill = rgba(0x000000, 0.06f);
        t.tooltip = rgba(0xFFFFFF, 0.97f);
        t.scrim = rgba(0x000000, 0.18f);
        t.sheen = 0.18f;
        return t;
    }

    static Theme sapphire(float glass) {
        Theme t {};
        t.name = THEME_NAMES[2];
        t.light = false;
        t.windowTop = rgba(0x13234A, glass);
        t.windowBottom = rgba(0x081028, glass);
        t.sidebar = rgba(0x020814, 0.30f);
        t.header = rgba(0x8FB4FF, 0.05f);
        t.card = rgba(0x8FB4FF, 0.07f);
        t.cardHover = rgba(0x8FB4FF, 0.13f);
        t.cardBorderTop = rgba(0xBFD4FF, 0.16f);
        t.cardBorderBottom = rgba(0xBFD4FF, 0.04f);
        t.borderTop = rgba(0xBFD4FF, 0.22f);
        t.borderBottom = rgba(0xBFD4FF, 0.06f);
        t.text = rgba(0xEEF3FF);
        t.subtext = rgba(0x91A3C9);
        t.accent = rgba(0x4CC2FF);
        t.onAccent = rgba(0x03111F);
        t.control = rgba(0xFFFFFF, 0.06f);
        t.controlBorder = rgba(0xBFD4FF, 0.45f);
        t.pill = rgba(0x8FB4FF, 0.12f);
        t.tooltip = rgba(0x15254A, 0.97f);
        t.scrim = rgba(0x000814, 0.30f);
        t.sheen = 0.08f;
        return t;
    }

    Theme const& theme() {
        if (!s_dirty) return s_theme;
        float glass = std::clamp(opt::glassOpacity.get(), 0.4f, 1.0f);
        switch (opt::theme.get()) {
            case 1: s_theme = frosted(glass); break;
            case 2: s_theme = sapphire(glass); break;
            case 3: {
                s_theme = obsidian(glass);
                s_theme.name = THEME_NAMES[3];
                auto acc = opt::accentColor.get();
                s_theme.accent = fromColor3B(acc);
                float lum = (0.299f * acc.r + 0.587f * acc.g + 0.114f * acc.b) / 255.f;
                s_theme.onAccent = lum > 0.6f ? rgba(0x05080D) : rgba(0xFFFFFF);
                s_theme.pill = fromColor3B(acc, 0.12f);
                break;
            }
            default: s_theme = obsidian(glass); break;
        }
        s_dirty = false;
        return s_theme;
    }

    ccColor4F statusColor(int impact) {
        switch (impact) {
            case 2: return rgba(0xFF4D5E);
            case 1: return rgba(0xFFC83D);
            default: return rgba(0x3DDC84);
        }
    }

    GlassStyle windowStyle() {
        auto const& t = theme();
        GlassStyle s;
        s.top = t.windowTop;
        s.bottom = t.windowBottom;
        s.borderTop = t.borderTop;
        s.borderBottom = t.borderBottom;
        s.radius = 14.f;
        s.borderWidth = 1.f;
        s.sheen = t.sheen;
        s.shadow = rgba(0x000000, t.light ? 0.18f : 0.40f);
        s.shadowSpread = 14.f;
        return s;
    }

    GlassStyle cardStyle(bool hovered) {
        auto const& t = theme();
        GlassStyle s;
        s.top = hovered ? t.cardHover : t.card;
        s.bottom = withAlpha(s.top, s.top.a * 0.75f);
        s.borderTop = t.cardBorderTop;
        s.borderBottom = t.cardBorderBottom;
        s.radius = 7.f;
        s.borderWidth = 1.f;
        s.sheen = 0.f;
        return s;
    }
}
