#include "Icons.hpp"

#include <cmath>

using namespace cocos2d;

namespace iri::ui {

    static constexpr float PI = 3.14159265358979f;

    void drawIcon(Batch& b, Icon icon, CCPoint c, float s, ccColor4F col) {
        float w = std::max(1.f, s * 0.095f);   // stroke width
        float h = s / 2;                        // half extent
        auto P = [&](float x, float y) { return CCPoint(c.x + x * h, c.y + y * h); };

        switch (icon) {
            case Icon::Global: {
                b.ring(c, h * 0.82f, w, col);
                b.line(P(-0.82f, 0), P(0.82f, 0), w * 0.8f, col);
                // meridian ellipse approximated with two arcs
                std::vector<CCPoint> left, right;
                for (int i = 0; i <= 16; i++) {
                    float a = -PI / 2 + PI * i / 16.f;
                    left.push_back(P(-std::cos(a) * 0.38f, std::sin(a) * 0.82f));
                    right.push_back(P(std::cos(a) * 0.38f, std::sin(a) * 0.82f));
                }
                b.polyline(left, w * 0.8f, col);
                b.polyline(right, w * 0.8f, col);
                break;
            }
            case Icon::Level: {
                // mountain + sun: "level / visuals"
                b.polyline({P(-0.85f, -0.6f), P(-0.25f, 0.25f), P(0.1f, -0.15f), P(0.35f, 0.15f), P(0.85f, -0.6f)}, w, col);
                b.line(P(-0.9f, -0.62f), P(0.9f, -0.62f), w, col);
                b.ring(P(0.45f, 0.58f), h * 0.18f, w * 0.85f, col);
                break;
            }
            case Icon::Bypass: {
                // open padlock
                b.roundRectBorder(CCRect(c.x - h * 0.65f, c.y - h * 0.8f, h * 1.3f, h * 0.95f), h * 0.18f, w, col, col);
                b.ring(P(-0.05f, 0.3f), h * 0.42f, w, col, 0, PI);
                b.line(P(-0.47f, 0.3f), P(-0.47f, 0.15f), w, col);
                b.circle(P(0, -0.35f), h * 0.11f, col);
                break;
            }
            case Icon::Player: {
                // isometric cube (matches the Iridium logo)
                CCPoint top = P(0, 0.85f), l = P(-0.74f, 0.45f), r = P(0.74f, 0.45f), m = P(0, 0.05f);
                CCPoint bl = P(-0.74f, -0.42f), br = P(0.74f, -0.42f), bm = P(0, -0.85f);
                b.convex({m, r, top, l}, withAlpha(col, col.a * 0.55f), true);
                b.convex({bm, br, r, m}, withAlpha(col, col.a * 0.85f), true);
                b.convex({bl, bm, m, l}, col, true);
                break;
            }
            case Icon::Bot: {
                b.roundRectBorder(CCRect(c.x - h * 0.75f, c.y - h * 0.65f, h * 1.5f, h * 1.15f), h * 0.25f, w, col, col);
                b.circle(P(-0.3f, -0.08f), h * 0.13f, col);
                b.circle(P(0.3f, -0.08f), h * 0.13f, col);
                b.line(P(0, 0.5f), P(0, 0.8f), w, col);
                b.circle(P(0, 0.85f), h * 0.12f, col);
                b.line(P(-0.25f, -0.4f), P(0.25f, -0.4f), w * 0.8f, col);
                break;
            }
            case Icon::Creator: {
                // pencil
                b.line(P(-0.6f, -0.6f), P(0.45f, 0.45f), w * 2.6f, col, false);
                b.convex({P(-0.85f, -0.85f), P(-0.52f, -0.75f), P(-0.75f, -0.52f)}, col);
                b.line(P(0.52f, 0.52f), P(0.72f, 0.72f), w * 2.6f, withAlpha(col, col.a * 0.6f), false);
                break;
            }
            case Icon::Labels: {
                // tag
                std::vector<CCPoint> tag = {P(-0.8f, 0.15f), P(-0.15f, 0.8f), P(0.8f, 0.8f), P(0.8f, -0.15f), P(0.15f, -0.8f), P(-0.8f, 0.15f)};
                b.polyline(tag, w, col);
                b.ring(P(0.45f, 0.45f), h * 0.12f, w * 0.85f, col);
                break;
            }
            case Icon::Shortcuts: {
                // keyboard
                b.roundRectBorder(CCRect(c.x - h * 0.9f, c.y - h * 0.55f, h * 1.8f, h * 1.1f), h * 0.18f, w, col, col);
                for (int row = 0; row < 2; row++) {
                    for (int k = 0; k < 4; k++) {
                        b.circle(P(-0.54f + k * 0.36f, 0.2f - row * 0.32f), w * 0.6f, col);
                    }
                }
                b.line(P(-0.4f, -0.32f), P(0.4f, -0.32f), w, col);
                break;
            }
            case Icon::Interface: {
                // sliders
                float ys[3] = {0.55f, 0, -0.55f};
                float knobs[3] = {-0.3f, 0.35f, -0.05f};
                for (int i = 0; i < 3; i++) {
                    b.line(P(-0.85f, ys[i]), P(0.85f, ys[i]), w, col);
                    b.circle(P(knobs[i], ys[i]), h * 0.17f, col);
                }
                break;
            }
            case Icon::Gear: {
                int teeth = 8;
                float rOut = 0.95f, rIn = 0.7f;
                std::vector<CCPoint> pts;
                for (int i = 0; i < teeth * 4; i++) {
                    float a = 2 * PI * i / (teeth * 4.f) + PI / (teeth * 4.f);
                    float r = (i % 4 == 0 || i % 4 == 1) ? rOut : rIn;
                    pts.push_back(P(std::cos(a) * r, std::sin(a) * r));
                }
                pts.push_back(pts.front());
                b.polyline(pts, w * 0.9f, col);
                b.ring(c, h * 0.3f, w * 0.9f, col);
                break;
            }
            case Icon::Info: {
                b.ring(c, h * 0.88f, w * 0.85f, col);
                b.circle(P(0, 0.42f), w * 0.75f, col);
                b.line(P(0, -0.45f), P(0, 0.1f), w * 1.1f, col);
                break;
            }
            case Icon::Close: {
                b.line(P(-0.6f, -0.6f), P(0.6f, 0.6f), w * 1.1f, col);
                b.line(P(-0.6f, 0.6f), P(0.6f, -0.6f), w * 1.1f, col);
                break;
            }
            case Icon::Search: {
                b.ring(P(-0.15f, 0.15f), h * 0.55f, w, col);
                b.line(P(0.27f, -0.27f), P(0.8f, -0.8f), w * 1.2f, col);
                break;
            }
            case Icon::Check: {
                b.polyline({P(-0.62f, 0.02f), P(-0.18f, -0.45f), P(0.65f, 0.5f)}, w * 1.4f, col);
                break;
            }
            case Icon::Back: {
                b.polyline({P(0.3f, 0.7f), P(-0.4f, 0), P(0.3f, -0.7f)}, w * 1.2f, col);
                break;
            }
            case Icon::Plus: {
                b.line(P(-0.7f, 0), P(0.7f, 0), w * 1.1f, col);
                b.line(P(0, -0.7f), P(0, 0.7f), w * 1.1f, col);
                break;
            }
            case Icon::Trash: {
                b.line(P(-0.75f, 0.55f), P(0.75f, 0.55f), w, col);
                b.line(P(-0.25f, 0.75f), P(0.25f, 0.75f), w, col);
                b.polyline({P(-0.55f, 0.45f), P(-0.45f, -0.8f), P(0.45f, -0.8f), P(0.55f, 0.45f)}, w, col);
                break;
            }
            case Icon::Save: {
                b.roundRectBorder(CCRect(c.x - h * 0.75f, c.y - h * 0.75f, h * 1.5f, h * 1.5f), h * 0.15f, w, col, col);
                b.roundRect(CCRect(c.x - h * 0.4f, c.y + h * 0.25f, h * 0.8f, h * 0.45f), h * 0.05f, col, col);
                b.ring(P(0, -0.3f), h * 0.2f, w * 0.85f, col);
                break;
            }
            case Icon::Play: {
                b.convex({P(-0.45f, -0.7f), P(0.75f, 0), P(-0.45f, 0.7f)}, col);
                break;
            }
            case Icon::Record: {
                b.circle(c, h * 0.62f, col);
                break;
            }
            case Icon::Step: {
                b.convex({P(-0.75f, -0.65f), P(0.25f, 0), P(-0.75f, 0.65f)}, col);
                b.line(P(0.55f, -0.65f), P(0.55f, 0.65f), w * 1.5f, col, false);
                break;
            }
            case Icon::Flag: {
                b.line(P(-0.6f, -0.85f), P(-0.6f, 0.85f), w, col);
                b.convex({P(-0.6f, 0.05f), P(0.7f, 0.42f), P(-0.6f, 0.85f)}, col);
                break;
            }
        }
    }

    VecNode* createIcon(Icon icon, float size, ccColor4F color) {
        auto node = VecNode::create([icon, color](Batch& b, CCSize const& sz) {
            drawIcon(b, icon, CCPoint(sz.width / 2, sz.height / 2), std::min(sz.width, sz.height), color);
        });
        node->setContentSize(CCSize(size, size));
        return node;
    }
}
