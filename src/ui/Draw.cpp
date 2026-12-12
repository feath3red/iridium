#include "Draw.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>
#include <cmath>

using namespace cocos2d;

namespace iri::ui {

    static constexpr float PI = 3.14159265358979f;
    static constexpr int CORNER_SEGMENTS = 10;

    ccColor4F rgba(unsigned hex, float alpha) {
        return ccColor4F {
            ((hex >> 16) & 0xFF) / 255.f,
            ((hex >> 8) & 0xFF) / 255.f,
            (hex & 0xFF) / 255.f,
            alpha,
        };
    }

    ccColor4F withAlpha(ccColor4F c, float alpha) {
        c.a = alpha;
        return c;
    }

    ccColor4F mixColor(ccColor4F a, ccColor4F b, float t) {
        return ccColor4F {
            a.r + (b.r - a.r) * t,
            a.g + (b.g - a.g) * t,
            a.b + (b.b - a.b) * t,
            a.a + (b.a - a.a) * t,
        };
    }

    ccColor4F fromColor3B(ccColor3B c, float alpha) {
        return ccColor4F { c.r / 255.f, c.g / 255.f, c.b / 255.f, alpha };
    }

    float pixel() {
        auto* view = CCEGLView::sharedOpenGLView();
        float pixelsPerPoint = CC_CONTENT_SCALE_FACTOR();
        if (view) pixelsPerPoint *= std::max(0.01f, view->getScaleX());
        if (pixelsPerPoint <= 0.f) return 1.f;
        return 1.f / pixelsPerPoint;
    }

    static CCPoint normalize(CCPoint p) {
        float len = std::sqrt(p.x * p.x + p.y * p.y);
        if (len < 1e-6f) return CCPoint(0, 0);
        return CCPoint(p.x / len, p.y / len);
    }

    void Batch::clear() {
        m_verts.clear();
        m_colors.clear();
    }

    void Batch::triangle(CCPoint a, CCPoint b, CCPoint c, ccColor4F ca, ccColor4F cb, ccColor4F cc) {
        m_verts.push_back({a.x, a.y});
        m_verts.push_back({b.x, b.y});
        m_verts.push_back({c.x, c.y});
        m_colors.push_back(ca);
        m_colors.push_back(cb);
        m_colors.push_back(cc);
    }

    void Batch::quad(CCPoint a, CCPoint b, CCPoint c, CCPoint d, ccColor4F ca, ccColor4F cb, ccColor4F cc, ccColor4F cd) {
        this->triangle(a, b, c, ca, cb, cc);
        this->triangle(a, c, d, ca, cc, cd);
    }

    void Batch::convex(std::vector<CCPoint> const& pts, std::function<ccColor4F(CCPoint)> const& color, bool antialias) {
        size_t n = pts.size();
        if (n < 3) return;

        CCPoint center(0, 0);
        for (auto const& p : pts) center = center + p;
        center = center * (1.f / static_cast<float>(n));
        auto cc = color(center);

        std::vector<ccColor4F> colors(n);
        for (size_t i = 0; i < n; i++) colors[i] = color(pts[i]);

        for (size_t i = 0; i < n; i++) {
            size_t j = (i + 1) % n;
            this->triangle(center, pts[i], pts[j], cc, colors[i], colors[j]);
        }

        if (!antialias) return;

        // Outward vertex normals for a counter-clockwise polygon.
        float px = pixel();
        std::vector<CCPoint> fringe(n);
        for (size_t i = 0; i < n; i++) {
            auto const& prev = pts[(i + n - 1) % n];
            auto const& cur = pts[i];
            auto const& next = pts[(i + 1) % n];
            auto d0 = normalize(cur - prev);
            auto d1 = normalize(next - cur);
            auto n0 = CCPoint(d0.y, -d0.x);
            auto n1 = CCPoint(d1.y, -d1.x);
            auto nn = normalize(n0 + n1);
            if (nn.x == 0 && nn.y == 0) nn = n1;
            fringe[i] = cur + nn * px;
        }
        for (size_t i = 0; i < n; i++) {
            size_t j = (i + 1) % n;
            this->quad(
                pts[i], pts[j], fringe[j], fringe[i],
                colors[i], colors[j], withAlpha(colors[j], 0), withAlpha(colors[i], 0)
            );
        }
    }

    void Batch::convex(std::vector<CCPoint> const& pts, ccColor4F color, bool antialias) {
        this->convex(pts, [color](CCPoint) { return color; }, antialias);
    }

    std::vector<CCPoint> Batch::roundRectPoints(CCRect rect, float radius) {
        float w = rect.size.width;
        float h = rect.size.height;
        radius = std::clamp(radius, 0.01f, std::min(w, h) / 2.f);
        float x0 = rect.getMinX(), y0 = rect.getMinY();
        float x1 = rect.getMaxX(), y1 = rect.getMaxY();

        struct Corner { float cx, cy, start; };
        Corner corners[4] = {
            {x1 - radius, y0 + radius, -PI / 2},  // bottom-right
            {x1 - radius, y1 - radius, 0},        // top-right
            {x0 + radius, y1 - radius, PI / 2},   // top-left
            {x0 + radius, y0 + radius, PI},       // bottom-left
        };

        std::vector<CCPoint> pts;
        pts.reserve(4 * (CORNER_SEGMENTS + 1));
        for (auto const& c : corners) {
            for (int s = 0; s <= CORNER_SEGMENTS; s++) {
                float a = c.start + (PI / 2) * (static_cast<float>(s) / CORNER_SEGMENTS);
                pts.emplace_back(c.cx + std::cos(a) * radius, c.cy + std::sin(a) * radius);
            }
        }
        return pts;
    }

    void Batch::roundRect(CCRect rect, float radius, ccColor4F top, ccColor4F bottom) {
        if (rect.size.width <= 0 || rect.size.height <= 0) return;
        float y0 = rect.getMinY();
        float h = rect.size.height;
        this->convex(roundRectPoints(rect, radius), [&](CCPoint p) {
            float t = std::clamp((p.y - y0) / h, 0.f, 1.f);
            return mixColor(bottom, top, t);
        });
    }

    void Batch::roundRectBorder(CCRect rect, float radius, float width, ccColor4F top, ccColor4F bottom) {
        if (rect.size.width <= 0 || rect.size.height <= 0) return;
        float px = pixel();
        width = std::max(width, px);
        auto outer = roundRectPoints(rect, radius);
        CCRect innerRect(rect.origin.x + width, rect.origin.y + width, rect.size.width - width * 2, rect.size.height - width * 2);
        auto inner = roundRectPoints(innerRect, std::max(0.01f, radius - width));
        // AA fringes just outside / inside the stroke.
        CCRect outerAA(rect.origin.x - px, rect.origin.y - px, rect.size.width + px * 2, rect.size.height + px * 2);
        auto outer2 = roundRectPoints(outerAA, radius + px);
        CCRect innerAA(innerRect.origin.x + px, innerRect.origin.y + px, innerRect.size.width - px * 2, innerRect.size.height - px * 2);
        auto inner2 = roundRectPoints(innerAA, std::max(0.01f, radius - width - px));

        float y0 = rect.getMinY();
        float h = rect.size.height;
        auto colorAt = [&](CCPoint p) {
            float t = std::clamp((p.y - y0) / h, 0.f, 1.f);
            return mixColor(bottom, top, t);
        };

        size_t n = outer.size();
        for (size_t i = 0; i < n; i++) {
            size_t j = (i + 1) % n;
            auto ci = colorAt(outer[i]);
            auto cj = colorAt(outer[j]);
            this->quad(outer[i], outer[j], inner[j], inner[i], ci, cj, cj, ci);
            this->quad(outer2[i], outer2[j], outer[j], outer[i], withAlpha(ci, 0), withAlpha(cj, 0), cj, ci);
            if (innerRect.size.width > px * 2 && innerRect.size.height > px * 2) {
                this->quad(inner[i], inner[j], inner2[j], inner2[i], ci, cj, withAlpha(cj, 0), withAlpha(ci, 0));
            }
        }
    }

    static std::vector<CCPoint> circlePoints(CCPoint center, float radius) {
        int segments = std::clamp(static_cast<int>(radius * 1.6f), 16, 96);
        std::vector<CCPoint> pts;
        pts.reserve(segments);
        for (int i = 0; i < segments; i++) {
            float a = 2 * PI * static_cast<float>(i) / segments;
            pts.emplace_back(center.x + std::cos(a) * radius, center.y + std::sin(a) * radius);
        }
        return pts;
    }

    void Batch::circle(CCPoint center, float radius, ccColor4F color) {
        if (radius <= 0) return;
        this->convex(circlePoints(center, radius), color);
    }

    void Batch::circleGradient(CCPoint center, float radius, ccColor4F top, ccColor4F bottom) {
        if (radius <= 0) return;
        float y0 = center.y - radius;
        this->convex(circlePoints(center, radius), [&](CCPoint p) {
            float t = std::clamp((p.y - y0) / (radius * 2), 0.f, 1.f);
            return mixColor(bottom, top, t);
        });
    }

    void Batch::ring(CCPoint center, float radius, float width, ccColor4F color, float startAngle, float sweep) {
        if (radius <= 0) return;
        float px = pixel();
        width = std::max(width, px);
        int segments = std::clamp(static_cast<int>(radius * 1.6f * (sweep / (2 * PI))), 8, 96);
        float rIn = radius - width / 2;
        float rOut = radius + width / 2;
        auto clear = withAlpha(color, 0);
        for (int i = 0; i < segments; i++) {
            float a0 = startAngle + sweep * static_cast<float>(i) / segments;
            float a1 = startAngle + sweep * static_cast<float>(i + 1) / segments;
            CCPoint d0(std::cos(a0), std::sin(a0));
            CCPoint d1(std::cos(a1), std::sin(a1));
            this->quad(center + d0 * rIn, center + d1 * rIn, center + d1 * rOut, center + d0 * rOut, color, color, color, color);
            this->quad(center + d0 * rOut, center + d1 * rOut, center + d1 * (rOut + px), center + d0 * (rOut + px), color, color, clear, clear);
            this->quad(center + d0 * (rIn - px), center + d1 * (rIn - px), center + d1 * rIn, center + d0 * rIn, clear, clear, color, color);
        }
    }

    void Batch::line(CCPoint a, CCPoint b, float width, ccColor4F color, bool roundCaps) {
        float px = pixel();
        float alphaMul = 1.f;
        if (width < px) {
            alphaMul = width / px;
            width = px;
        }
        color.a *= alphaMul;
        auto dir = normalize(b - a);
        if (dir.x == 0 && dir.y == 0) return;
        CCPoint nrm(-dir.y, dir.x);
        auto hw = nrm * (width / 2);
        auto fw = nrm * (width / 2 + px);
        auto clear = withAlpha(color, 0);
        this->quad(a - hw, b - hw, b + hw, a + hw, color, color, color, color);
        this->quad(a + hw, b + hw, b + fw, a + fw, color, color, clear, clear);
        this->quad(a - fw, b - fw, b - hw, a - hw, clear, clear, color, color);
        if (roundCaps && width > px * 2) {
            this->circle(a, width / 2, color);
            this->circle(b, width / 2, color);
        }
    }

    void Batch::polyline(std::vector<CCPoint> const& pts, float width, ccColor4F color) {
        for (size_t i = 1; i < pts.size(); i++) {
            this->line(pts[i - 1], pts[i], width, color, true);
        }
    }

    void Batch::shadow(CCRect rect, float radius, float spread, ccColor4F color) {
        if (spread <= 0) return;
        auto inner = roundRectPoints(rect, radius);
        CCRect outerRect(rect.origin.x - spread, rect.origin.y - spread, rect.size.width + spread * 2, rect.size.height + spread * 2);
        auto outer = roundRectPoints(outerRect, radius + spread);
        auto clear = withAlpha(color, 0);
        size_t n = inner.size();
        for (size_t i = 0; i < n; i++) {
            size_t j = (i + 1) % n;
            this->quad(inner[i], inner[j], outer[j], outer[i], color, color, clear, clear);
        }
        this->convex(inner, color, false);
    }

    void Batch::draw(float opacityMul) {
        if (m_verts.empty()) return;

        static std::vector<ccColor4F> scaled;
        scaled.resize(m_colors.size());
        for (size_t i = 0; i < m_colors.size(); i++) {
            scaled[i] = m_colors[i];
            scaled[i].a *= opacityMul;
        }

        ccGLBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        ccGLEnableVertexAttribs(kCCVertexAttribFlag_Position | kCCVertexAttribFlag_Color);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glVertexAttribPointer(kCCVertexAttrib_Position, 2, GL_FLOAT, GL_FALSE, 0, m_verts.data());
        glVertexAttribPointer(kCCVertexAttrib_Color, 4, GL_FLOAT, GL_FALSE, 0, scaled.data());
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(m_verts.size()));
        CC_INCREMENT_GL_DRAWS(1);
    }

    // ---------------- VecNode ----------------

    VecNode* VecNode::create(std::function<void(Batch&, CCSize const&)> builder) {
        auto ret = new VecNode();
        if (ret->init()) {
            ret->m_builder = std::move(builder);
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool VecNode::init() {
        if (!CCNodeRGBA::init()) return false;
        this->setShaderProgram(CCShaderCache::sharedShaderCache()->programForKey(kCCShader_PositionColor));
        this->setCascadeOpacityEnabled(true);
        this->setAnchorPoint({0.5f, 0.5f});
        return true;
    }

    void VecNode::setContentSize(CCSize const& size) {
        CCNodeRGBA::setContentSize(size);
        m_dirty = true;
    }

    void VecNode::setBuilder(std::function<void(Batch&, CCSize const&)> builder) {
        m_builder = std::move(builder);
        m_dirty = true;
    }

    void VecNode::draw() {
        if (m_dirty) {
            m_batch.clear();
            if (m_builder) m_builder(m_batch, this->getContentSize());
            m_dirty = false;
        }
        if (m_batch.empty()) return;
        CC_NODE_DRAW_SETUP();
        m_batch.draw(this->getDisplayedOpacity() / 255.f);
    }

    // ---------------- GlassRect ----------------

    GlassRect* GlassRect::create(CCSize const& size, GlassStyle const& style) {
        auto ret = new GlassRect();
        if (ret->init()) {
            ret->autorelease();
            ret->setContentSize(size);
            ret->setStyle(style);
            return ret;
        }
        delete ret;
        return nullptr;
    }

    void GlassRect::setStyle(GlassStyle const& style) {
        m_style = style;
        this->setBuilder([this](Batch& b, CCSize const& size) {
            auto const& s = m_style;
            CCRect rect(0, 0, size.width, size.height);
            if (s.shadowSpread > 0 && s.shadow.a > 0) {
                CCRect sh(0, -s.shadowSpread * 0.35f, size.width, size.height);
                b.shadow(sh, s.radius, s.shadowSpread, s.shadow);
            }
            b.roundRect(rect, s.radius, s.top, s.bottom);
            if (s.sheen > 0) {
                // Liquid-glass specular sheen: bright at the top edge, fading by mid-height.
                float h = size.height * 0.55f;
                CCRect sheenRect(0, size.height - h, size.width, h);
                auto pts = Batch::roundRectPoints(rect, s.radius);
                std::vector<CCPoint> clipped;
                clipped.reserve(pts.size());
                for (auto const& p : pts) {
                    clipped.emplace_back(p.x, std::max(p.y, sheenRect.getMinY()));
                }
                float y0 = sheenRect.getMinY();
                b.convex(clipped, [&](CCPoint p) {
                    float t = std::clamp((p.y - y0) / h, 0.f, 1.f);
                    return ccColor4F {1, 1, 1, s.sheen * t * t};
                }, false);
            }
            if (s.borderWidth > 0) {
                b.roundRectBorder(rect, s.radius, s.borderWidth, s.borderTop, s.borderBottom);
            }
        });
    }
}
