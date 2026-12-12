#include "Widgets.hpp"

#include "../core/State.hpp"
#include "Menu.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/ColorPickPopup.hpp>
#include <Geode/utils/Keyboard.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace iri::ui {

    geode::Label* makeLabel(std::string const& text, float scale, ccColor4F color, bool title) {
        auto label = geode::Label::create(text, title ? "bigFont.fnt" : "chatFont.fnt");
        label->setScale(scale);
        setLabelColor(label, color);
        return label;
    }

    void setLabelColor(geode::Label* label, ccColor4F color) {
        if (!label) return;
        label->setColor(toColor3B(color));
        label->setOpacity(static_cast<GLubyte>(std::clamp(color.a, 0.f, 1.f) * 255));
    }

    bool approach(float& value, float target, float dt, float speed) {
        float diff = target - value;
        if (std::fabs(diff) < 0.001f) {
            value = target;
            return false;
        }
        value += diff * std::min(1.f, dt * speed);
        return true;
    }

    // ============================================================ Interactive

    bool Interactive::init() {
        if (!CCNodeRGBA::init()) return false;
        this->setCascadeOpacityEnabled(true);
        this->setCascadeColorEnabled(false);
        this->setAnchorPoint({0.5f, 0.5f});
        return true;
    }

    bool Interactive::hitTest(CCPoint world) {
        if (!m_enabledWidget) return false;
        auto local = this->convertToNodeSpace(world);
        auto const& size = this->getContentSize();
        return local.x >= 0 && local.y >= 0 && local.x <= size.width && local.y <= size.height;
    }

    // ============================================================ Button

    Button* Button::create(std::string const& text, CCSize size, Style style, std::function<void()> callback) {
        auto ret = new Button();
        if (ret->init() && ret->setup(size, style, std::move(callback))) {
            ret->autorelease();
            ret->m_label = makeLabel(text, 0.5f, theme().text);
            ret->m_label->setPosition(size / 2);
            ret->m_label->setLimitLabelWidth(size.width - 8.f, 0.5f, 0.2f);
            ret->addChild(ret->m_label, 2);
            ret->refresh();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    Button* Button::createIcon(Icon icon, CCSize size, Style style, std::function<void()> callback) {
        auto ret = new Button();
        if (ret->init() && ret->setup(size, style, std::move(callback))) {
            ret->autorelease();
            ret->m_iconType = icon;
            ret->m_icon = ui::createIcon(icon, std::min(size.width, size.height) * 0.55f, theme().text);
            ret->m_icon->setPosition(size / 2);
            ret->addChild(ret->m_icon, 2);
            ret->refresh();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool Button::setup(CCSize size, Style style, std::function<void()> callback) {
        m_style = style;
        m_callback = std::move(callback);
        this->setContentSize(size);
        m_bg = GlassRect::create(size, cardStyle(false));
        m_bg->setAnchorPoint({0, 0});
        m_bg->setPosition({0, 0});
        this->addChild(m_bg, 0);
        return true;
    }

    void Button::refresh() {
        auto const& t = theme();
        GlassStyle s = cardStyle(m_hovered);
        s.radius = std::min(7.f, this->getContentSize().height / 2);
        ccColor4F fg = t.text;
        switch (m_style) {
            case Style::Accent:
                s.top = mixColor(t.accent, rgba(0xFFFFFF), m_hovered ? 0.18f : 0.08f);
                s.bottom = t.accent;
                s.borderTop = rgba(0xFFFFFF, 0.35f);
                s.borderBottom = rgba(0x000000, 0.15f);
                fg = t.onAccent;
                break;
            case Style::Danger:
                s.top = rgba(0xFF4D5E, m_hovered ? 0.95f : 0.8f);
                s.bottom = rgba(0xD93445, m_hovered ? 0.95f : 0.8f);
                s.borderTop = rgba(0xFFFFFF, 0.3f);
                fg = rgba(0xFFFFFF);
                break;
            case Style::Ghost:
                s.top = m_hovered || m_selected ? t.pill : rgba(0, 0);
                s.bottom = s.top;
                s.borderTop = rgba(0, 0);
                s.borderBottom = rgba(0, 0);
                break;
            case Style::Subtle:
            default:
                if (m_selected) {
                    s.top = withAlpha(t.accent, 0.30f);
                    s.bottom = withAlpha(t.accent, 0.22f);
                    s.borderTop = withAlpha(t.accent, 0.7f);
                    s.borderBottom = withAlpha(t.accent, 0.4f);
                }
                break;
        }
        if (m_pressed) {
            s.top = mixColor(s.top, rgba(0x000000, s.top.a), 0.12f);
            s.bottom = mixColor(s.bottom, rgba(0x000000, s.bottom.a), 0.12f);
        }
        m_bg->setStyle(s);
        if (m_label) setLabelColor(m_label, fg);
        if (m_icon) {
            auto icon = m_iconType;
            m_icon->setBuilder([icon, fg](Batch& b, CCSize const& sz) {
                drawIcon(b, icon, CCPoint(sz.width / 2, sz.height / 2), std::min(sz.width, sz.height), fg);
            });
        }
        this->setScale(m_pressed ? 0.96f : 1.f);
    }

    void Button::onPress(CCPoint) {
        m_pressed = true;
        this->refresh();
    }

    void Button::onRelease(CCPoint, bool inside) {
        m_pressed = false;
        this->refresh();
        if (inside && m_callback) {
            // Copy: the callback may destroy this button (rebuilds).
            auto cb = m_callback;
            cb();
        }
    }

    void Button::onCancel() {
        m_pressed = false;
        this->refresh();
    }

    void Button::setHovered(bool hovered) {
        if (hovered == m_hovered) return;
        m_hovered = hovered;
        this->refresh();
    }

    void Button::setText(std::string const& text) {
        if (m_label) m_label->setText(text);
    }

    void Button::setSelected(bool selected) {
        m_selected = selected;
        this->refresh();
    }

    // ============================================================ Checkbox

    Checkbox* Checkbox::create(float size, bool checked, std::function<void(bool)> callback) {
        auto ret = new Checkbox();
        if (!ret->init()) {
            delete ret;
            return nullptr;
        }
        ret->autorelease();
        ret->setContentSize({size, size});
        ret->m_checked = checked;
        ret->m_anim = checked ? 1.f : 0.f;
        ret->m_callback = std::move(callback);
        ret->m_shape = VecNode::create([ret](Batch& b, CCSize const& sz) {
            auto const& t = theme();
            float a = ret->m_anim;
            CCRect rect(0, 0, sz.width, sz.height);
            float radius = sz.width * 0.26f;
            // Unchecked: translucent fill with a 1px border.
            auto base = ret->m_hovered ? mixColor(t.control, rgba(0xFFFFFF, t.control.a + 0.06f), 0.5f) : t.control;
            b.roundRect(rect, radius, base, base);
            b.roundRectBorder(rect, radius, 1.f, withAlpha(t.controlBorder, t.controlBorder.a * (1 - a)), withAlpha(t.controlBorder, t.controlBorder.a * (1 - a)));
            // Checked: accent fill grows from the center (Fluent "pop").
            if (a > 0.001f) {
                float inset = (1 - a) * sz.width * 0.5f;
                CCRect fill(inset, inset, sz.width - inset * 2, sz.height - inset * 2);
                auto top = mixColor(t.accent, rgba(0xFFFFFF), 0.12f);
                b.roundRect(fill, radius * a, withAlpha(top, a), withAlpha(t.accent, a));
                if (a > 0.45f) {
                    float ca = (a - 0.45f) / 0.55f;
                    drawIcon(b, Icon::Check, CCPoint(sz.width / 2, sz.height / 2), sz.width * 0.78f * (0.7f + 0.3f * ca), withAlpha(t.onAccent, ca));
                }
            }
        });
        ret->m_shape->setContentSize({size, size});
        ret->m_shape->setAnchorPoint({0, 0});
        ret->addChild(ret->m_shape);
        ret->scheduleUpdate();
        return ret;
    }

    void Checkbox::onRelease(CCPoint, bool inside) {
        if (!inside) return;
        this->setChecked(!m_checked);
        if (m_callback) {
            auto cb = m_callback;
            cb(m_checked);
        }
    }

    void Checkbox::setChecked(bool checked, bool animate) {
        m_checked = checked;
        if (!animate) {
            m_anim = checked ? 1.f : 0.f;
        }
        m_shape->markDirty();
    }

    void Checkbox::setHovered(bool hovered) {
        m_hovered = hovered;
        m_shape->markDirty();
    }

    void Checkbox::update(float dt) {
        if (approach(m_anim, m_checked ? 1.f : 0.f, dt, 16.f)) {
            m_shape->markDirty();
        }
    }

    // ============================================================ Switch

    Switch* Switch::create(bool on, std::function<void(bool)> callback) {
        auto ret = new Switch();
        if (!ret->init()) {
            delete ret;
            return nullptr;
        }
        ret->autorelease();
        CCSize size(30, 15);
        ret->setContentSize(size);
        ret->m_on = on;
        ret->m_anim = on ? 1.f : 0.f;
        ret->m_callback = std::move(callback);
        ret->m_shape = VecNode::create([ret](Batch& b, CCSize const& sz) {
            auto const& t = theme();
            float a = ret->m_anim;
            CCRect rect(0, 0, sz.width, sz.height);
            float r = sz.height / 2;
            auto off = t.control;
            auto on = t.accent;
            b.roundRect(rect, r, mixColor(off, on, a), mixColor(off, on, a));
            b.roundRectBorder(rect, r, 1.f, withAlpha(t.controlBorder, t.controlBorder.a * (1 - a)), withAlpha(t.controlBorder, t.controlBorder.a * (1 - a)));
            float knobR = r * (0.55f + 0.1f * a);
            float x = r + (sz.width - 2 * r) * a;
            b.circle(CCPoint(x, r), knobR, mixColor(t.controlBorder, t.onAccent, a));
        });
        ret->m_shape->setContentSize(size);
        ret->m_shape->setAnchorPoint({0, 0});
        ret->addChild(ret->m_shape);
        ret->scheduleUpdate();
        return ret;
    }

    void Switch::onRelease(CCPoint, bool inside) {
        if (!inside) return;
        this->setOn(!m_on);
        if (m_callback) {
            auto cb = m_callback;
            cb(m_on);
        }
    }

    void Switch::setOn(bool on, bool animate) {
        m_on = on;
        if (!animate) m_anim = on ? 1.f : 0.f;
        m_shape->markDirty();
    }

    void Switch::update(float dt) {
        if (approach(m_anim, m_on ? 1.f : 0.f, dt, 14.f)) {
            m_shape->markDirty();
        }
    }

    // ============================================================ Slider

    Slider* Slider::create(float width, float min, float max, float step, float value, std::function<void(float)> callback) {
        auto ret = new Slider();
        if (!ret->init()) {
            delete ret;
            return nullptr;
        }
        ret->autorelease();
        CCSize size(width, 16);
        ret->setContentSize(size);
        ret->m_min = min;
        ret->m_max = max;
        ret->m_step = step;
        ret->m_value = std::clamp(value, min, max);
        ret->m_callback = std::move(callback);
        ret->m_shape = VecNode::create([ret](Batch& b, CCSize const& sz) {
            auto const& t = theme();
            float range = ret->m_max - ret->m_min;
            float frac = range > 0 ? (ret->m_value - ret->m_min) / range : 0.f;
            float pad = 7.f;
            float y = sz.height / 2;
            float x0 = pad, x1 = sz.width - pad;
            float x = x0 + (x1 - x0) * frac;
            b.roundRect(CCRect(x0, y - 2, x1 - x0, 4), 2, t.control, t.control);
            b.roundRectBorder(CCRect(x0, y - 2, x1 - x0, 4), 2, 1.f, withAlpha(t.controlBorder, 0.35f), withAlpha(t.controlBorder, 0.35f));
            if (x > x0 + 0.5f) b.roundRect(CCRect(x0, y - 2, x - x0, 4), 2, t.accent, t.accent);
            float knob = ret->m_pressed ? 6.5f : 6.f;
            b.circle(CCPoint(x, y), knob + 1.f, t.light ? rgba(0xFFFFFF) : rgba(0x454A55));
            b.circle(CCPoint(x, y), ret->m_hovered || ret->m_pressed ? knob * 0.62f : knob * 0.5f, t.accent);
        });
        ret->m_shape->setContentSize(size);
        ret->m_shape->setAnchorPoint({0, 0});
        ret->addChild(ret->m_shape);
        return ret;
    }

    void Slider::updateFromPoint(CCPoint world) {
        auto local = this->convertToNodeSpace(world);
        float pad = 7.f;
        float w = this->getContentSize().width - pad * 2;
        float frac = std::clamp((local.x - pad) / std::max(1.f, w), 0.f, 1.f);
        float v = m_min + (m_max - m_min) * frac;
        if (m_step > 0) v = std::round(v / m_step) * m_step;
        v = std::clamp(v, m_min, m_max);
        if (v != m_value) {
            m_value = v;
            m_shape->markDirty();
            if (m_callback) m_callback(m_value);
        }
    }

    void Slider::onPress(CCPoint world) {
        m_pressed = true;
        this->updateFromPoint(world);
        m_shape->markDirty();
    }

    void Slider::onDrag(CCPoint world) {
        this->updateFromPoint(world);
    }

    void Slider::onRelease(CCPoint world, bool) {
        m_pressed = false;
        this->updateFromPoint(world);
        m_shape->markDirty();
    }

    void Slider::setValue(float value) {
        m_value = std::clamp(value, m_min, m_max);
        m_shape->markDirty();
    }

    // ============================================================ Segmented

    static constexpr float SEG_ROW_H = 18.f;
    static constexpr float SEG_ROW_GAP = 3.f;

    float Segmented::heightFor(size_t optionCount) {
        int rows = static_cast<int>((std::max<size_t>(1, optionCount) + 3) / 4);
        return rows * SEG_ROW_H + (rows - 1) * SEG_ROW_GAP;
    }

    Segmented* Segmented::create(float width, std::vector<std::string> const& options, int selected, std::function<void(int)> callback) {
        auto ret = new Segmented();
        if (!ret->init()) {
            delete ret;
            return nullptr;
        }
        ret->autorelease();
        size_t n = std::max<size_t>(1, options.size());
        ret->m_cols = static_cast<int>(std::min<size_t>(n, 4));
        ret->m_rows = static_cast<int>((n + ret->m_cols - 1) / ret->m_cols);
        CCSize size(width, heightFor(n));
        ret->setContentSize(size);
        ret->m_options = options;
        ret->m_selected = std::clamp(selected, 0, std::max(0, static_cast<int>(options.size()) - 1));
        ret->m_animX = static_cast<float>(ret->m_selected % ret->m_cols);
        ret->m_animY = static_cast<float>(ret->m_selected / ret->m_cols);
        ret->m_callback = std::move(callback);
        ret->m_shape = VecNode::create([ret](Batch& b, CCSize const& sz) {
            auto const& t = theme();
            float segW = sz.width / ret->m_cols;
            for (int r = 0; r < ret->m_rows; r++) {
                float y = sz.height - (r + 1) * SEG_ROW_H - r * SEG_ROW_GAP;
                CCRect rect(0, y, sz.width, SEG_ROW_H);
                b.roundRect(rect, SEG_ROW_H / 2, t.control, t.control);
                b.roundRectBorder(rect, SEG_ROW_H / 2, 1.f, withAlpha(t.controlBorder, 0.3f), withAlpha(t.controlBorder, 0.3f));
            }
            float py = sz.height - (ret->m_animY + 1) * SEG_ROW_H - ret->m_animY * SEG_ROW_GAP;
            CCRect pill(ret->m_animX * segW + 1.5f, py + 1.5f, segW - 3.f, SEG_ROW_H - 3.f);
            b.roundRect(pill, (SEG_ROW_H - 3.f) / 2, mixColor(t.accent, rgba(0xFFFFFF), 0.1f), t.accent);
        });
        ret->m_shape->setContentSize(size);
        ret->m_shape->setAnchorPoint({0, 0});
        ret->addChild(ret->m_shape);

        float segW = width / ret->m_cols;
        for (size_t i = 0; i < options.size(); i++) {
            int col = static_cast<int>(i) % ret->m_cols;
            int row = static_cast<int>(i) / ret->m_cols;
            float y = size.height - row * (SEG_ROW_H + SEG_ROW_GAP) - SEG_ROW_H / 2;
            auto label = makeLabel(options[i], 0.42f, theme().text);
            label->setPosition({segW * (col + 0.5f), y});
            label->setLimitLabelWidth(segW - 6.f, 0.42f, 0.15f);
            ret->addChild(label, 2);
            ret->m_labels.push_back(label);
        }
        ret->setSelected(ret->m_selected);
        ret->scheduleUpdate();
        return ret;
    }

    void Segmented::onRelease(CCPoint world, bool inside) {
        if (!inside || m_options.empty()) return;
        auto local = this->convertToNodeSpace(world);
        auto const& size = this->getContentSize();
        float segW = size.width / m_cols;
        int col = std::clamp(static_cast<int>(local.x / segW), 0, m_cols - 1);
        int row = std::clamp(static_cast<int>((size.height - local.y) / (SEG_ROW_H + SEG_ROW_GAP)), 0, m_rows - 1);
        int idx = std::clamp(row * m_cols + col, 0, static_cast<int>(m_options.size()) - 1);
        if (idx != m_selected) {
            this->setSelected(idx);
            if (m_callback) {
                auto cb = m_callback;
                cb(idx);
            }
        }
    }

    void Segmented::setSelected(int index) {
        m_selected = index;
        auto const& t = theme();
        for (size_t i = 0; i < m_labels.size(); i++) {
            setLabelColor(m_labels[i], static_cast<int>(i) == index ? t.onAccent : t.text);
        }
        m_shape->markDirty();
    }

    void Segmented::update(float dt) {
        bool a = approach(m_animX, static_cast<float>(m_selected % m_cols), dt, 16.f);
        bool b = approach(m_animY, static_cast<float>(m_selected / m_cols), dt, 16.f);
        if (a || b) m_shape->markDirty();
    }

    // ============================================================ ColorSwatch

    ColorSwatch* ColorSwatch::create(ccColor3B color, std::function<void(ccColor3B)> callback) {
        auto ret = new ColorSwatch();
        if (!ret->init()) {
            delete ret;
            return nullptr;
        }
        ret->autorelease();
        ret->setContentSize({34, 16});
        ret->m_color = color;
        ret->m_callback = std::move(callback);
        ret->m_shape = VecNode::create([ret](Batch& b, CCSize const& sz) {
            auto const& t = theme();
            CCRect rect(0, 0, sz.width, sz.height);
            auto c = fromColor3B(ret->m_color);
            b.roundRect(rect, sz.height / 2, mixColor(c, rgba(0xFFFFFF), 0.15f), c);
            b.roundRectBorder(rect, sz.height / 2, 1.f, t.borderTop, withAlpha(t.controlBorder, 0.5f));
        });
        ret->m_shape->setContentSize({34, 16});
        ret->m_shape->setAnchorPoint({0, 0});
        ret->addChild(ret->m_shape);
        return ret;
    }

    void ColorSwatch::onRelease(CCPoint, bool inside) {
        if (!inside) return;
        auto popup = geode::ColorPickPopup::create(m_color);
        Ref<ColorSwatch> self = this;
        popup->setCallback([self](ccColor4B const& c) {
            auto c3 = ccc3(c.r, c.g, c.b);
            self->setColor3B(c3);
            if (self->m_callback) self->m_callback(c3);
        });
        popup->show();
        IridiumMenu::suspendFor(popup);
    }

    void ColorSwatch::setColor3B(ccColor3B color) {
        m_color = color;
        m_shape->markDirty();
    }

    // ============================================================ KeyButton

    static KeyButton* s_listening = nullptr;

    KeyButton::~KeyButton() {
        if (s_listening == this) s_listening = nullptr;
    }

    KeyButton* KeyButton::listeningButton() {
        return s_listening;
    }

    std::string KeyButton::keyName(int key) {
        if (key == 0) return "None";
        auto name = geode::Keybind(static_cast<enumKeyCodes>(key), geode::KeyboardModifier::None).toString();
        if (name.empty()) return fmt::format("Key {}", key);
        return name;
    }

    KeyButton* KeyButton::create(int key, std::function<void(int)> callback) {
        auto ret = new KeyButton();
        if (!ret->init()) {
            delete ret;
            return nullptr;
        }
        ret->autorelease();
        CCSize size(64, 17);
        ret->setContentSize(size);
        ret->m_key = key;
        ret->m_callback = std::move(callback);
        ret->m_bg = GlassRect::create(size, cardStyle(false));
        ret->m_bg->setAnchorPoint({0, 0});
        ret->addChild(ret->m_bg);
        ret->m_label = makeLabel("", 0.42f, theme().text);
        ret->m_label->setPosition(size / 2);
        ret->addChild(ret->m_label, 2);
        ret->refresh();
        return ret;
    }

    void KeyButton::refresh() {
        auto const& t = theme();
        auto s = cardStyle(m_hovered);
        s.radius = 5.f;
        if (m_listening) {
            s.top = withAlpha(t.accent, 0.35f);
            s.bottom = withAlpha(t.accent, 0.25f);
            s.borderTop = t.accent;
            s.borderBottom = withAlpha(t.accent, 0.6f);
        }
        m_bg->setStyle(s);
        m_label->setText(m_listening ? std::string("Press a key...") : keyName(m_key));
        m_label->setLimitLabelWidth(this->getContentSize().width - 6.f, 0.42f, 0.15f);
        setLabelColor(m_label, m_listening ? t.accent : t.text);
    }

    void KeyButton::onRelease(CCPoint, bool inside) {
        if (!inside) return;
        this->setListening(!m_listening);
    }

    void KeyButton::setListening(bool listening) {
        if (listening) {
            if (s_listening && s_listening != this) s_listening->setListening(false);
            s_listening = this;
        }
        else if (s_listening == this) {
            s_listening = nullptr;
        }
        m_listening = listening;
        this->refresh();
    }

    void KeyButton::commitKey(int key) {
        m_key = key;
        this->setListening(false);
        if (m_callback) m_callback(key);
    }

    void KeyButton::setKey(int key) {
        m_key = key;
        this->refresh();
    }

    void KeyButton::setHovered(bool hovered) {
        m_hovered = hovered;
        this->refresh();
    }

    // ============================================================ ScrollView

    ScrollView* ScrollView::create(CCSize size) {
        auto ret = new ScrollView();
        if (!ret->init()) {
            delete ret;
            return nullptr;
        }
        ret->autorelease();
        ret->setContentSize(size);
        ret->setAnchorPoint({0, 0});

        auto stencil = CCLayerColor::create(ccc4(255, 255, 255, 255), size.width, size.height);
        ret->m_clip = CCClippingNode::create(stencil);
        ret->m_clip->setContentSize(size);
        ret->addChild(ret->m_clip);

        ret->m_content = CCNodeRGBA::create();
        static_cast<CCNodeRGBA*>(ret->m_content)->setCascadeOpacityEnabled(true);
        ret->m_content->setAnchorPoint({0, 0});
        ret->m_clip->addChild(ret->m_content);

        ret->m_scrollbar = VecNode::create([ret](Batch& b, CCSize const& sz) {
            float viewH = sz.height;
            float contentH = ret->m_contentHeight;
            if (contentH <= viewH + 0.5f || ret->m_barAlpha <= 0.01f) return;
            float barH = std::max(16.f, viewH * viewH / contentH);
            float maxOff = contentH - viewH;
            float frac = std::clamp(ret->m_offset / maxOff, 0.f, 1.f);
            float y = (viewH - barH) * (1 - frac);
            auto c = withAlpha(theme().subtext, 0.55f * ret->m_barAlpha);
            b.roundRect(CCRect(sz.width - 3.5f, y, 2.5f, barH), 1.25f, c, c);
        });
        ret->m_scrollbar->setContentSize(size);
        ret->m_scrollbar->setAnchorPoint({0, 0});
        ret->addChild(ret->m_scrollbar, 10);

        ret->layoutContent();
        ret->scheduleUpdate();
        return ret;
    }

    void ScrollView::setContentHeight(float height) {
        m_contentHeight = height;
        m_content->setContentSize({this->getContentSize().width, height});
        this->clampOffset(true);
        this->layoutContent();
    }

    void ScrollView::scrollToTop() {
        m_offset = 0;
        m_velocity = 0;
        this->layoutContent();
    }

    void ScrollView::scrollBy(float dy) {
        m_offset += dy;
        m_velocity = 0;
        m_barAlpha = 1.f;
        this->clampOffset(true);
        this->layoutContent();
    }

    void ScrollView::layoutContent() {
        float viewH = this->getContentSize().height;
        m_content->setPosition({0, viewH - m_contentHeight + m_offset});
        m_scrollbar->markDirty();
    }

    void ScrollView::clampOffset(bool hard) {
        float maxOff = std::max(0.f, m_contentHeight - this->getContentSize().height);
        if (hard) m_offset = std::clamp(m_offset, 0.f, maxOff);
    }

    bool ScrollView::containsWorld(CCPoint world) {
        auto local = this->convertToNodeSpace(world);
        auto const& size = this->getContentSize();
        return local.x >= 0 && local.y >= 0 && local.x <= size.width && local.y <= size.height;
    }

    void ScrollView::onPress(CCPoint world) {
        m_dragging = true;
        m_velocity = 0;
        m_lastDragY = world.y;
        m_lastDragTime = state::now();
    }

    void ScrollView::onDrag(CCPoint world) {
        float dy = world.y - m_lastDragY;
        double t = state::now();
        double dt = std::max(1e-3, t - m_lastDragTime);
        float maxOff = std::max(0.f, m_contentHeight - this->getContentSize().height);
        // Rubber-band resistance when overscrolling.
        if (m_offset < 0 || m_offset > maxOff) dy *= 0.4f;
        m_offset += dy;
        m_velocity = m_velocity * 0.3f + static_cast<float>(dy / dt) * 0.7f;
        m_lastDragY = world.y;
        m_lastDragTime = t;
        m_barAlpha = 1.f;
        this->layoutContent();
    }

    void ScrollView::onRelease(CCPoint, bool) {
        m_dragging = false;
        if (state::now() - m_lastDragTime > 0.08) m_velocity = 0;
    }

    void ScrollView::onCancel() {
        m_dragging = false;
    }

    void ScrollView::update(float dt) {
        float maxOff = std::max(0.f, m_contentHeight - this->getContentSize().height);
        bool changed = false;
        if (!m_dragging) {
            if (std::fabs(m_velocity) > 1.f) {
                m_offset += m_velocity * dt;
                m_velocity *= std::pow(0.02f, dt);
                changed = true;
            }
            else {
                m_velocity = 0;
            }
            if (m_offset < 0) {
                m_offset += (0 - m_offset) * std::min(1.f, dt * 14.f);
                if (m_offset > -0.3f) m_offset = 0;
                m_velocity = 0;
                changed = true;
            }
            else if (m_offset > maxOff) {
                m_offset += (maxOff - m_offset) * std::min(1.f, dt * 14.f);
                if (m_offset < maxOff + 0.3f) m_offset = maxOff;
                m_velocity = 0;
                changed = true;
            }
            if (m_barAlpha > 0) {
                m_barAlpha = std::max(0.f, m_barAlpha - dt * 1.2f);
                m_scrollbar->markDirty();
            }
        }
        if (changed) {
            m_barAlpha = 1.f;
            this->layoutContent();
        }
    }
}
