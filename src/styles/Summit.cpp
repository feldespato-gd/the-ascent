#include "StyleKit.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;
using namespace ascent::ui::kit;

// Summit (Altitude, the road to Acu): a storm on the mountain at night. Storm clouds with
// lightning, a dark massif under the trail up to the goal peak, ranges in front.
namespace ascent::ui {

namespace {

ccColor4F const SNOW { .95f, .97f, 1.f, 1.f };

// The mountains are drawn into a draw node, then baked smooth (draw-node edges are stair-stepped).
CCNode* bake(CCDrawNode* draw, CCSize canvas) {
    draw->setContentSize(canvas);
    if (auto sprite = bakeSmooth(draw, canvas)) {
        sprite->setPosition(canvas / 2);
        return sprite;
    }
    draw->setScale(1.f);
    draw->setAnchorPoint({ 0.f, 0.f });
    draw->setPosition({ 0.f, 0.f });
    return draw;
}

void quad(CCDrawNode* draw, CCPoint a, CCPoint b, CCPoint c, CCPoint d, ccColor4F color) {
    CCPoint pts[] = { a, b, c, d };
    draw->drawPolygon(pts, 4, color, 0.f, { 0, 0, 0, 0 });
}

// A mountain range along the bottom, no snow: peaks at irregular spacing joined by softly curved
// slopes (half eased, half straight), filled down to y = 0 in thin vertical strips (each convex,
// as drawPolygon needs).
void drawRange(CCDrawNode* draw, float width, float minH, float maxH, float spacing, ccColor4F color) {
    std::vector<CCPoint> ridge;
    float x = -spacing * rnd();
    bool peak = true;
    while (x < width + spacing) {
        float h = peak ? minH + rnd() * (maxH - minH) : minH * (.35f + rnd() * .3f);
        ridge.push_back({ x, h });
        x += spacing * (.4f + rnd() * .35f);
        peak = !peak;
    }
    std::vector<CCPoint> profile;
    for (size_t i = 0; i + 1 < ridge.size(); i++) {
        auto a = ridge[i], b = ridge[i + 1];
        int n = std::max(2, static_cast<int>((b.x - a.x) / 3.f));
        for (int k = 0; k < n; k++) {
            float t = static_cast<float>(k) / n;
            float s = .5f * t + .5f * (1.f - std::cos(PI * t)) / 2.f;
            profile.push_back({ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * s });
        }
    }
    profile.push_back(ridge.back());
    for (size_t i = 0; i + 1 < profile.size(); i++) {
        auto a = profile[i], b = profile[i + 1];
        quad(draw, { a.x, 0.f }, a, b, { b.x, 0.f }, color);
    }
}

// One tall peak, its tip at `tip`: clean, slightly concave flanks, a lit face and a shaded face
// split by a straight ridge line leaning right, and a snow cap with two even points on each face
// (`snow` = how far its color goes from the rock to white). Drawn in horizontal bands (convex
// trapezoids). The snow is solid, its color mixed into the rock: translucent pieces would show stripes
// where they overlap.
void drawPeak(CCDrawNode* draw, CCPoint tip, float halfWidth, ccColor3B lit, ccColor3B shade, float snow = .9f) {
    constexpr int N = 24, CAP = 3;
    float xl[N + 1], xr[N + 1], xm[N + 1], y[N + 1];
    for (int k = 0; k <= N; k++) {
        float t = static_cast<float>(k) / N;
        float spread = halfWidth * std::pow(t, 1.2f);
        y[k] = tip.y * (1.f - t);
        xl[k] = tip.x - spread;
        xr[k] = tip.x + spread;
        xm[k] = tip.x + halfWidth * .2f * t;
    }
    auto rock = [](ccColor3B c) { return c4(c, 1.f); };
    auto mix = [&](ccColor3B c, ccColor4F to) {
        auto r = rock(c);
        return ccColor4F { r.r + (to.r - r.r) * snow, r.g + (to.g - r.g) * snow, r.b + (to.b - r.b) * snow, 1.f };
    };
    ccColor4F faces[2][2] = { { rock(lit), mix(lit, SNOW) }, { rock(shade), mix(shade, { .78f, .82f, .92f, 1.f }) } };
    for (int k = 0; k < N; k++) {
        int s = k < CAP ? 1 : 0;
        quad(draw, { xl[k], y[k] }, { xm[k], y[k] }, { xm[k + 1], y[k + 1] }, { xl[k + 1], y[k + 1] }, faces[0][s]);
        quad(draw, { xm[k], y[k] }, { xr[k], y[k] }, { xr[k + 1], y[k + 1] }, { xm[k + 1], y[k + 1] }, faces[1][s]);
    }
    if (snow <= 0.f) return;
    float drop = (tip.y - y[CAP]) * .3f;
    for (int side = 0; side < 2; side++) {
        float x0 = side == 0 ? xl[CAP] : xm[CAP], x1 = side == 0 ? xm[CAP] : xr[CAP];
        for (int i = 0; i < 2; i++) {
            float a = x0 + (x1 - x0) * i / 2.f, b = x0 + (x1 - x0) * (i + 1) / 2.f;
            CCPoint tri[] = { { a, y[CAP] + .2f }, { b, y[CAP] + .2f }, { (a + b) / 2.f, y[CAP] - drop } };
            draw->drawPolygon(tri, 3, faces[side][1], 0.f, { 0, 0, 0, 0 });
        }
    }
}

// Mist settling at the foot of the mountains, between the massif and the ranges in front.
CCLayerGradient* createMist(float width, float height, ccColor3B color, GLubyte alpha) {
    return createVerticalGradient({ width, height }, { color.r, color.g, color.b, alpha }, { color.r, color.g, color.b, 0 });
}

// A cloud drifting sideways across `width`, wrapping around.
CCSprite* createDriftingCloud(float width, float y, float cloudWidth, GLubyte opacity) {
    auto cloud = createCloud(cloudWidth, opacity);
    float x = rnd() * width;
    float speed = 5.f + rnd() * 5.f;
    float margin = cloudWidth;
    cloud->setPosition({ x, y });
    cloud->runAction(CCRepeatForever::create(CCSequence::create(
        CCMoveTo::create((width + margin - x) / speed, { width + margin, y }),
        CCPlace::create({ -margin, y }),
        CCMoveTo::create((x + margin) / speed, { x, y }),
        nullptr
    )));
    return cloud;
}

// A compass rose: four long points (north in the theme color) and four short diagonal ones,
// each split in a lit and a shaded half, inside a ring with a bead at each cardinal point. It
// swings and settles like a compass needle finding north, then rests.
CCNode* createCompassRose(Theme const& theme, float radius) {
    auto node = CCNode::create();
    ccColor3B lit { 225, 235, 255 }, shade { 120, 135, 185 };

    auto rose = CCNode::create();
    rose->addChild(createArcRing(radius + 5.f, c4(lit, .55f)));
    auto draw = CCDrawNode::create();
    for (int k = 0; k < 8; k++) {
        bool cardinal = k % 2 == 0;
        float a = PI / 2.f + k * PI / 4.f;
        float len = cardinal ? radius : radius * .55f;
        float side = radius * (cardinal ? .2f : .14f);
        CCPoint tip { std::cos(a) * len, std::sin(a) * len };
        CCPoint left { std::cos(a + PI / 4.f) * side, std::sin(a + PI / 4.f) * side };
        CCPoint right { std::cos(a - PI / 4.f) * side, std::sin(a - PI / 4.f) * side };
        auto litColor = k == 0 ? theme.primary : cardinal ? lit : lerpColor(lit, shade, .4f);
        auto shadeColor = k == 0 ? lerpColor(theme.primary, { 0, 0, 0 }, .35f) : shade;
        float alpha = cardinal ? .85f : .6f;
        CCPoint litHalf[] = { { 0.f, 0.f }, left, tip };
        CCPoint shadeHalf[] = { { 0.f, 0.f }, tip, right };
        draw->drawPolygon(litHalf, 3, c4(litColor, alpha), 0.f, { 0, 0, 0, 0 });
        draw->drawPolygon(shadeHalf, 3, c4(shadeColor, alpha), 0.f, { 0, 0, 0, 0 });
        if (cardinal) {
            auto bead = createDisc(1.4f, lit, 200);
            bead->setPosition(CCPoint { std::cos(a), std::sin(a) } * (radius + 5.f));
            rose->addChild(bead);
        }
    }
    rose->addChild(draw, -1);
    rose->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineInOut::create(CCRotateTo::create(1.4f, 28.f)),
        CCEaseSineInOut::create(CCRotateTo::create(1.2f, -16.f)),
        CCEaseSineInOut::create(CCRotateTo::create(1.f, 7.f)),
        CCEaseSineInOut::create(CCRotateTo::create(.9f, 0.f)),
        CCDelayTime::create(2.5f),
        nullptr
    )));
    node->addChild(rose);
    return node;
}

// The storm over the mountain: a black sky, a lightning flash every few seconds (a pale layer
// flickering over the whole screen) and dark clouds drifting through the upper part.
void addStorm(CCNode* node, Theme const& theme, CCSize win, int clouds, GLubyte cloudOpacity) {
    auto shade = [&](float t) { return lerpColor(theme.panel, { 0, 0, 0 }, t); };
    auto sky = createVerticalGradient({ win.width, win.height * .6f }, { 0, 0, 0, 0 }, { 0, 0, 0, 210 });
    sky->setPositionY(win.height * .4f);
    node->addChild(sky);

    auto flash = CCLayerColor::create({ 210, 220, 255, 0 }, win.width, win.height);
    flash->runAction(CCRepeatForever::create(CCSequence::create(
        CCDelayTime::create(4.f + rnd() * 3.f),
        CCFadeTo::create(.04f, 70), CCFadeTo::create(.08f, 0),
        CCFadeTo::create(.04f, 45), CCFadeTo::create(.4f, 0),
        CCDelayTime::create(3.f + rnd() * 4.f),
        nullptr
    )));
    node->addChild(flash);

    for (int i = 0; i < clouds; i++) {
        auto cloud = createDriftingCloud(win.width, win.height * (.6f + i * .36f / clouds), 110.f + rnd() * 70.f, cloudOpacity);
        cloud->setColor(shade(.55f + rnd() * .2f));
        node->addChild(cloud);
    }
}

class SummitStyle : public Style {
public:
    void addMapDecor(CCNode* node, Theme const& theme, CCPoint goal) const override {
        // A storm on the mountain at night: a black sky, storm clouds rolling past with lightning
        // flashing through them, and a dark massif under the trail (shoulders and the goal peak).
        auto win = CCDirector::get()->getWinSize();
        auto shade = [&](float t) { return lerpColor(theme.panel, { 0, 0, 0 }, t); };
        addStorm(node, theme, win, 6, 150);

        if (goal.y > 0.f) {
            float tipY = goal.y - 24.f;
            auto massif = CCDrawNode::create();
            for (float side : { -1.f, 1.f }) {
                drawPeak(massif, { goal.x + side * win.width * .27f, tipY * .62f }, win.width * .3f, shade(.6f), shade(.78f), .5f);
            }
            drawPeak(massif, { goal.x, tipY }, win.width * .42f, shade(.5f), shade(.72f), .55f);
            node->addChild(bake(massif, { win.width, tipY + 4.f }));
        }
        node->addChild(createMist(win.width, 120.f, shade(.55f), 110));
        auto back = CCDrawNode::create();
        drawRange(back, win.width, 50.f, 95.f, 110.f, c4(shade(.7f), 1.f));
        node->addChild(bake(back, { win.width, 100.f }));
        auto front = CCDrawNode::create();
        drawRange(front, win.width, 22.f, 48.f, 80.f, c4(shade(.88f), 1.f));
        node->addChild(bake(front, { win.width, 52.f }));
    }

    void addScreenDecor(CCNode* node, Theme const& theme, CCPoint goal) const override {
        // The same storm, with lower ranges along the bottom. On the finale, the summit rises
        // behind the goal and the compass rose turns around it.
        auto win = CCDirector::get()->getWinSize();
        auto shade = [&](float t) { return lerpColor(theme.panel, { 0, 0, 0 }, t); };
        addStorm(node, theme, win, 5, 120);
        if (goal.y > 0.f) {
            auto summit = CCDrawNode::create();
            drawPeak(summit, { goal.x, goal.y + 78.f }, win.width * .4f, shade(.5f), shade(.72f), .55f);
            node->addChild(bake(summit, { win.width, goal.y + 82.f }));
            auto compass = createCompassRose(theme, 58.f);
            compass->setPosition(goal);
            node->addChild(compass);
        }
        node->addChild(createMist(win.width, 90.f, shade(.55f), 100));
        auto back = CCDrawNode::create();
        drawRange(back, win.width, 34.f, 64.f, 110.f, c4(shade(.7f), 1.f));
        node->addChild(bake(back, { win.width, 68.f }));
        auto front = CCDrawNode::create();
        drawRange(front, win.width, 16.f, 32.f, 80.f, c4(shade(.88f), 1.f));
        node->addChild(bake(front, { win.width, 36.f }));
    }

    void addCardDecor(CCNode* card, Theme const& theme, CCSize size) const override {
        // A cold night on the mountain: dark sky, a moon with its halo, the goal peak behind the
        // face, dark clouds rolling past, snow falling, and a black ridge along the bottom.
        auto shade = [&](float t) { return lerpColor(theme.panel, { 0, 0, 0 }, t); };
        addVignette(card, size, 230, 60);

        CCPoint moon { size.width - 26.f, size.height - 30.f };
        auto halo = createSoftGlow(30.f, { 200, 220, 255 }, 90);
        halo->setPosition(moon);
        card->addChild(halo);
        auto disc = createDisc(7.f, { 235, 240, 255 }, 230);
        disc->setPosition(moon);
        card->addChild(disc);

        {
            auto peak = CCDrawNode::create();
            drawPeak(peak, { size.width / 2, size.height - 24.f }, 66.f, shade(.5f), shade(.68f));
            card->addChild(bake(peak, { size.width, size.height - 20.f }));
        }
        for (int i = 0; i < 2; i++) {
            auto cloud = createDriftingCloud(size.width, size.height - 40.f - i * 18.f, 60.f, 110);
            cloud->setColor(shade(.35f));
            card->addChild(cloud);
        }

        auto compass = createCompassRose(theme, 28.f);
        compass->setPosition({ size.width / 2, 44.f }); // behind the goal face
        card->addChild(compass);

        for (int i = 0; i < 14; i++) {
            auto flake = createDisc(.6f + rnd() * .7f, { 235, 240, 255 }, static_cast<GLubyte>(120 + rnd() * 120));
            float x = rnd() * size.width;
            float dur = 3.f + rnd() * 2.5f;
            runLoopAfter(flake, rnd() * dur, CCSequence::create(
                CCPlace::create({ x, size.height + 2.f }),
                CCMoveBy::create(dur, { -8.f - rnd() * 10.f, -size.height - 4.f }),
                nullptr
            ));
            card->addChild(flake);
        }

        auto ridge = CCDrawNode::create();
        drawRange(ridge, size.width, 16.f, 30.f, 50.f, c4(shade(.85f), 1.f));
        card->addChild(bake(ridge, { size.width, 34.f }));
    }
};

}

std::unique_ptr<Style> makeSummitStyle() {
    return std::make_unique<SummitStyle>();
}

}
