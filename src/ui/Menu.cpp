#include "Menu.hpp"

#include "../core/Settings.hpp"
#include "../core/State.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/OverlayManager.hpp>

#include <algorithm>
#include <cctype>
#include <unordered_map>
#include <cmath>

using namespace geode::prelude;

namespace iri::ui {

    static IridiumMenu* s_instance = nullptr;
    static bool s_typing = false;

    static std::string toLower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    static bool nodeVisibleChain(CCNode* node) {
        for (auto* n = node; n; n = n->getParent()) {
            if (!n->isVisible()) return false;
        }
        return true;
    }

    static Icon categoryIcon(Category cat) {
        switch (cat) {
            case Category::Global: return Icon::Global;
            case Category::Level: return Icon::Level;
            case Category::Bypass: return Icon::Bypass;
            case Category::Player: return Icon::Player;
            case Category::Bot: return Icon::Bot;
            case Category::Creator: return Icon::Creator;
            case Category::Labels: return Icon::Labels;
            case Category::Shortcuts: return Icon::Shortcuts;
            case Category::Interface: return Icon::Interface;
            default: return Icon::Global;
        }
    }

    // A transparent tap target used for nav items.
    class TapArea : public Interactive {
    public:
        static TapArea* create(CCSize size, std::function<void()> callback) {
            auto ret = new TapArea();
            if (ret->init()) {
                ret->autorelease();
                ret->setContentSize(size);
                ret->setAnchorPoint({0, 0});
                ret->m_callback = std::move(callback);
                return ret;
            }
            delete ret;
            return nullptr;
        }
        void onRelease(CCPoint, bool inside) override {
            if (inside && m_callback) {
                auto cb = m_callback;
                cb();
            }
        }
        void setHovered(bool hovered) override {
            m_hovered = hovered;
            if (m_onHover) m_onHover(hovered);
        }
        std::function<void(bool)> m_onHover;

    private:
        std::function<void()> m_callback;
    };

    // Invisible grab area that moves a floating panel (columns, toolbar, sheet).
    class DragHandle : public Interactive {
    public:
        static DragHandle* create(CCSize size, CCNode* panel, std::function<void()> onMoved) {
            auto ret = new DragHandle();
            if (ret->init()) {
                ret->autorelease();
                ret->setContentSize(size);
                ret->setAnchorPoint({0, 0});
                ret->m_panel = panel;
                ret->m_onMoved = std::move(onMoved);
                return ret;
            }
            delete ret;
            return nullptr;
        }
        bool capturesDrag() const override { return true; }
        void onPress(CCPoint world) override {
            m_start = world;
            m_origin = m_panel->getPosition();
            m_moved = false;
            if (s_instance) s_instance->raisePanel(m_panel);
        }
        void onDrag(CCPoint world) override {
            auto delta = world - m_start;
            if (!m_moved && ccpLength(delta) < 3.f) return;
            m_moved = true;
            auto win = CCDirector::sharedDirector()->getWinSize();
            auto pos = m_origin + delta;
            pos.x = std::clamp(pos.x, -m_panel->getContentSize().width * m_panel->getScale() * 0.6f, win.width - 24.f);
            pos.y = std::clamp(pos.y, 16.f, win.height + m_panel->getContentSize().height * m_panel->getScale() * 0.5f);
            m_panel->setPosition(pos);
        }
        void onRelease(CCPoint, bool) override {
            if (m_moved && m_onMoved) m_onMoved();
            m_moved = false;
        }

    private:
        CCNode* m_panel = nullptr;
        std::function<void()> m_onMoved;
        CCPoint m_start;
        CCPoint m_origin;
        bool m_moved = false;
    };

    // Small circular (i) button that shows the module description.
    class InfoDot : public Interactive {
    public:
        static InfoDot* create(std::string text) {
            auto ret = new InfoDot();
            if (ret->init()) {
                ret->autorelease();
                ret->setContentSize({13, 13});
                ret->setTooltip(std::move(text));
                ret->m_shape = VecNode::create([ret](Batch& b, CCSize const& sz) {
                    auto const& t = theme();
                    auto col = ret->m_hovered ? t.accent : withAlpha(t.subtext, 0.9f);
                    drawIcon(b, Icon::Info, CCPoint(sz.width / 2, sz.height / 2), sz.width, col);
                });
                ret->m_shape->setContentSize({13, 13});
                ret->m_shape->setAnchorPoint({0, 0});
                ret->addChild(ret->m_shape);
                return ret;
            }
            delete ret;
            return nullptr;
        }
        bool hitTest(CCPoint world) override {
            // Slightly larger touch target than the glyph.
            auto local = this->convertToNodeSpace(world);
            return local.x >= -4 && local.y >= -5 && local.x <= 17 && local.y <= 18;
        }
        void setHovered(bool hovered) override {
            m_hovered = hovered;
            m_shape->markDirty();
        }
        void onRelease(CCPoint, bool inside) override {
            if (!inside || !s_instance) return;
            s_instance->showTooltip(this, m_tooltip);
        }

    private:
        VecNode* m_shape = nullptr;
    };

    // One MegaHack/Eclipse-style module row: [checkbox] Name (i) ......... [gear]
    class ModuleRow : public Interactive {
    public:
        static ModuleRow* create(ModuleDef* module, CCSize size, bool showCategory, bool compact = false) {
            auto ret = new ModuleRow();
            ret->m_compact = compact;
            if (ret->init() && ret->setup(module, size, showCategory)) {
                ret->autorelease();
                return ret;
            }
            delete ret;
            return nullptr;
        }

        bool setup(ModuleDef* module, CCSize size, bool showCategory) {
            m_module = module;
            this->setContentSize(size);
            this->setAnchorPoint({0, 0});
            auto const& t = theme();

            m_bg = GlassRect::create(size, this->rowStyle(false));
            m_bg->setAnchorPoint({0, 0});
            this->addChild(m_bg);

            if (m_compact) return this->setupCompact(module, size);

            float x = 8.f;
            if (module->toggle) {
                m_check = Checkbox::create(14.f, module->toggle->get(), [module](bool v) {
                    module->toggle->set(v);
                    if (module->onToggle) module->onToggle(v);
                    if (s_instance) s_instance->refreshStatus();
                });
                m_check->setPosition({x + 7, size.height / 2});
                this->addChild(m_check, 2);
                x += 21.f;
            }

            float rightReserve = 8.f;
            if (module->inlineKey) rightReserve += 66.f;
            else if (module->hasSettings()) rightReserve += 20.f;
            if (showCategory) rightReserve += 40.f;

            m_name = makeLabel(module->name, 0.5f, t.text);
            m_name->setAnchorPoint({0, 0.5f});
            m_name->setPosition({x, size.height / 2 + 0.5f});
            float maxName = size.width - x - rightReserve - 20.f;
            m_name->setLimitLabelWidth(maxName, 0.5f, 0.25f);
            this->addChild(m_name, 2);

            float nameW = m_name->getScaledContentSize().width;
            if (!module->description.empty()) {
                auto info = InfoDot::create(module->description);
                info->setPosition({x + nameW + 10.f, size.height / 2});
                this->addChild(info, 3);
            }

            if (module->inlineKey) {
                auto opt = module->inlineKey;
                auto key = KeyButton::create(opt->get(), [opt](int k) { opt->set(k); });
                key->setPosition({size.width - 8.f - 32.f, size.height / 2});
                this->addChild(key, 3);
            }
            else if (module->hasSettings()) {
                auto gear = Button::createIcon(Icon::Gear, {18, 18}, Button::Style::Ghost, [module] {
                    if (s_instance) s_instance->openSettings(module);
                });
                gear->setPosition({size.width - 8.f - 9.f, size.height / 2});
                this->addChild(gear, 3);
            }

            if (showCategory) {
                auto tag = makeLabel(categoryName(module->category), 0.36f, t.subtext);
                tag->setAnchorPoint({1, 0.5f});
                float tagX = size.width - 8.f - (module->inlineKey ? 66.f : (module->hasSettings() ? 22.f : 0.f));
                tag->setPosition({tagX, size.height / 2});
                this->addChild(tag, 2);
            }
            return true;
        }

        // MegaHack-style compact row for the PC column layout:
        // [check] Name ................ [gear]   (description shown on hover)
        bool setupCompact(ModuleDef* module, CCSize size) {
            auto const& t = theme();
            this->setTooltip(module->description);
            float x = 5.f;
            if (module->toggle) {
                m_check = Checkbox::create(11.f, module->toggle->get(), [module](bool v) {
                    module->toggle->set(v);
                    if (module->onToggle) module->onToggle(v);
                    if (s_instance) s_instance->refreshStatus();
                });
                m_check->setPosition({x + 5.5f, size.height / 2});
                this->addChild(m_check, 2);
                x += 15.f;
            }
            float right = 4.f;
            if (module->inlineKey) {
                auto opt = module->inlineKey;
                auto key = KeyButton::create(opt->get(), [opt](int k) { opt->set(k); });
                key->setScale(0.72f);
                key->setPosition({size.width - 4.f - 64.f * 0.72f / 2, size.height / 2});
                this->addChild(key, 3);
                right += 64.f * 0.72f + 3.f;
            }
            else if (module->hasSettings()) {
                auto gear = Button::createIcon(Icon::Gear, {14, 14}, Button::Style::Ghost, [module] {
                    if (s_instance) s_instance->openSettings(module);
                });
                gear->setPosition({size.width - 4.f - 7.f, size.height / 2});
                this->addChild(gear, 3);
                right += 16.f;
            }
            m_name = makeLabel(module->name, 0.44f, t.text);
            m_name->setAnchorPoint({0, 0.5f});
            m_name->setPosition({x, size.height / 2 + 0.5f});
            m_name->setLimitLabelWidth(size.width - x - right - 2.f, 0.44f, 0.2f);
            this->addChild(m_name, 2);
            return true;
        }

        GlassStyle rowStyle(bool hovered) {
            auto s = cardStyle(hovered);
            if (m_compact) {
                s.radius = 5.f;
                if (!hovered) {
                    s.top = withAlpha(s.top, s.top.a * 0.6f);
                    s.bottom = withAlpha(s.bottom, s.bottom.a * 0.6f);
                    s.borderTop = withAlpha(s.borderTop, s.borderTop.a * 0.5f);
                    s.borderBottom = withAlpha(s.borderBottom, 0);
                }
            }
            return s;
        }

        void setHovered(bool hovered) override {
            if (hovered == m_hovered) return;
            m_hovered = hovered;
            m_bg->setStyle(this->rowStyle(hovered));
        }

        void onPress(CCPoint) override {
            this->setScale(0.985f);
        }

        void onCancel() override {
            this->setScale(1.f);
        }

        void onRelease(CCPoint, bool inside) override {
            this->setScale(1.f);
            if (!inside) return;
            if (m_check) {
                m_check->onRelease(CCPoint(), true);
            }
            else if (m_module->hasSettings() && s_instance) {
                s_instance->openSettings(m_module);
            }
        }

    private:
        bool m_compact = false;
        ModuleDef* m_module = nullptr;
        GlassRect* m_bg = nullptr;
        Checkbox* m_check = nullptr;
        geode::Label* m_name = nullptr;
    };

    // ============================================================ PanelBuilder

    PanelBuilder::PanelBuilder(IridiumMenu* menu, ScrollView* scroll, float width)
        : m_menu(menu), m_scroll(scroll), m_width(width) {}

    void PanelBuilder::add(CCNode* row, float height) {
        m_rows.push_back({row, height});
        m_scroll->content()->addChild(row);
    }

    void PanelBuilder::spacer(float height) {
        auto node = CCNode::create();
        node->setContentSize({m_width, height});
        this->add(node, height);
    }

    void PanelBuilder::section(std::string const& title) {
        auto node = CCNodeRGBA::create();
        node->setCascadeOpacityEnabled(true);
        node->setContentSize({m_width, 20});
        auto label = makeLabel(title, 0.34f, theme().subtext, true);
        label->setAnchorPoint({0, 0.5f});
        label->setPosition({4, 9});
        node->addChild(label);
        this->add(node, 20);
    }

    void PanelBuilder::text(std::string const& text, bool subtle) {
        auto node = CCNodeRGBA::create();
        node->setCascadeOpacityEnabled(true);
        auto label = makeLabel(text, 0.44f, subtle ? theme().subtext : theme().text);
        label->setMaxWidth((m_width - 8.f) / 0.44f);
        label->setAnchorPoint({0, 1});
        float h = label->getScaledContentSize().height + 6.f;
        label->setPosition({4, h - 2.f});
        node->setContentSize({m_width, h});
        node->addChild(label);
        this->add(node, h);
    }

    void PanelBuilder::buttons(std::vector<std::pair<std::string, std::function<void()>>> const& buttons, int accentIndex) {
        auto node = CCNodeRGBA::create();
        node->setCascadeOpacityEnabled(true);
        float h = 24.f;
        node->setContentSize({m_width, h});
        size_t n = std::max<size_t>(1, buttons.size());
        float gap = 5.f;
        float bw = (m_width - gap * (n - 1)) / n;
        for (size_t i = 0; i < buttons.size(); i++) {
            auto style = static_cast<int>(i) == accentIndex ? Button::Style::Accent : Button::Style::Subtle;
            auto btn = Button::create(buttons[i].first, {bw, 20}, style, buttons[i].second);
            btn->setPosition({bw / 2 + i * (bw + gap), h / 2});
            node->addChild(btn);
        }
        this->add(node, h);
    }

    geode::TextInput* PanelBuilder::input(
        std::string const& label, std::string const& placeholder, std::string const& value,
        std::function<void(std::string const&)> onChange
    ) {
        auto node = CCNodeRGBA::create();
        node->setCascadeOpacityEnabled(true);
        float h = 26.f;
        node->setContentSize({m_width, h});
        float inputX = 4.f;
        if (!label.empty()) {
            auto lbl = makeLabel(label, 0.46f, theme().text);
            lbl->setAnchorPoint({0, 0.5f});
            lbl->setPosition({4, h / 2});
            lbl->setLimitLabelWidth(m_width * 0.4f, 0.46f, 0.2f);
            node->addChild(lbl);
            inputX = m_width * 0.42f;
        }
        float inputW = m_width - inputX - 2.f;
        auto bg = GlassRect::create({inputW, 20}, cardStyle(false));
        bg->setAnchorPoint({0, 0.5f});
        bg->setPosition({inputX, h / 2});
        node->addChild(bg);

        auto input = geode::TextInput::create(inputW - 6.f, placeholder, "chatFont.fnt");
        input->hideBG();
        input->setCommonFilter(geode::CommonFilter::Any);
        input->setString(value);
        input->setPosition({inputX + inputW / 2, h / 2});
        input->setScale(0.85f);
        auto tc = toColor3B(theme().text);
        input->setTextColor(ccc4(tc.r, tc.g, tc.b, 255));
        input->setCallback([onChange](std::string const& v) { onChange(v); });
        node->addChild(input, 2);
        m_menu->registerTextInput(input);
        this->add(node, h);
        return input;
    }

    void PanelBuilder::listItem(
        std::string const& title, std::string const& subtitle, bool selected,
        std::function<void()> onSelect,
        std::vector<std::pair<Icon, std::function<void()>>> const& actions
    ) {
        float h = 30.f;
        auto row = TapArea::create({m_width, h}, std::move(onSelect));
        auto bg = GlassRect::create({m_width, h - 3.f}, cardStyle(false));
        bg->setAnchorPoint({0, 0});
        bg->setPosition({0, 1.5f});
        if (selected) {
            auto s = cardStyle(false);
            s.top = withAlpha(theme().accent, 0.22f);
            s.bottom = withAlpha(theme().accent, 0.14f);
            s.borderTop = withAlpha(theme().accent, 0.6f);
            bg->setStyle(s);
        }
        row->addChild(bg);
        row->m_onHover = [bg, selected](bool hovered) {
            if (!selected) bg->setStyle(cardStyle(hovered));
        };

        auto t = makeLabel(title, 0.48f, theme().text);
        t->setAnchorPoint({0, 0.5f});
        t->setPosition({8, subtitle.empty() ? h / 2 : h / 2 + 5});
        float actionsW = actions.size() * 22.f + 6.f;
        t->setLimitLabelWidth(m_width - actionsW - 14.f, 0.48f, 0.2f);
        row->addChild(t, 2);
        if (!subtitle.empty()) {
            auto s = makeLabel(subtitle, 0.36f, theme().subtext);
            s->setAnchorPoint({0, 0.5f});
            s->setPosition({8, h / 2 - 6});
            s->setLimitLabelWidth(m_width - actionsW - 14.f, 0.36f, 0.15f);
            row->addChild(s, 2);
        }
        float x = m_width - 13.f;
        for (auto it = actions.rbegin(); it != actions.rend(); ++it) {
            auto btn = Button::createIcon(it->first, {20, 20}, Button::Style::Ghost, it->second);
            btn->setPosition({x, h / 2});
            row->addChild(btn, 3);
            x -= 22.f;
        }
        this->add(row, h);
    }

    void PanelBuilder::option(SubOption const& opt) {
        auto const& t = theme();
        using Kind = SubOption::Kind;
        if (opt.kind == Kind::Note) {
            this->text(opt.label, true);
            return;
        }

        float h = 26.f;
        if (opt.kind == Kind::Choice) h = std::max(h, Segmented::heightFor(opt.choices.size()) + 8.f);
        auto node = CCNodeRGBA::create();
        node->setCascadeOpacityEnabled(true);
        node->setContentSize({m_width, h});

        if (opt.kind == Kind::Button) {
            auto btn = Button::create(opt.label, {m_width, 20}, Button::Style::Subtle, opt.action);
            btn->setPosition({m_width / 2, h / 2});
            node->addChild(btn);
            this->add(node, h);
            return;
        }

        auto label = makeLabel(opt.label, 0.46f, t.text);
        label->setAnchorPoint({0, 0.5f});
        label->setPosition({4, h / 2});
        label->setLimitLabelWidth(m_width * 0.36f, 0.46f, 0.2f);
        node->addChild(label);

        float ctrlX = m_width * 0.38f;
        float ctrlW = m_width - ctrlX - 2.f;

        switch (opt.kind) {
            case Kind::Toggle: {
                auto o = opt.boolOpt;
                auto sw = Switch::create(o->get(), [o](bool v) {
                    o->set(v);
                    if (s_instance) s_instance->refreshStatus();
                });
                sw->setPosition({m_width - 2.f - 15.f, h / 2});
                node->addChild(sw);
                break;
            }
            case Kind::Slider:
            case Kind::IntSlider: {
                bool isInt = opt.kind == Kind::IntSlider;
                float value = isInt ? static_cast<float>(opt.intOpt->get()) : opt.floatOpt->get();
                float inputW = 42.f;
                auto bg = GlassRect::create({inputW, 18}, cardStyle(false));
                bg->setAnchorPoint({1, 0.5f});
                bg->setPosition({m_width - 2.f, h / 2});
                node->addChild(bg);

                auto input = geode::TextInput::create(inputW - 4.f, "0", "chatFont.fnt");
                input->hideBG();
                input->setNumericMode(true);
                input->setCommonFilter(isInt ? geode::CommonFilter::Int : geode::CommonFilter::Float);
                input->setScale(0.8f);
                input->setPosition({m_width - 2.f - inputW / 2, h / 2});
                auto fmtValue = [isInt](float v) {
                    return isInt ? fmt::format("{}", static_cast<int>(std::round(v))) : fmt::format("{:.2f}", v);
                };
                input->setString(fmtValue(value));
                node->addChild(input, 2);
                m_menu->registerTextInput(input);

                auto intOpt = opt.intOpt;
                auto floatOpt = opt.floatOpt;
                float mn = opt.min, mx = opt.max;
                auto* inputRef = input; // siblings in the same row: destroyed together
                auto apply = [intOpt, floatOpt, isInt](float v) {
                    if (isInt) intOpt->set(static_cast<int>(std::round(v)));
                    else floatOpt->set(v);
                    if (s_instance) s_instance->refreshStatus();
                };
                // Slider -> option + numeric input; input -> option + slider.
                auto slider2 = Slider::create(ctrlW - inputW - 6.f, mn, mx, isInt ? 1.f : opt.step, value,
                    [apply, inputRef, fmtValue](float v) {
                        apply(v);
                        inputRef->setString(fmtValue(v));
                    });
                slider2->setAnchorPoint({0, 0.5f});
                slider2->setPosition({ctrlX, h / 2});
                node->addChild(slider2);
                auto* slider2Ref = slider2;
                input->setCallback([apply, slider2Ref, mn, mx](std::string const& s) {
                    auto parsed = geode::utils::numFromString<float>(s);
                    if (!parsed) return;
                    float v = std::clamp(parsed.unwrap(), mn, mx);
                    slider2Ref->setValue(v);
                    apply(v);
                });
                break;
            }
            case Kind::Choice: {
                auto o = opt.intOpt;
                auto seg = Segmented::create(ctrlW, opt.choices, o->get(), [o](int v) {
                    o->set(v);
                    if (s_instance) s_instance->refreshStatus();
                });
                seg->setAnchorPoint({0, 0.5f});
                seg->setPosition({ctrlX, h / 2});
                node->addChild(seg);
                break;
            }
            case Kind::Color: {
                auto o = opt.colorOpt;
                auto sw = ColorSwatch::create(o->get(), [o](ccColor3B c) { o->set(c); });
                sw->setAnchorPoint({1, 0.5f});
                sw->setPosition({m_width - 2.f, h / 2});
                node->addChild(sw);
                break;
            }
            case Kind::Key: {
                auto o = opt.intOpt;
                auto kb = KeyButton::create(o->get(), [o](int k) { o->set(k); });
                kb->setAnchorPoint({1, 0.5f});
                kb->setPosition({m_width - 2.f, h / 2});
                node->addChild(kb);
                break;
            }
            case Kind::Text: {
                auto o = opt.stringOpt;
                auto bg = GlassRect::create({ctrlW, 20}, cardStyle(false));
                bg->setAnchorPoint({0, 0.5f});
                bg->setPosition({ctrlX, h / 2});
                node->addChild(bg);
                auto input = geode::TextInput::create(ctrlW - 6.f, opt.label, "chatFont.fnt");
                input->hideBG();
                input->setCommonFilter(geode::CommonFilter::Any);
                input->setString(o->get());
                input->setScale(0.85f);
                input->setPosition({ctrlX + ctrlW / 2, h / 2});
                input->setCallback([o](std::string const& v) { o->set(v); });
                node->addChild(input, 2);
                m_menu->registerTextInput(input);
                break;
            }
            case Kind::Presets: {
                auto o = opt.floatOpt;
                size_t n = std::max<size_t>(1, opt.presets.size());
                float gap = 3.f;
                float bw = (ctrlW - gap * (n - 1)) / n;
                for (size_t i = 0; i < opt.presets.size(); i++) {
                    float v = opt.presets[i].second;
                    auto btn = Button::create(opt.presets[i].first, {bw, 18}, Button::Style::Subtle, [o, v] {
                        o->set(v);
                        if (s_instance) s_instance->requestSettingsRebuild();
                    });
                    btn->setSelected(std::fabs(o->get() - v) < 0.001f);
                    btn->setPosition({ctrlX + bw / 2 + i * (bw + gap), h / 2});
                    node->addChild(btn);
                }
                break;
            }
            default: break;
        }
        this->add(node, h);
    }

    void PanelBuilder::requestRebuild() {
        m_menu->requestSettingsRebuild();
    }

    void PanelBuilder::finish() {
        float total = 4.f;
        for (auto& [node, h] : m_rows) total += h + 3.f;
        m_scroll->setContentHeight(total);
        float y = total - 2.f;
        for (auto& [node, h] : m_rows) {
            y -= h;
            node->setAnchorPoint({0, 0});
            node->setPosition({0, y});
            y -= 3.f;
        }
    }

    // ============================================================ IridiumMenu

    IridiumMenu* IridiumMenu::get() {
        return s_instance;
    }

    bool IridiumMenu::isOpen() {
        return s_instance && !s_instance->m_closing;
    }

    void IridiumMenu::open() {
        if (s_instance) {
            if (s_instance->m_closing) {
                s_instance->stopAllActions();
                s_instance->removeFromParent();
                s_instance = nullptr;
            }
            else {
                return;
            }
        }
        auto menu = new IridiumMenu();
        if (!menu->init()) {
            delete menu;
            return;
        }
        menu->autorelease();
        s_instance = menu;
        OverlayManager::get()->addChild(menu, 1000);
        menu->animateOpen();
    }

    void IridiumMenu::close() {
        if (!s_instance || s_instance->m_closing) return;
        s_instance->animateClose();
    }

    void IridiumMenu::toggle() {
        if (isOpen()) close();
        else open();
    }

    void IridiumMenu::suspendFor(CCNode* popup) {
        if (!s_instance || !popup) return;
        s_instance->m_suspendedFor = popup;
        s_instance->setVisible(false);
    }

    IridiumMenu::~IridiumMenu() {
        if (s_instance == this) s_instance = nullptr;
        s_typing = false;
    }

    void IridiumMenu::onExit() {
        if (auto kb = KeyButton::listeningButton()) kb->setListening(false);
        CCLayer::onExit();
        if (s_instance == this) s_instance = nullptr;
    }

    bool IridiumMenu::init() {
        if (!CCLayer::init()) return false;
        this->setID("iridium-menu"_spr);
        auto win = CCDirector::sharedDirector()->getWinSize();
        this->setContentSize(win);

        m_scrim = CCLayerColor::create(ccc4(0, 0, 0, 0), win.width, win.height);
        this->addChild(m_scrim, -1);

        this->buildWindow();
        this->setTouchEnabled(true);
        this->setKeypadEnabled(true);
        this->scheduleUpdate();
        return true;
    }

    void IridiumMenu::registerWithTouchDispatcher() {
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -9999, true);
    }

    float IridiumMenu::windowScale() const {
        if (m_columnsMode) return 1.f;
        return std::clamp(opt::menuScale.get(), 0.6f, 1.6f);
    }

    void IridiumMenu::raisePanel(CCNode* panel) {
        if (!panel || !panel->getParent()) return;
        panel->getParent()->reorderChild(panel, ++m_panelZ);
    }

    void IridiumMenu::buildWindow() {
        auto win = CCDirector::sharedDirector()->getWinSize();
#ifdef GEODE_IS_DESKTOP
        m_columnsMode = opt::menuLayout.get() == 0;
#else
        m_columnsMode = false;
#endif
        m_grid = nullptr;
        m_contentTitle = nullptr;
        m_contentCount = nullptr;
        m_selPill = nullptr;
        m_selBar = nullptr;
        m_navItems.clear();
        m_navLabels.clear();
        m_navIcons.clear();
        m_columns.clear();
        m_toolbar = nullptr;

        if (m_columnsMode) {
            m_size = win;
            m_window = CCNodeRGBA::create();
            m_window->setCascadeOpacityEnabled(true);
            m_window->setContentSize(win);
            m_window->setAnchorPoint({0.5f, 0.5f});
            m_window->ignoreAnchorPointForPosition(false);
            m_window->setPosition(win / 2);
            this->addChild(m_window);

            this->buildColumns();
            this->buildToolbar();

            m_tooltip = CCNodeRGBA::create();
            m_tooltip->setCascadeOpacityEnabled(true);
            m_tooltip->setVisible(false);
            m_window->addChild(m_tooltip, 1000000);
            this->refreshStatus();
            return;
        }

        float scale = std::clamp(opt::menuScale.get(), 0.6f, 1.6f);
        float maxW = (win.width - 16.f) / scale;
        float maxH = (win.height - 14.f) / scale;
        m_size = CCSize(
            std::min(maxW, std::clamp(opt::menuWidth.get(), 380.f, 760.f)),
            std::min(maxH, std::clamp(opt::menuHeight.get(), 220.f, 440.f))
        );
        m_sidebarW = std::clamp(m_size.width * 0.19f, 84.f, 104.f);

        m_window = CCNodeRGBA::create();
        m_window->setCascadeOpacityEnabled(true);
        m_window->setContentSize(m_size);
        m_window->setAnchorPoint({0.5f, 0.5f});
        m_window->ignoreAnchorPointForPosition(false);
        m_window->setPosition(win / 2);
        m_window->setScale(scale);
        this->addChild(m_window);

        m_bg = GlassRect::create(m_size, windowStyle());
        m_bg->setAnchorPoint({0, 0});
        m_window->addChild(m_bg, 0);

        this->buildHeader();
        this->buildSidebar();
        this->buildContent();

        m_tooltip = CCNodeRGBA::create();
        m_tooltip->setCascadeOpacityEnabled(true);
        m_tooltip->setVisible(false);
        m_window->addChild(m_tooltip, 100);

        this->selectCategory(m_category, false);
        this->refreshStatus();
    }

    void IridiumMenu::buildHeader() {
        auto const& t = theme();
        float y = m_size.height - m_headerH / 2;

        // Header strip + hairline separator.
        auto strip = VecNode::create([this](Batch& b, CCSize const& sz) {
            auto const& t = theme();
            b.roundRect(CCRect(1, 0, sz.width - 2, sz.height - 1), 13.f, t.header, withAlpha(t.header, 0));
            b.line(CCPoint(10, 0.5f), CCPoint(sz.width - 10, 0.5f), 1.f, withAlpha(t.borderBottom, std::max(0.06f, t.borderBottom.a * 1.6f)), false);
        });
        strip->setContentSize({m_size.width, m_headerH});
        strip->setAnchorPoint({0, 0});
        strip->setPosition({0, m_size.height - m_headerH});
        m_window->addChild(strip, 1);

        // Logo cube.
        auto logo = CCSprite::create(t.light ? "iridium-cube.png"_spr : "iridium-cube-light.png"_spr);
        if (logo) {
            float target = 21.f;
            logo->setScale(target / std::max(1.f, logo->getContentSize().height));
            logo->setPosition({18.f, y});
            m_window->addChild(logo, 2);
        }

        auto title = makeLabel("Iridium Menu", 0.42f, t.text, true);
        title->setAnchorPoint({0, 0.5f});
        title->setPosition({33.f, y + 1});
        m_window->addChild(title, 2);
        float titleEnd = 33.f + title->getScaledContentSize().width;

        // Version badge: v1.0.0 • 2.2091
        {
            auto ver = makeLabel(Mod::get()->getVersion().toVString(), 0.36f, t.subtext);
            auto gd = makeLabel("2.2091", 0.36f, t.subtext);
            float w = ver->getScaledContentSize().width + gd->getScaledContentSize().width + 22.f;
            auto pill = GlassRect::create({w, 14}, cardStyle(false));
            auto ps = cardStyle(false);
            ps.radius = 7.f;
            pill->setStyle(ps);
            pill->setAnchorPoint({0, 0.5f});
            pill->setPosition({titleEnd + 7.f, y});
            m_window->addChild(pill, 2);
            ver->setAnchorPoint({0, 0.5f});
            ver->setPosition({6.f, 7.f});
            pill->addChild(ver);
            float dotX = 6.f + ver->getScaledContentSize().width + 5.f;
            auto dot = VecNode::create([](Batch& b, CCSize const& sz) {
                b.circle(CCPoint(sz.width / 2, sz.height / 2), 1.3f, theme().subtext);
            });
            dot->setContentSize({4, 4});
            dot->setPosition({dotX, 7.f});
            pill->addChild(dot);
            gd->setAnchorPoint({0, 0.5f});
            gd->setPosition({dotX + 5.f, 7.f});
            pill->addChild(gd);
        }

        // Close button.
        auto closeBtn = Button::createIcon(Icon::Close, {22, 22}, Button::Style::Ghost, [] { IridiumMenu::close(); });
        closeBtn->setPosition({m_size.width - 17.f, y});
        m_window->addChild(closeBtn, 3);

        // Status indicator pill.
        float statusW = 66.f;
        m_statusPill = GlassRect::create({statusW, 18}, cardStyle(false));
        m_statusPill->setAnchorPoint({1, 0.5f});
        m_statusPill->setPosition({m_size.width - 32.f, y});
        m_window->addChild(m_statusPill, 2);
        m_statusDot = VecNode::create([](Batch& b, CCSize const& sz) {
            auto c = statusColor(static_cast<int>(currentStatus()));
            b.circle(CCPoint(sz.width / 2, sz.height / 2), 4.5f, withAlpha(c, 0.25f));
            b.circle(CCPoint(sz.width / 2, sz.height / 2), 2.6f, c);
        });
        m_statusDot->setContentSize({10, 10});
        m_statusDot->setPosition({10.f, 9.f});
        m_statusPill->addChild(m_statusDot);
        m_statusLabel = makeLabel("Legit", 0.4f, t.text);
        m_statusLabel->setAnchorPoint({0, 0.5f});
        m_statusLabel->setPosition({18.f, 9.f});
        m_statusPill->addChild(m_statusLabel);

        // Search field.
        float searchW = std::clamp(m_size.width * 0.26f, 90.f, 150.f);
        float searchRight = m_size.width - 32.f - statusW - 6.f;
        auto searchBg = GlassRect::create({searchW, 20}, cardStyle(false));
        auto ss = cardStyle(false);
        ss.radius = 10.f;
        searchBg->setStyle(ss);
        searchBg->setAnchorPoint({1, 0.5f});
        searchBg->setPosition({searchRight, y});
        m_window->addChild(searchBg, 2);
        auto searchIcon = createIcon(Icon::Search, 10.f, t.subtext);
        searchIcon->setPosition({searchRight - searchW + 10.f, y});
        m_window->addChild(searchIcon, 3);

        m_search = geode::TextInput::create(searchW - 22.f, "Search modules", "chatFont.fnt");
        m_search->hideBG();
        m_search->setCommonFilter(geode::CommonFilter::Any);
        m_search->setScale(0.8f);
        m_search->setPosition({searchRight - (searchW - 18.f) / 2 - 2.f, y});
        m_search->setString(m_query);
        m_search->setCallback([this](std::string const& value) {
            m_query = toLower(value);
            if (m_sheet) this->closeSettings();
            this->rebuildGrid();
        });
        m_window->addChild(m_search, 3);
        this->registerTextInput(m_search);
    }

    void IridiumMenu::buildSidebar() {
        auto const& t = theme();
        float h = m_size.height - m_headerH;
        m_sidebar = CCNodeRGBA::create();
        m_sidebar->setCascadeOpacityEnabled(true);
        m_sidebar->setContentSize({m_sidebarW, h});
        m_sidebar->setAnchorPoint({0, 0});
        m_window->addChild(m_sidebar, 1);

        auto bg = VecNode::create([](Batch& b, CCSize const& sz) {
            auto const& t = theme();
            b.roundRect(CCRect(1, 1, sz.width - 1, sz.height - 1), 13.f, t.sidebar, t.sidebar);
            b.line(CCPoint(sz.width - 0.5f, 8), CCPoint(sz.width - 0.5f, sz.height - 4), 1.f, withAlpha(t.borderBottom, std::max(0.06f, t.borderBottom.a * 1.6f)), false);
        });
        bg->setContentSize({m_sidebarW, h});
        bg->setAnchorPoint({0, 0});
        m_sidebar->addChild(bg, 0);

        int count = static_cast<int>(Category::Count);
        float pad = 6.f;
        m_navItemH = std::min(27.f, (h - pad * 2) / count);

        auto pillStyle = cardStyle(false);
        pillStyle.top = t.pill;
        pillStyle.bottom = withAlpha(t.pill, t.pill.a * 0.7f);
        pillStyle.borderTop = withAlpha(t.cardBorderTop, t.cardBorderTop.a * 0.8f);
        pillStyle.radius = 6.f;
        m_selPill = GlassRect::create({m_sidebarW - 10.f, m_navItemH - 3.f}, pillStyle);
        m_selPill->setAnchorPoint({0, 0.5f});
        m_sidebar->addChild(m_selPill, 1);

        GlassStyle barStyle;
        barStyle.top = mixColor(t.accent, rgba(0xFFFFFF), 0.2f);
        barStyle.bottom = t.accent;
        barStyle.borderWidth = 0;
        barStyle.radius = 1.5f;
        barStyle.sheen = 0;
        barStyle.shadow = withAlpha(t.accent, 0.45f);
        barStyle.shadowSpread = 3.f;
        m_selBar = GlassRect::create({3.f, m_navItemH * 0.5f}, barStyle);
        m_selBar->setAnchorPoint({0, 0.5f});
        m_sidebar->addChild(m_selBar, 2);

        m_navItems.clear();
        m_navLabels.clear();
        m_navIcons.clear();
        for (int i = 0; i < count; i++) {
            auto cat = static_cast<Category>(i);
            float cy = h - pad - m_navItemH * (i + 0.5f);
            auto item = TapArea::create({m_sidebarW - 10.f, m_navItemH - 2.f}, [this, cat] {
                if (!m_query.empty() && m_search) {
                    m_search->setString("");
                    m_query.clear();
                }
                this->selectCategory(cat, true);
            });
            item->setPosition({5.f, cy - (m_navItemH - 2.f) / 2});
            m_sidebar->addChild(item, 3);

            auto icon = createIcon(categoryIcon(cat), 12.f, t.subtext);
            icon->setPosition({17.f, m_navItemH / 2 - 1.f});
            item->addChild(icon);
            auto label = makeLabel(categoryName(cat), 0.46f, t.subtext);
            label->setAnchorPoint({0, 0.5f});
            label->setPosition({28.f, m_navItemH / 2 - 0.5f});
            label->setLimitLabelWidth(m_sidebarW - 42.f, 0.46f, 0.2f);
            item->addChild(label);

            item->m_onHover = [this, i](bool hovered) {
                if (static_cast<int>(m_category) == i && m_query.empty()) return;
                auto const& t = theme();
                setLabelColor(m_navLabels[i], hovered ? t.text : t.subtext);
            };
            m_navItems.push_back(item);
            m_navLabels.push_back(label);
            m_navIcons.push_back(icon);
        }
    }

    void IridiumMenu::buildContent() {
        float h = m_size.height - m_headerH;
        float w = m_size.width - m_sidebarW;
        m_content = CCNodeRGBA::create();
        m_content->setCascadeOpacityEnabled(true);
        m_content->setContentSize({w, h});
        m_content->setAnchorPoint({0, 0});
        m_content->setPosition({m_sidebarW, 0});
        m_window->addChild(m_content, 1);

        m_contentTitle = makeLabel("", 0.42f, theme().text, true);
        m_contentTitle->setAnchorPoint({0, 0.5f});
        m_contentTitle->setPosition({10.f, h - 13.f});
        m_content->addChild(m_contentTitle);

        m_contentCount = makeLabel("", 0.4f, theme().subtext);
        m_contentCount->setAnchorPoint({1, 0.5f});
        m_contentCount->setPosition({w - 12.f, h - 13.f});
        m_content->addChild(m_contentCount);

        m_grid = ScrollView::create({w - 12.f, h - 30.f});
        m_grid->setPosition({6.f, 6.f});
        m_content->addChild(m_grid);
    }

    std::vector<ModuleDef*> IridiumMenu::visibleModules() {
        std::vector<ModuleDef*> out;
        for (auto& mod : modules()) {
            if (m_query.empty()) {
                if (mod.category == m_category) out.push_back(&mod);
            }
            else {
                auto hay = toLower(mod.name + " " + mod.description + " " + categoryName(mod.category));
                if (hay.find(m_query) != std::string::npos) out.push_back(&mod);
            }
        }
        return out;
    }

    void IridiumMenu::rebuildGrid() {
        if (m_columnsMode) {
            this->rebuildColumns();
            return;
        }
        if (!m_grid) return;
        auto const& t = theme();
        if (auto kb = KeyButton::listeningButton()) kb->setListening(false);
        m_grid->content()->removeAllChildrenWithCleanup(true);
        m_hoverTarget = nullptr;
        this->hideTooltip();

        auto list = this->visibleModules();
        bool searching = !m_query.empty();
        m_contentTitle->setText(searching ? std::string("Search results") : std::string(categoryName(m_category)));
        m_contentCount->setText(fmt::format("{} module{}", list.size(), list.size() == 1 ? "" : "s"));

        float w = m_grid->getContentSize().width - 6.f;
        float gap = 5.f;
        float colW = (w - gap) / 2;
        float rowH = 26.f;
        int rows = (static_cast<int>(list.size()) + 1) / 2;
        float total = rows * (rowH + gap) + 2.f;
        m_grid->setContentHeight(total);
        for (size_t i = 0; i < list.size(); i++) {
            int col = static_cast<int>(i % 2);
            int row = static_cast<int>(i / 2);
            auto r = ModuleRow::create(list[i], {colW, rowH}, searching);
            r->setPosition({col * (colW + gap), total - (row + 1) * (rowH + gap) + gap / 2});
            m_grid->content()->addChild(r);
        }
        if (list.empty()) {
            auto empty = makeLabel("No modules match your search.", 0.48f, t.subtext);
            empty->setPosition({m_grid->getContentSize().width / 2, m_grid->getContentSize().height - 30.f});
            m_grid->content()->addChild(empty);
        }
        m_grid->scrollToTop();

        // Sidebar label colors reflect the selection (dimmed while searching).
        for (size_t i = 0; i < m_navLabels.size(); i++) {
            bool sel = !searching && static_cast<int>(m_category) == static_cast<int>(i);
            setLabelColor(m_navLabels[i], sel ? t.text : t.subtext);
            auto icon = categoryIcon(static_cast<Category>(i));
            auto col = sel ? t.accent : t.subtext;
            m_navIcons[i]->setBuilder([icon, col](Batch& b, CCSize const& sz) {
                drawIcon(b, icon, CCPoint(sz.width / 2, sz.height / 2), std::min(sz.width, sz.height), col);
            });
        }
        m_selPill->setVisible(!searching);
        m_selBar->setVisible(!searching);
    }

    void IridiumMenu::selectCategory(Category cat, bool animate) {
        m_category = cat;
        if (m_sheet) this->closeSettings();
        float h = m_size.height - m_headerH;
        float pad = 6.f;
        float cy = h - pad - m_navItemH * (static_cast<int>(cat) + 0.5f);
        CCPoint pillPos(5.f, cy);
        CCPoint barPos(3.f, cy);
        m_selPill->stopAllActions();
        m_selBar->stopAllActions();
        if (animate) {
            m_selPill->runAction(CCEaseBackOut::create(CCMoveTo::create(0.32f, pillPos)));
            m_selBar->runAction(CCEaseBackOut::create(CCMoveTo::create(0.36f, barPos)));
            m_selBar->setScaleY(0.4f);
            m_selBar->runAction(CCEaseBackOut::create(CCScaleTo::create(0.36f, 1.f, 1.f)));
        }
        else {
            m_selPill->setPosition(pillPos);
            m_selBar->setPosition(barPos);
        }
        this->rebuildGrid();
    }

    void IridiumMenu::openSettings(ModuleDef* module) {
        if (!module || !module->hasSettings()) return;
        bool wasOpen = m_sheet != nullptr;
        m_sheetModule = module;
        m_sheetScrollRestore = -1.f;
        this->rebuildSettings();
        if (!wasOpen && m_sheet) {
            m_sheet->setOpacity(0);
            auto pos = m_sheet->getPosition();
            m_sheet->setPosition(pos + CCPoint(22.f, 0));
            m_sheet->runAction(CCSpawn::create(
                CCEaseExponentialOut::create(CCMoveTo::create(0.28f, pos)),
                CCFadeTo::create(0.18f, 255),
                nullptr
            ));
        }
    }

    void IridiumMenu::closeSettings() {
        if (!m_sheet) return;
        this->hideTooltip();
        m_hoverTarget = nullptr;
        if (auto kb = KeyButton::listeningButton()) kb->setListening(false);
        m_sheet->removeFromParent();
        m_sheet = nullptr;
        m_sheetScroll = nullptr;
        m_sheetModule = nullptr;
        if (m_grid) m_grid->setVisible(true);
        if (m_contentTitle) m_contentTitle->setVisible(true);
        if (m_contentCount) m_contentCount->setVisible(true);
        // Module states may have changed from inside the sheet.
        this->rebuildGrid();
    }

    void IridiumMenu::rebuildSettings() {
        if (!m_sheetModule) return;
        auto* module = m_sheetModule;
        float restore = m_sheetScrollRestore;
        if (m_sheet) {
            if (m_sheetScroll) {
                restore = m_sheetScroll->content()->getPositionY() - (m_sheetScroll->getContentSize().height - m_sheetScroll->contentHeight());
            }
            m_sheet->removeFromParent();
            m_sheet = nullptr;
        }
        m_hoverTarget = nullptr;
        this->hideTooltip();

        auto const& t = theme();
        float h = m_size.height - m_headerH;
        float w = m_size.width - m_sidebarW;

        m_sheet = CCNodeRGBA::create();
        m_sheet->setCascadeOpacityEnabled(true);

        if (m_columnsMode) {
            // Floating, draggable settings window.
            auto win = CCDirector::sharedDirector()->getWinSize();
            float s = std::clamp(opt::menuScale.get(), 0.6f, 1.6f);
            w = 300.f;
            h = std::min(260.f, (win.height - 24.f) / s);
            m_sheet->setContentSize({w, h});
            m_sheet->setAnchorPoint({0.5f, 0.5f});
            m_sheet->ignoreAnchorPointForPosition(false);
            m_sheet->setScale(s);
            float nx = opt::sheetPos[0].get(), ny = opt::sheetPos[1].get();
            m_sheet->setPosition(nx >= 0 && ny >= 0 ? CCPoint(nx * win.width, ny * win.height) : CCPoint(win / 2));
            m_window->addChild(m_sheet, ++m_panelZ);

            auto style = windowStyle();
            style.radius = 11.f;
            auto bg = GlassRect::create({w, h}, style);
            bg->setAnchorPoint({0, 0});
            m_sheet->addChild(bg, 0);
            auto sheet = m_sheet;
            auto handle = DragHandle::create({w, 28.f}, m_sheet, [sheet] {
                auto win = CCDirector::sharedDirector()->getWinSize();
                opt::sheetPos[0].set(sheet->getPositionX() / win.width);
                opt::sheetPos[1].set(sheet->getPositionY() / win.height);
            });
            handle->setPosition({0, h - 28.f});
            m_sheet->addChild(handle, 1);

            auto close = Button::createIcon(Icon::Close, {20, 20}, Button::Style::Ghost, [this] { this->closeSettings(); });
            close->setPosition({w - 14.f, h - 14.f});
            m_sheet->addChild(close, 2);
        }
        else {
            m_sheet->setContentSize({w, h});
            m_sheet->setAnchorPoint({0, 0});
            m_sheet->setPosition({m_sidebarW, 0});
            m_window->addChild(m_sheet, 5);

            if (m_grid) m_grid->setVisible(false);
            if (m_contentTitle) m_contentTitle->setVisible(false);
            if (m_contentCount) m_contentCount->setVisible(false);

            auto back = Button::createIcon(Icon::Back, {20, 20}, Button::Style::Ghost, [this] { this->closeSettings(); });
            back->setPosition({16.f, h - 14.f});
            m_sheet->addChild(back, 2);
        }

        auto title = makeLabel(module->name, 0.42f, t.text, true);
        title->setAnchorPoint({0, 0.5f});
        title->setPosition({m_columnsMode ? 12.f : 30.f, h - 13.f});
        title->setLimitLabelWidth(w - 90.f, 0.42f, 0.2f);
        m_sheet->addChild(title, 2);

        if (module->toggle) {
            auto sw = Switch::create(module->toggle->get(), [module](bool v) {
                module->toggle->set(v);
                if (module->onToggle) module->onToggle(v);
                if (s_instance) {
                    s_instance->refreshStatus();
                    s_instance->requestColumnsRebuild();
                }
            });
            sw->setPosition({w - (m_columnsMode ? 46.f : 26.f), h - 14.f});
            m_sheet->addChild(sw, 2);
        }

        m_sheetScroll = ScrollView::create({w - 12.f, h - 32.f});
        m_sheetScroll->setPosition({6.f, 6.f});
        m_sheet->addChild(m_sheetScroll, 1);

        PanelBuilder builder(this, m_sheetScroll, w - 18.f);
        if (!module->description.empty()) builder.text(module->description, true);
        for (auto const& sub : module->subs) builder.option(sub);
        if (module->customPanel) module->customPanel(builder);
        builder.finish();

        if (restore >= 0.f) {
            m_sheetScroll->scrollBy(restore);
        }
    }

    void IridiumMenu::refreshStatus() {
        if (!m_statusLabel) return;
        auto status = currentStatus();
        char const* text = status == Impact::Gameplay ? "Modified" : (status == Impact::Cosmetic ? "Cosmetic" : "Legit");
        m_statusLabel->setText(text);
        m_statusLabel->setLimitLabelWidth(44.f, 0.4f, 0.2f);
        m_statusDot->markDirty();
    }

    void IridiumMenu::rebuildAll() {
        invalidateTheme();
        auto module = m_sheetModule;
        auto cat = m_category;
        bool hadSheet = m_sheet != nullptr;
        float sheetOffset = -1.f;
        if (hadSheet && m_sheetScroll) {
            sheetOffset = m_sheetScroll->content()->getPositionY() - (m_sheetScroll->getContentSize().height - m_sheetScroll->contentHeight());
        }
        m_hoverTarget = nullptr;
        m_touchTarget = nullptr;
        m_touchScroll = nullptr;
        m_textInputs.clear();
        m_sheet = nullptr;
        m_sheetScroll = nullptr;
        m_sheetModule = nullptr;
        m_window->removeFromParent();
        m_window = nullptr;
        m_category = cat;
        this->buildWindow();
        if (hadSheet && module) {
            m_sheetModule = module;
            m_sheetScrollRestore = sheetOffset;
            this->rebuildSettings();
        }
        m_scrim->setOpacity(static_cast<GLubyte>(theme().scrim.a * 255));
    }

    void IridiumMenu::registerTextInput(geode::TextInput* input) {
        input->setFocusCallback([](geode::TextInput::FocusState state) {
            s_typing = state == geode::TextInput::FocusState::Focused;
        });
        m_textInputs.push_back(input);
    }

    bool IridiumMenu::isTyping() const {
        return s_typing;
    }

    void IridiumMenu::showTooltip(CCNode* anchor, std::string const& text) {
        if (!anchor || text.empty()) return;
        if (m_tooltip->isVisible() && m_tooltipAnchor == anchor) {
            this->hideTooltip();
            return;
        }
        m_tooltip->removeAllChildrenWithCleanup(true);
        m_tooltipAnchor = anchor;
        auto const& t = theme();
        float maxW = 170.f;
        auto label = makeLabel(text, 0.42f, t.text);
        label->setMaxWidth(maxW / 0.42f);
        auto ls = label->getScaledContentSize();
        CCSize size(std::min(maxW, ls.width) + 14.f, ls.height + 10.f);
        GlassStyle s;
        s.top = t.tooltip;
        s.bottom = withAlpha(t.tooltip, t.tooltip.a * 0.97f);
        s.borderTop = t.borderTop;
        s.borderBottom = t.borderBottom;
        s.radius = 6.f;
        s.sheen = t.sheen;
        s.shadow = rgba(0x000000, 0.35f);
        s.shadowSpread = 6.f;
        auto bg = GlassRect::create(size, s);
        bg->setAnchorPoint({0, 0});
        m_tooltip->addChild(bg);
        label->setAnchorPoint({0, 1});
        label->setPosition({7.f, size.height - 5.f});
        m_tooltip->addChild(label, 1);
        m_tooltip->setContentSize(size);

        auto world = anchor->convertToWorldSpace(CCPoint(anchor->getContentSize().width / 2, anchor->getContentSize().height));
        auto local = m_window->convertToNodeSpace(world);
        float x = std::clamp(local.x - size.width / 2, 4.f, m_size.width - size.width - 4.f);
        float y = local.y + 6.f;
        if (y + size.height > m_size.height - 4.f) {
            auto below = m_window->convertToNodeSpace(anchor->convertToWorldSpace(CCPoint(anchor->getContentSize().width / 2, 0)));
            y = below.y - size.height - 6.f;
        }
        m_tooltip->setPosition({x, y});
        m_tooltip->setVisible(true);
        m_tooltip->stopAllActions();
        m_tooltip->setOpacity(0);
        m_tooltip->setScale(0.96f);
        m_tooltip->runAction(CCSpawn::create(CCFadeTo::create(0.12f, 255), CCEaseExponentialOut::create(CCScaleTo::create(0.2f, 1.f)), nullptr));
    }

    void IridiumMenu::hideTooltip() {
        if (!m_tooltip) return;
        m_tooltip->stopAllActions();
        m_tooltip->setVisible(false);
        m_tooltipAnchor = nullptr;
    }

    void IridiumMenu::animateOpen() {
        m_closing = false;
        float scale = this->windowScale();
        m_window->setScale(scale * 0.94f);
        m_window->setOpacity(0);
        m_window->runAction(CCSpawn::create(
            CCEaseExponentialOut::create(CCScaleTo::create(0.32f, scale)),
            CCFadeTo::create(0.2f, 255),
            nullptr
        ));
        m_scrim->setOpacity(0);
        m_scrim->runAction(CCFadeTo::create(0.2f, static_cast<GLubyte>(theme().scrim.a * 255)));
    }

    void IridiumMenu::animateClose() {
        m_closing = true;
        if (m_search) m_search->unfocus();
        for (auto& input : m_textInputs) {
            if (input) input->unfocus();
        }
        s_typing = false;
        if (auto kb = KeyButton::listeningButton()) kb->setListening(false);
        this->hideTooltip();
        float scale = m_window->getScale();
        m_window->stopAllActions();
        m_window->runAction(CCSpawn::create(
            CCEaseExponentialIn::create(CCScaleTo::create(0.16f, scale * 0.95f)),
            CCFadeTo::create(0.14f, 0),
            nullptr
        ));
        m_scrim->runAction(CCFadeTo::create(0.14f, 0));
        this->runAction(CCSequence::create(
            CCDelayTime::create(0.17f),
            CCCallFunc::create(this, callfunc_selector(CCNode::removeFromParent)),
            nullptr
        ));
    }

    Interactive* IridiumMenu::findInteractive(CCNode* node, CCPoint world) {
        if (!node || !node->isVisible()) return nullptr;
        if (node == m_tooltip) return nullptr;
        if (auto sv = typeinfo_cast<ScrollView*>(node)) {
            if (!sv->containsWorld(world)) return nullptr;
        }
        if (auto children = node->getChildren()) {
            node->sortAllChildren();
            for (int i = static_cast<int>(children->count()) - 1; i >= 0; i--) {
                auto child = static_cast<CCNode*>(children->objectAtIndex(i));
                if (auto hit = this->findInteractive(child, world)) return hit;
            }
        }
        if (auto it = typeinfo_cast<Interactive*>(node)) {
            if (it->hitTest(world)) return it;
        }
        return nullptr;
    }

    ScrollView* IridiumMenu::findScrollAncestor(CCNode* node) {
        for (auto* n = node ? node->getParent() : nullptr; n; n = n->getParent()) {
            if (auto sv = typeinfo_cast<ScrollView*>(n)) return sv;
        }
        return nullptr;
    }

    bool IridiumMenu::pointOverTextInput(CCPoint world) {
        for (auto& input : m_textInputs) {
            if (!input || !input->getParent() || !nodeVisibleChain(input)) continue;
            if (auto sv = this->findScrollAncestor(input)) {
                if (!sv->containsWorld(world)) continue;
            }
            auto local = input->convertToNodeSpace(world);
            auto const& size = input->getContentSize();
            if (local.x >= 0 && local.y >= 0 && local.x <= size.width && local.y <= size.height) return true;
        }
        return false;
    }

    bool IridiumMenu::ccTouchBegan(CCTouch* touch, CCEvent*) {
        if (m_closing || !this->isVisible()) return false;
        auto pt = touch->getLocation();
        if (this->pointOverTextInput(pt)) {
            this->hideTooltip();
            return false;
        }
        // Any touch elsewhere unfocuses text inputs.
        for (auto& input : m_textInputs) {
            if (input && input->isFocused()) input->unfocus();
        }

        auto* target = this->findInteractive(m_window, pt);
        if (!typeinfo_cast<InfoDot*>(target)) this->hideTooltip();
        m_touchStart = pt;
        m_touchTarget = target;
        m_touchScroll = nullptr;
        m_touchMovedToScroll = false;
        if (target) {
            Ref<Interactive> guard = target;
            if (target->isScrollContainer()) {
                m_touchScroll = static_cast<ScrollView*>(target);
            }
            else {
                m_touchScroll = this->findScrollAncestor(target);
            }
            target->onPress(pt);
        }
        return true;
    }

    void IridiumMenu::ccTouchMoved(CCTouch* touch, CCEvent*) {
        auto pt = touch->getLocation();
        auto* target = m_touchTarget;
        if (!target) return;
        Ref<Interactive> guard = target;
        if (target->isScrollContainer() || target->capturesDrag() || !m_touchScroll) {
            target->onDrag(pt);
            return;
        }
        if (!m_touchMovedToScroll && ccpDistance(pt, m_touchStart) > 6.f) {
            // Hand the gesture over to the scroll view.
            target->onCancel();
            m_touchMovedToScroll = true;
            m_touchTarget = m_touchScroll;
            m_touchScroll->onPress(m_touchStart);
            m_touchScroll->onDrag(pt);
        }
    }

    void IridiumMenu::ccTouchEnded(CCTouch* touch, CCEvent*) {
        auto pt = touch->getLocation();
        auto* target = m_touchTarget;
        m_touchTarget = nullptr;
        m_touchScroll = nullptr;
        if (target) {
            Ref<Interactive> guard = target;
            bool inside = target->hitTest(pt);
            target->onRelease(pt, inside);
            return;
        }
        // Tapping outside every panel closes the menu.
        if (!this->pointInsidePanels(pt) && !this->pointInsidePanels(m_touchStart)) {
            IridiumMenu::close();
        }
    }

    void IridiumMenu::ccTouchCancelled(CCTouch*, CCEvent*) {
        if (m_touchTarget) {
            Ref<Interactive> guard = m_touchTarget;
            m_touchTarget->onCancel();
        }
        m_touchTarget = nullptr;
        m_touchScroll = nullptr;
    }

    void IridiumMenu::keyBackClicked() {
        if (m_sheet) this->closeSettings();
        else IridiumMenu::close();
    }

    bool IridiumMenu::handleScroll(float dy) {
        if (m_closing || !this->isVisible()) return false;
        auto mouse = geode::cocos::getMousePos();
        auto* target = this->findInteractive(m_window, mouse);
        ScrollView* sv = nullptr;
        if (target) {
            sv = target->isScrollContainer() ? static_cast<ScrollView*>(target) : this->findScrollAncestor(target);
        }
        if (!sv) sv = m_sheetScroll ? m_sheetScroll : m_grid;
        if (!sv) return false;
        this->hideTooltip();
        sv->scrollBy(dy);
        return true;
    }

    void IridiumMenu::updateHover(float dt) {
#if defined(GEODE_IS_DESKTOP)
        if (m_closing || !this->isVisible()) return;
        auto mouse = geode::cocos::getMousePos();
        auto* target = m_touchTarget ? nullptr : this->findInteractive(m_window, mouse);
        if (target != m_hoverTarget) {
            if (m_hoverTarget) {
                Ref<Interactive> guard = m_hoverTarget;
                m_hoverTarget->setHovered(false);
                if (m_tooltipAnchor == m_hoverTarget) this->hideTooltip();
            }
            m_hoverTarget = target;
            m_hoverTime = 0.f;
            if (target) target->setHovered(true);
        }
        else if (target) {
            float before = m_hoverTime;
            m_hoverTime += dt;
            if (before < 0.35f && m_hoverTime >= 0.35f && !target->tooltip().empty() && m_tooltipAnchor != target) {
                this->showTooltip(target, target->tooltip());
            }
        }
#endif
    }

    void IridiumMenu::update(float dt) {
        if (m_suspendedFor) {
            if (!m_suspendedFor->getParent()) {
                m_suspendedFor = nullptr;
                this->setVisible(true);
                if (m_sheet) this->requestSettingsRebuild();
            }
            else {
                return;
            }
        }
        if (m_columnsRebuildPending) {
            m_columnsRebuildPending = false;
            if (m_columnsMode) this->rebuildColumns();
        }
        if (m_settingsRebuildPending) {
            m_settingsRebuildPending = false;
            if (m_sheetModule) {
                m_sheetScrollRestore = -1.f;
                this->rebuildSettings();
            }
        }
        // Drop references to inputs that were destroyed by rebuilds.
        m_textInputs.erase(
            std::remove_if(m_textInputs.begin(), m_textInputs.end(), [](auto const& r) { return !r || !r->getParent(); }),
            m_textInputs.end()
        );
        this->updateHover(dt);
    }

    // ============================================================ PC column layout

    static constexpr float COL_HEADER_H = 20.f;
    static constexpr float COL_ROW_H = 18.f;
    static constexpr float COL_ROW_GAP = 2.f;
    static constexpr float COL_PAD = 3.f;

    std::vector<ModuleDef*> IridiumMenu::columnModules(Category cat) {
        std::vector<ModuleDef*> out;
        for (auto& mod : modules()) {
            if (mod.category != cat) continue;
            if (!m_query.empty()) {
                auto hay = toLower(mod.name + " " + mod.description);
                if (hay.find(m_query) == std::string::npos) continue;
            }
            out.push_back(&mod);
        }
        return out;
    }

    bool IridiumMenu::pointInsidePanels(CCPoint world) {
        auto inside = [&](CCNode* node) {
            if (!node || !node->isVisible() || !node->getParent()) return false;
            auto local = node->convertToNodeSpace(world);
            auto const& sz = node->getContentSize();
            return local.x >= 0 && local.y >= 0 && local.x <= sz.width && local.y <= sz.height;
        };
        if (!m_columnsMode) return inside(m_window);
        if (inside(m_toolbar) || inside(m_sheet)) return true;
        for (auto* col : m_columns) {
            if (inside(col)) return true;
        }
        return false;
    }

    void IridiumMenu::rebuildColumns() {
        if (!m_columnsMode || !m_window) return;
        this->buildColumns();
    }

    void IridiumMenu::buildColumns() {
        auto const& t = theme();
        auto win = CCDirector::sharedDirector()->getWinSize();
        float scale = std::clamp(opt::menuScale.get(), 0.6f, 1.6f);
        float colW = std::clamp(opt::columnWidth.get(), 90.f, 180.f);
        float maxList = std::clamp(opt::columnHeight.get(), 60.f, 300.f);
        bool searching = !m_query.empty();

        // Keep scroll offsets across rebuilds (toggling, searching, closing settings).
        std::unordered_map<int, float> offsets;
        for (auto* col : m_columns) {
            if (auto sv = typeinfo_cast<ScrollView*>(col->getChildByTag(77))) {
                float off = sv->content()->getPositionY() - (sv->getContentSize().height - sv->contentHeight());
                offsets[col->getTag()] = off;
            }
            col->removeFromParent();
        }
        m_columns.clear();
        m_hoverTarget = nullptr;
        if (auto kb = KeyButton::listeningButton()) kb->setListening(false);
        this->hideTooltip();

        // Auto layout: flow columns left-to-right, wrapping into rows.
        float x = 8.f;
        float yTop = win.height - 8.f;
        float rowMaxH = 0.f;

        int count = static_cast<int>(Category::Count);
        for (int i = 0; i < count; i++) {
            auto cat = static_cast<Category>(i);
            size_t fullCount = 0;
            for (auto& mod : modules()) {
                if (mod.category == cat) fullCount++;
            }
            float fullList = std::min(fullCount * (COL_ROW_H + COL_ROW_GAP) + COL_PAD, maxList);
            float fullH = COL_HEADER_H + fullList + COL_PAD;
            float scaledW = colW * scale;
            if (x + scaledW > win.width - 8.f && x > 8.f) {
                x = 8.f;
                yTop -= rowMaxH + 8.f;
                rowMaxH = 0.f;
            }
            CCPoint autoPos(x, yTop);
            x += scaledW + 6.f;
            rowMaxH = std::max(rowMaxH, fullH * scale);

            auto mods = this->columnModules(cat);
            if (searching && mods.empty()) continue;

            bool collapsed = opt::columnCollapsed[i].get() && !searching;
            float listContent = mods.size() * (COL_ROW_H + COL_ROW_GAP) + COL_PAD;
            float listH = collapsed ? 0.f : std::min(listContent, maxList);
            float totalH = COL_HEADER_H + (listH > 0 ? listH + COL_PAD : 0.f);

            float nx = opt::columnPos[i][0].get();
            float ny = opt::columnPos[i][1].get();
            CCPoint pos = (nx >= 0 && ny >= 0) ? CCPoint(nx * win.width, ny * win.height) : autoPos;

            auto col = CCNodeRGBA::create();
            col->setCascadeOpacityEnabled(true);
            col->setContentSize({colW, totalH});
            col->setAnchorPoint({0, 1});
            col->ignoreAnchorPointForPosition(false);
            col->setScale(scale);
            col->setPosition(pos);
            col->setTag(i);
            m_window->addChild(col, ++m_panelZ);
            m_columns.push_back(col);

            auto style = windowStyle();
            style.radius = 8.f;
            style.shadowSpread = 8.f;
            auto bg = GlassRect::create({colW, totalH}, style);
            bg->setAnchorPoint({0, 0});
            col->addChild(bg, 0);

            // Header: accent-tinted strip, icon, title, collapse chevron.
            auto header = VecNode::create([collapsed](Batch& b, CCSize const& sz) {
                auto const& t = theme();
                CCRect r(1.5f, 1.5f, sz.width - 3.f, sz.height - 3.f);
                b.roundRect(r, 6.5f, withAlpha(t.accent, 0.22f), withAlpha(t.accent, 0.10f));
                if (!collapsed) b.line(CCPoint(6, 0.5f), CCPoint(sz.width - 6, 0.5f), 1.f, withAlpha(t.borderTop, t.borderTop.a * 0.8f), false);
            });
            header->setContentSize({colW, COL_HEADER_H});
            header->setAnchorPoint({0, 0});
            header->setPosition({0, totalH - COL_HEADER_H});
            col->addChild(header, 1);

            auto handle = DragHandle::create({colW, COL_HEADER_H}, col, [col, i] {
                auto win = CCDirector::sharedDirector()->getWinSize();
                opt::columnPos[i][0].set(col->getPositionX() / win.width);
                opt::columnPos[i][1].set(col->getPositionY() / win.height);
            });
            handle->setPosition({0, totalH - COL_HEADER_H});
            col->addChild(handle, 2);

            auto icon = createIcon(categoryIcon(cat), 10.f, t.accent);
            icon->setPosition({11.f, totalH - COL_HEADER_H / 2});
            col->addChild(icon, 3);
            auto title = makeLabel(categoryName(cat), 0.34f, t.text, true);
            title->setAnchorPoint({0, 0.5f});
            title->setPosition({20.f, totalH - COL_HEADER_H / 2 + 0.5f});
            title->setLimitLabelWidth(colW - 44.f, 0.34f, 0.15f);
            col->addChild(title, 3);

            if (!searching) {
                auto chevron = Button::createIcon(Icon::Back, {16, 16}, Button::Style::Ghost, [this, i] {
                    opt::columnCollapsed[i].set(!opt::columnCollapsed[i].get());
                    this->requestColumnsRebuild();
                });
                chevron->setRotation(collapsed ? 180.f : -90.f);
                chevron->setPosition({colW - 11.f, totalH - COL_HEADER_H / 2});
                col->addChild(chevron, 4);
            }

            if (listH <= 0) continue;

            auto sv = ScrollView::create({colW - COL_PAD * 2, listH});
            sv->setPosition({COL_PAD, COL_PAD});
            sv->setTag(77);
            col->addChild(sv, 2);
            sv->setContentHeight(listContent);
            float rowW = colW - COL_PAD * 2 - 3.f;
            for (size_t k = 0; k < mods.size(); k++) {
                auto row = ModuleRow::create(mods[k], {rowW, COL_ROW_H}, false, true);
                row->setPosition({0, listContent - (k + 1) * (COL_ROW_H + COL_ROW_GAP) + COL_ROW_GAP / 2});
                sv->content()->addChild(row);
            }
            auto it = offsets.find(i);
            if (it != offsets.end() && it->second > 0) sv->scrollBy(it->second);
        }

        if (m_toolbar) this->raisePanel(m_toolbar);
        if (m_sheet) this->raisePanel(m_sheet);
    }

    void IridiumMenu::buildToolbar() {
        auto const& t = theme();
        auto win = CCDirector::sharedDirector()->getWinSize();
        float scale = std::clamp(opt::menuScale.get(), 0.6f, 1.6f);
        CCSize size(344.f, 26.f);

        m_toolbar = CCNodeRGBA::create();
        m_toolbar->setCascadeOpacityEnabled(true);
        m_toolbar->setContentSize(size);
        m_toolbar->setAnchorPoint({0.5f, 0.5f});
        m_toolbar->ignoreAnchorPointForPosition(false);
        m_toolbar->setScale(scale);
        float nx = opt::toolbarPos[0].get(), ny = opt::toolbarPos[1].get();
        m_toolbar->setPosition(nx >= 0 && ny >= 0
            ? CCPoint(nx * win.width, ny * win.height)
            : CCPoint(win.width / 2, 8.f + size.height * scale / 2));
        m_window->addChild(m_toolbar, ++m_panelZ);

        auto style = windowStyle();
        style.radius = size.height / 2;
        style.shadowSpread = 10.f;
        auto bg = GlassRect::create(size, style);
        bg->setAnchorPoint({0, 0});
        m_toolbar->addChild(bg, 0);

        auto toolbar = m_toolbar;
        auto handle = DragHandle::create(size, m_toolbar, [toolbar] {
            auto win = CCDirector::sharedDirector()->getWinSize();
            opt::toolbarPos[0].set(toolbar->getPositionX() / win.width);
            opt::toolbarPos[1].set(toolbar->getPositionY() / win.height);
        });
        m_toolbar->addChild(handle, 1);

        float y = size.height / 2;
        auto logo = CCSprite::create(t.light ? "iridium-cube.png"_spr : "iridium-cube-light.png"_spr);
        if (logo) {
            logo->setScale(16.f / std::max(1.f, logo->getContentSize().height));
            logo->setPosition({15.f, y});
            m_toolbar->addChild(logo, 2);
        }
        auto title = makeLabel("Iridium", 0.38f, t.text, true);
        title->setAnchorPoint({0, 0.5f});
        title->setPosition({27.f, y + 0.5f});
        m_toolbar->addChild(title, 2);
        float titleEnd = 27.f + title->getScaledContentSize().width;
        auto ver = makeLabel(fmt::format("{}  2.2091", Mod::get()->getVersion().toVString()), 0.34f, t.subtext);
        ver->setAnchorPoint({0, 0.5f});
        ver->setPosition({titleEnd + 6.f, y});
        m_toolbar->addChild(ver, 2);

        // Right side: close, status, search.
        auto closeBtn = Button::createIcon(Icon::Close, {20, 20}, Button::Style::Ghost, [] { IridiumMenu::close(); });
        closeBtn->setPosition({size.width - 14.f, y});
        m_toolbar->addChild(closeBtn, 3);

        float statusW = 62.f;
        m_statusPill = GlassRect::create({statusW, 16}, cardStyle(false));
        m_statusPill->setAnchorPoint({1, 0.5f});
        m_statusPill->setPosition({size.width - 27.f, y});
        m_toolbar->addChild(m_statusPill, 2);
        m_statusDot = VecNode::create([](Batch& b, CCSize const& sz) {
            auto c = statusColor(static_cast<int>(currentStatus()));
            b.circle(CCPoint(sz.width / 2, sz.height / 2), 4.f, withAlpha(c, 0.25f));
            b.circle(CCPoint(sz.width / 2, sz.height / 2), 2.4f, c);
        });
        m_statusDot->setContentSize({10, 10});
        m_statusDot->setPosition({9.f, 8.f});
        m_statusPill->addChild(m_statusDot);
        m_statusLabel = makeLabel("Legit", 0.38f, t.text);
        m_statusLabel->setAnchorPoint({0, 0.5f});
        m_statusLabel->setPosition({16.f, 8.f});
        m_statusPill->addChild(m_statusLabel);

        float searchW = 104.f;
        float searchRight = size.width - 27.f - statusW - 5.f;
        auto searchBg = GlassRect::create({searchW, 18}, cardStyle(false));
        auto ss = cardStyle(false);
        ss.radius = 9.f;
        searchBg->setStyle(ss);
        searchBg->setAnchorPoint({1, 0.5f});
        searchBg->setPosition({searchRight, y});
        m_toolbar->addChild(searchBg, 2);
        auto searchIcon = createIcon(Icon::Search, 9.f, t.subtext);
        searchIcon->setPosition({searchRight - searchW + 9.f, y});
        m_toolbar->addChild(searchIcon, 3);

        m_search = geode::TextInput::create(searchW - 20.f, "Search", "chatFont.fnt");
        m_search->hideBG();
        m_search->setCommonFilter(geode::CommonFilter::Any);
        m_search->setScale(0.75f);
        m_search->setPosition({searchRight - (searchW - 16.f) / 2 - 2.f, y});
        m_search->setString(m_query);
        m_search->setCallback([this](std::string const& value) {
            m_query = toLower(value);
            this->rebuildColumns();
        });
        m_toolbar->addChild(m_search, 3);
        this->registerTextInput(m_search);
    }
}
