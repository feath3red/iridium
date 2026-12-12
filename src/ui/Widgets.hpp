#pragma once

// Interactive widgets with their own hit-testing.
//
// The menu routes touches/mouse itself instead of relying on CCMenu touch
// priorities, which keeps behaviour identical on Windows and Android and lets
// rows live inside clipped scroll views.

#include "Draw.hpp"
#include "Icons.hpp"
#include "Theme.hpp"

#include <Geode/ui/Label.hpp>

#include <functional>
#include <string>
#include <vector>

namespace iri::ui {

    geode::Label* makeLabel(std::string const& text, float scale, ccColor4F color, bool title = false);
    void setLabelColor(geode::Label* label, ccColor4F color);

    // Smoothly approaches a target value; returns true while still moving.
    bool approach(float& value, float target, float dt, float speed = 14.f);

    class Interactive : public cocos2d::CCNodeRGBA {
    public:
        bool init() override;

        virtual bool hitTest(CCPoint world);
        virtual void onPress(CCPoint world) {}
        virtual void onDrag(CCPoint world) {}
        virtual void onRelease(CCPoint world, bool inside) {}
        virtual void onCancel() {}
        virtual void setHovered(bool hovered) { m_hovered = hovered; }
        virtual std::string tooltip() const { return m_tooltip; }
        // Widgets that consume drags (sliders) are not handed to a parent scroll view.
        virtual bool capturesDrag() const { return false; }
        // Only containers like ScrollView return true; they receive drags/wheel.
        virtual bool isScrollContainer() const { return false; }

        bool isEnabledWidget() const { return m_enabledWidget; }
        void setEnabledWidget(bool enabled) { m_enabledWidget = enabled; }
        void setTooltip(std::string text) { m_tooltip = std::move(text); }

    protected:
        bool m_hovered = false;
        bool m_pressed = false;
        bool m_enabledWidget = true;
        std::string m_tooltip;
    };

    // ---------------------------------------------------------------- Button
    class Button : public Interactive {
    public:
        enum class Style { Subtle, Accent, Ghost, Danger };

        static Button* create(std::string const& text, CCSize size, Style style, std::function<void()> callback);
        static Button* createIcon(Icon icon, CCSize size, Style style, std::function<void()> callback);

        void onPress(CCPoint) override;
        void onRelease(CCPoint, bool inside) override;
        void onCancel() override;
        void setHovered(bool hovered) override;
        void setText(std::string const& text);
        void setSelected(bool selected);

    protected:
        bool setup(CCSize size, Style style, std::function<void()> callback);
        void refresh();

        Style m_style = Style::Subtle;
        bool m_selected = false;
        std::function<void()> m_callback;
        GlassRect* m_bg = nullptr;
        geode::Label* m_label = nullptr;
        VecNode* m_icon = nullptr;
        Icon m_iconType = Icon::Plus;
    };

    // ---------------------------------------------------------------- Checkbox
    class Checkbox : public Interactive {
    public:
        static Checkbox* create(float size, bool checked, std::function<void(bool)> callback);

        void onRelease(CCPoint, bool inside) override;
        void setChecked(bool checked, bool animate = true);
        bool isChecked() const { return m_checked; }
        void update(float dt) override;
        void setHovered(bool hovered) override;

    protected:
        bool m_checked = false;
        float m_anim = 0.f;
        std::function<void(bool)> m_callback;
        VecNode* m_shape = nullptr;
    };

    // ---------------------------------------------------------------- Toggle switch
    class Switch : public Interactive {
    public:
        static Switch* create(bool on, std::function<void(bool)> callback);

        void onRelease(CCPoint, bool inside) override;
        void setOn(bool on, bool animate = true);
        void update(float dt) override;

    protected:
        bool m_on = false;
        float m_anim = 0.f;
        std::function<void(bool)> m_callback;
        VecNode* m_shape = nullptr;
    };

    // ---------------------------------------------------------------- Slider
    class Slider : public Interactive {
    public:
        static Slider* create(float width, float min, float max, float step, float value, std::function<void(float)> callback);

        void onPress(CCPoint world) override;
        void onDrag(CCPoint world) override;
        void onRelease(CCPoint world, bool inside) override;
        bool capturesDrag() const override { return true; }
        void setValue(float value);
        float value() const { return m_value; }

    protected:
        void updateFromPoint(CCPoint world);
        float m_min = 0.f, m_max = 1.f, m_step = 0.f, m_value = 0.f;
        std::function<void(float)> m_callback;
        VecNode* m_shape = nullptr;
    };

    // ---------------------------------------------------------------- Segmented choice
    class Segmented : public Interactive {
    public:
        static Segmented* create(float width, std::vector<std::string> const& options, int selected, std::function<void(int)> callback);

        void onRelease(CCPoint world, bool inside) override;
        void setSelected(int index);
        void update(float dt) override;

        static float heightFor(size_t optionCount);

    protected:
        std::vector<std::string> m_options;
        std::vector<geode::Label*> m_labels;
        int m_selected = 0;
        int m_cols = 1;
        int m_rows = 1;
        float m_animX = 0.f;
        float m_animY = 0.f;
        std::function<void(int)> m_callback;
        VecNode* m_shape = nullptr;
    };

    // ---------------------------------------------------------------- Color swatch
    class ColorSwatch : public Interactive {
    public:
        static ColorSwatch* create(cocos2d::ccColor3B color, std::function<void(cocos2d::ccColor3B)> callback);
        void onRelease(CCPoint, bool inside) override;
        void setColor3B(cocos2d::ccColor3B color);

    protected:
        cocos2d::ccColor3B m_color;
        std::function<void(cocos2d::ccColor3B)> m_callback;
        VecNode* m_shape = nullptr;
    };

    // ---------------------------------------------------------------- Key bind button
    class KeyButton : public Interactive {
    public:
        static KeyButton* create(int key, std::function<void(int)> callback);

        void onRelease(CCPoint, bool inside) override;
        void setKey(int key);
        void setListening(bool listening);
        bool isListening() const { return m_listening; }
        void commitKey(int key);
        void setHovered(bool hovered) override;

        ~KeyButton() override;

        static KeyButton* listeningButton();
        static std::string keyName(int key);

    protected:
        void refresh();
        int m_key = 0;
        bool m_listening = false;
        std::function<void(int)> m_callback;
        GlassRect* m_bg = nullptr;
        geode::Label* m_label = nullptr;
    };

    // ---------------------------------------------------------------- Scroll view
    class ScrollView : public Interactive {
    public:
        static ScrollView* create(CCSize size);

        cocos2d::CCNode* content() const { return m_content; }
        void setContentHeight(float height);
        float contentHeight() const { return m_contentHeight; }
        void scrollToTop();
        void scrollBy(float dy);

        bool isScrollContainer() const override { return true; }
        void onPress(CCPoint world) override;
        void onDrag(CCPoint world) override;
        void onRelease(CCPoint world, bool inside) override;
        void onCancel() override;
        void update(float dt) override;

        // Whether a world point lies within the visible (clipped) area.
        bool containsWorld(CCPoint world);

    protected:
        void clampOffset(bool hard);
        void layoutContent();

        cocos2d::CCClippingNode* m_clip = nullptr;
        cocos2d::CCNode* m_content = nullptr;
        VecNode* m_scrollbar = nullptr;
        float m_contentHeight = 0.f;
        float m_offset = 0.f;      // 0 = top
        float m_velocity = 0.f;
        float m_lastDragY = 0.f;
        double m_lastDragTime = 0.0;
        bool m_dragging = false;
        float m_barAlpha = 0.f;
    };
}
