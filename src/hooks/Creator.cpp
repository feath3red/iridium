// Creator category: zoom unlock, free scroll, custom grid, slider unlock,
// keeping the editor UI during playtest. (Object limit lives in BaseGameLayer.cpp.)

#include "../core/Settings.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/ObjectToolbox.hpp>
#include <Geode/modify/SliderTouchLogic.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;
using namespace iri;

class $modify(IriEditorUI, EditorUI) {
    void updateZoom(float zoom) {
        if (!opt::zoomUnlock.get() || !m_editorLayer || !m_editorLayer->m_objectLayer) {
            return EditorUI::updateZoom(zoom);
        }
        float lo = std::max(0.001f, std::min(opt::zoomMin.get(), opt::zoomMax.get()));
        float hi = std::max(opt::zoomMin.get(), opt::zoomMax.get());
        float wanted = std::clamp(zoom, lo, hi);
        // Let GD do its bookkeeping inside its own range, then apply the real zoom.
        EditorUI::updateZoom(std::clamp(wanted, 0.1f, 4.f));
        auto layer = m_editorLayer->m_objectLayer;
        if (std::abs(layer->getScale() - wanted) > 1e-4f) {
            // Zoom around the screen center like GD does.
            auto win = CCDirector::sharedDirector()->getWinSize();
            auto center = layer->convertToNodeSpace(win / 2);
            layer->setScale(wanted);
            auto after = layer->convertToWorldSpace(center);
            layer->setPosition(layer->getPosition() + (win / 2 - after));
        }
    }

    void constrainGameLayerPosition(float x, float y) {
        if (opt::freeScroll.get()) return;
        EditorUI::constrainGameLayerPosition(x, y);
    }

    void showUI(bool show) {
        if (opt::keepEditorUI.get() && !show && m_editorLayer && m_editorLayer->m_playbackMode != PlaybackMode::Not) {
            show = true;
        }
        EditorUI::showUI(show);
    }
};

class $modify(IriObjectToolbox, ObjectToolbox) {
    float gridNodeSizeForKey(int key) {
        if (opt::customGrid.get()) return std::clamp(opt::gridSize.get(), 0.5f, 120.f);
        return ObjectToolbox::gridNodeSizeForKey(key);
    }
};

class $modify(IriSliderTouchLogic, SliderTouchLogic) {
    void ccTouchMoved(CCTouch* touch, CCEvent* event) {
        SliderTouchLogic::ccTouchMoved(touch, event);
        if (!opt::sliderUnlock.get() || !m_thumb) return;
        // Re-position the thumb without GD's clamp so values can exceed the track.
        auto local = this->convertTouchToNodeSpace(touch);
        if (m_rotated) {
            m_thumb->setPositionY(local.y);
        }
        else {
            m_thumb->setPositionX(local.x);
        }
        m_thumb->activate();
    }
};
