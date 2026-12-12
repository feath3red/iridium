#pragma once

// Tiny immediate-mode vector renderer used for every Iridium UI element.
//
// Shapes are tessellated into triangles with per-vertex colors (so vertical
// gradients are exact) and get a one-pixel alpha fringe for anti-aliasing,
// which keeps edges crisp on both desktop GL and GLES2 without MSAA.

#include <cocos2d.h>

#include <functional>
#include <vector>

namespace iri::ui {

    using cocos2d::ccColor4F;
    using cocos2d::CCPoint;
    using cocos2d::CCRect;
    using cocos2d::CCSize;

    ccColor4F rgba(unsigned hex, float alpha = 1.f);
    ccColor4F withAlpha(ccColor4F c, float alpha);
    ccColor4F mixColor(ccColor4F a, ccColor4F b, float t);
    ccColor4F fromColor3B(cocos2d::ccColor3B c, float alpha = 1.f);

    class Batch {
    public:
        void clear();
        bool empty() const { return m_verts.empty(); }

        void triangle(CCPoint a, CCPoint b, CCPoint c, ccColor4F ca, ccColor4F cb, ccColor4F cc);
        void quad(CCPoint a, CCPoint b, CCPoint c, CCPoint d, ccColor4F ca, ccColor4F cb, ccColor4F cc, ccColor4F cd);

        // Filled convex polygon; color is evaluated per vertex.
        void convex(std::vector<CCPoint> const& pts, std::function<ccColor4F(CCPoint)> const& color, bool antialias = true);
        void convex(std::vector<CCPoint> const& pts, ccColor4F color, bool antialias = true);

        // Rounded rectangle with a vertical gradient (top -> bottom).
        void roundRect(CCRect rect, float radius, ccColor4F top, ccColor4F bottom);
        // Rounded rectangle outline with a vertical alpha gradient.
        void roundRectBorder(CCRect rect, float radius, float width, ccColor4F top, ccColor4F bottom);

        void circle(CCPoint center, float radius, ccColor4F color);
        void circleGradient(CCPoint center, float radius, ccColor4F top, ccColor4F bottom);
        void ring(CCPoint center, float radius, float width, ccColor4F color, float startAngle = 0.f, float sweep = 6.2831853f);

        void line(CCPoint a, CCPoint b, float width, ccColor4F color, bool roundCaps = true);
        void polyline(std::vector<CCPoint> const& pts, float width, ccColor4F color);

        // Soft drop shadow under a rounded rect.
        void shadow(CCRect rect, float radius, float spread, ccColor4F color);

        void draw(float opacityMul);

        static std::vector<CCPoint> roundRectPoints(CCRect rect, float radius);

    private:
        std::vector<cocos2d::ccVertex2F> m_verts;
        std::vector<ccColor4F> m_colors;
    };

    // Size of one device pixel in points; used for AA fringes and hairlines.
    float pixel();

    // CCNodeRGBA that renders a Batch rebuilt on demand.
    class VecNode : public cocos2d::CCNodeRGBA {
    public:
        static VecNode* create(std::function<void(Batch&, CCSize const&)> builder);

        bool init() override;
        void draw() override;
        void setContentSize(CCSize const& size) override;

        void setBuilder(std::function<void(Batch&, CCSize const&)> builder);
        void markDirty() { m_dirty = true; }

    protected:
        std::function<void(Batch&, CCSize const&)> m_builder;
        Batch m_batch;
        bool m_dirty = true;
    };

    // Rounded glass panel: gradient body + specular sheen + hairline border.
    struct GlassStyle {
        ccColor4F top;
        ccColor4F bottom;
        ccColor4F borderTop;
        ccColor4F borderBottom;
        float radius = 10.f;
        float borderWidth = 1.f;
        float sheen = 0.06f;      // extra white alpha on the upper half
        ccColor4F shadow = {0, 0, 0, 0};
        float shadowSpread = 0.f;
    };

    class GlassRect : public VecNode {
    public:
        static GlassRect* create(CCSize const& size, GlassStyle const& style);
        void setStyle(GlassStyle const& style);
        GlassStyle const& style() const { return m_style; }

    protected:
        GlassStyle m_style;
    };
}
