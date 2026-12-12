#pragma once

#include "Draw.hpp"

#include <string>

namespace iri::ui {

    // Fluent toast notification (top-center glass pill).
    void toast(std::string const& text, int impact = 0);

    // Android floating circular glass button (optionally on PC).
    class FloatingButton : public cocos2d::CCLayer {
    public:
        static FloatingButton* create();
        static FloatingButton* get();

        // Creates/removes the button depending on platform options.
        static void sync();

        bool init() override;
        void registerWithTouchDispatcher() override;
        bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
        void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
        void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
        void ccTouchCancelled(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
        void update(float dt) override;
        ~FloatingButton() override;

        void refreshAppearance();

    private:
        bool shouldHide() const;
        void snapToEdge();
        void savePosition();

        cocos2d::CCNodeRGBA* m_button = nullptr;
        VecNode* m_glass = nullptr;
        cocos2d::CCSprite* m_logo = nullptr;
        cocos2d::CCPoint m_touchStart;
        cocos2d::CCPoint m_grabOffset;
        bool m_tracking = false;
        bool m_dragging = false;
        float m_visibility = 1.f;
        float m_press = 0.f;
    };
}
