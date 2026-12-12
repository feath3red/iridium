#include "Overlay.hpp"

#include "Menu.hpp"
#include "Theme.hpp"
#include "Widgets.hpp"
#include "../core/Settings.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/OverlayManager.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace iri::ui {

    // ============================================================ Toasts

    static std::vector<Ref<CCNodeRGBA>>& activeToasts() {
        static std::vector<Ref<CCNodeRGBA>> list;
        return list;
    }

    static void layoutToasts() {
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto& list = activeToasts();
        list.erase(std::remove_if(list.begin(), list.end(), [](auto const& t) { return !t || !t->getParent(); }), list.end());
        float y = win.height - 18.f;
        for (auto it = list.rbegin(); it != list.rend(); ++it) {
            auto& node = *it;
            node->stopActionByTag(77);
            auto move = CCEaseExponentialOut::create(CCMoveTo::create(0.25f, CCPoint(win.width / 2, y)));
            move->setTag(77);
            node->runAction(move);
            y -= node->getContentSize().height + 5.f;
        }
    }

    void toast(std::string const& text, int impact) {
        if (!opt::toasts.get()) return;
        auto overlay = OverlayManager::get();
        if (!overlay) return;
        auto const& t = theme();
        auto win = CCDirector::sharedDirector()->getWinSize();

        auto label = makeLabel(text, 0.5f, t.text);
        label->setLimitLabelWidth(240.f, 0.5f, 0.25f);
        auto ls = label->getScaledContentSize();
        CCSize size(ls.width + 34.f, 22.f);

        auto node = CCNodeRGBA::create();
        node->setCascadeOpacityEnabled(true);
        node->setContentSize(size);
        node->setAnchorPoint({0.5f, 1.f});
        node->ignoreAnchorPointForPosition(false);

        GlassStyle s = windowStyle();
        s.radius = size.height / 2;
        s.shadowSpread = 8.f;
        auto bg = GlassRect::create(size, s);
        bg->setAnchorPoint({0, 0});
        node->addChild(bg);

        auto dotColor = statusColor(impact);
        auto dot = VecNode::create([dotColor](Batch& b, CCSize const& sz) {
            b.circle(CCPoint(sz.width / 2, sz.height / 2), 5.f, withAlpha(dotColor, 0.22f));
            b.circle(CCPoint(sz.width / 2, sz.height / 2), 3.f, dotColor);
        });
        dot->setContentSize({12, 12});
        dot->setPosition({14.f, size.height / 2});
        node->addChild(dot, 1);

        label->setAnchorPoint({0, 0.5f});
        label->setPosition({24.f, size.height / 2 + 0.5f});
        node->addChild(label, 1);

        node->setPosition({win.width / 2, win.height + size.height});
        node->setOpacity(0);
        overlay->addChild(node, 2000);
        node->runAction(CCSequence::create(
            CCFadeTo::create(0.18f, 255),
            CCDelayTime::create(1.6f),
            CCFadeTo::create(0.3f, 0),
            CCCallFunc::create(node, callfunc_selector(CCNode::removeFromParent)),
            nullptr
        ));

        auto& list = activeToasts();
        list.push_back(node);
        while (list.size() > 4) {
            if (list.front()) list.front()->removeFromParent();
            list.erase(list.begin());
        }
        layoutToasts();
    }

    // ============================================================ Floating button

    static FloatingButton* s_floating = nullptr;

    FloatingButton* FloatingButton::get() {
        return s_floating;
    }

    static bool floatingEnabled() {
#if defined(GEODE_IS_MOBILE)
        return opt::floatButtonMobile.get();
#else
        return opt::floatButtonPC.get();
#endif
    }

    void FloatingButton::sync() {
        bool enabled = floatingEnabled();
        if (enabled && !s_floating) {
            if (auto overlay = OverlayManager::get()) {
                if (auto btn = FloatingButton::create()) overlay->addChild(btn, 1001);
            }
        }
        else if (!enabled && s_floating) {
            s_floating->removeFromParent();
        }
        else if (s_floating) {
            s_floating->refreshAppearance();
        }
    }

    FloatingButton* FloatingButton::create() {
        auto ret = new FloatingButton();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    FloatingButton::~FloatingButton() {
        if (s_floating == this) s_floating = nullptr;
    }

    bool FloatingButton::init() {
        if (!CCLayer::init()) return false;
        s_floating = this;
        this->setID("iridium-float-button"_spr);
        auto win = CCDirector::sharedDirector()->getWinSize();
        this->setContentSize(win);

        m_button = CCNodeRGBA::create();
        m_button->setCascadeOpacityEnabled(true);
        m_button->setAnchorPoint({0.5f, 0.5f});
        m_button->ignoreAnchorPointForPosition(false);
        this->addChild(m_button);

        m_glass = VecNode::create([](Batch& b, CCSize const& sz) {
            CCPoint c(sz.width / 2, sz.height / 2);
            float r = sz.width / 2 - 4.f;
            // Soft shadow, smoked black glass body, luminous rim.
            b.circle(c - CCPoint(0, 1.5f), r + 3.f, rgba(0x000000, 0.25f));
            b.circleGradient(c, r, rgba(0x1A1E27, 1.f), rgba(0x0B0D12, 1.f));
            // Specular sheen on the upper half.
            std::vector<CCPoint> sheen;
            for (int i = 0; i <= 24; i++) {
                float a = 3.14159265f * i / 24.f;
                sheen.emplace_back(c.x + std::cos(a) * (r - 2.f), c.y + std::sin(a) * (r - 2.f) * 0.92f);
            }
            b.convex(sheen, [c, r](CCPoint p) {
                float t = std::clamp((p.y - c.y) / r, 0.f, 1.f);
                return ccColor4F {1, 1, 1, 0.10f * t * t};
            }, false);
            b.ring(c, r, 1.5f, rgba(0xE6EAF2, 0.55f));
            b.ring(c, r - 1.6f, 1.f, rgba(0xFFFFFF, 0.06f));
        });
        m_button->addChild(m_glass);

        m_logo = CCSprite::create("iridium-cube-light.png"_spr);
        if (m_logo) m_button->addChild(m_logo, 1);

        this->refreshAppearance();

        float x = opt::floatButtonX.get();
        float y = opt::floatButtonY.get();
        if (x < 0 || y < 0) {
            float size = opt::floatButtonSize.get();
            m_button->setPosition({win.width - size / 2 - 8.f, win.height * 0.68f});
        }
        else {
            m_button->setPosition({std::clamp(x, 0.f, 1.f) * win.width, std::clamp(y, 0.f, 1.f) * win.height});
        }

        this->setTouchEnabled(true);
        this->scheduleUpdate();
        return true;
    }

    void FloatingButton::refreshAppearance() {
        float size = std::clamp(opt::floatButtonSize.get(), 32.f, 72.f);
        CCSize sz(size + 8.f, size + 8.f);
        m_button->setContentSize(sz);
        m_glass->setContentSize(sz);
        m_glass->setAnchorPoint({0, 0});
        m_glass->setPosition({0, 0});
        if (m_logo) {
            m_logo->setScale(size * 0.56f / std::max(1.f, m_logo->getContentSize().height));
            m_logo->setPosition(sz / 2);
        }
    }

    void FloatingButton::registerWithTouchDispatcher() {
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -10000, true);
    }

    bool FloatingButton::shouldHide() const {
        if (!opt::floatButtonAutoHide.get()) return false;
        if (IridiumMenu::isOpen()) return false;
        auto pl = PlayLayer::get();
        if (!pl) return false;
        if (pl->m_isPaused || pl->m_hasCompletedLevel) return false;
        return pl->m_started && !pl->m_playerDied;
    }

    bool FloatingButton::ccTouchBegan(CCTouch* touch, CCEvent*) {
        if (m_visibility < 0.5f || !this->isVisible()) return false;
        auto pt = touch->getLocation();
        float r = m_button->getContentSize().width / 2;
        if (ccpDistance(pt, m_button->getPosition()) > r) return false;
        m_tracking = true;
        m_dragging = false;
        m_touchStart = pt;
        m_grabOffset = m_button->getPosition() - pt;
        m_button->stopAllActions();
        return true;
    }

    void FloatingButton::ccTouchMoved(CCTouch* touch, CCEvent*) {
        if (!m_tracking) return;
        auto pt = touch->getLocation();
        if (!m_dragging && ccpDistance(pt, m_touchStart) > 7.f && !opt::floatButtonLock.get()) {
            m_dragging = true;
        }
        if (m_dragging) {
            auto win = CCDirector::sharedDirector()->getWinSize();
            float r = m_button->getContentSize().width / 2;
            auto pos = pt + m_grabOffset;
            pos.x = std::clamp(pos.x, r, win.width - r);
            pos.y = std::clamp(pos.y, r, win.height - r);
            m_button->setPosition(pos);
        }
    }

    void FloatingButton::ccTouchEnded(CCTouch*, CCEvent*) {
        if (!m_tracking) return;
        m_tracking = false;
        if (m_dragging) {
            m_dragging = false;
            if (opt::floatButtonSnap.get()) this->snapToEdge();
            else this->savePosition();
            return;
        }
        IridiumMenu::toggle();
    }

    void FloatingButton::ccTouchCancelled(CCTouch*, CCEvent*) {
        m_tracking = false;
        m_dragging = false;
    }

    void FloatingButton::snapToEdge() {
        auto win = CCDirector::sharedDirector()->getWinSize();
        float r = m_button->getContentSize().width / 2;
        auto pos = m_button->getPosition();
        float margin = r + 4.f;
        float x = pos.x < win.width / 2 ? margin : win.width - margin;
        float y = std::clamp(pos.y, margin, win.height - margin);
        CCPoint target(x, y);
        m_button->runAction(CCSequence::create(
            CCEaseExponentialOut::create(CCMoveTo::create(0.3f, target)),
            CCCallFunc::create(this, callfunc_selector(FloatingButton::savePosition)),
            nullptr
        ));
    }

    void FloatingButton::savePosition() {
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto pos = m_button->getPosition();
        opt::floatButtonX.set(pos.x / win.width);
        opt::floatButtonY.set(pos.y / win.height);
    }

    void FloatingButton::update(float dt) {
        float targetVis = this->shouldHide() ? 0.f : 1.f;
        approach(m_visibility, targetVis, dt, 10.f);
        approach(m_press, m_tracking && !m_dragging ? 1.f : 0.f, dt, 20.f);
        float alpha = std::clamp(opt::floatButtonOpacity.get(), 0.15f, 1.f) * m_visibility;
        m_button->setOpacity(static_cast<GLubyte>(alpha * 255));
        m_button->setScale((1.f - 0.08f * m_press) * (0.85f + 0.15f * m_visibility));
        m_button->setVisible(m_visibility > 0.01f);
    }
}
