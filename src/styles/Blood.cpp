#include "StyleKit.hpp"

#include <cmath>

using namespace geode::prelude;
using namespace ascent::ui::kit;

// Blood (Red Tide, the road to Bloodbath): black and red. Blood hangs from the top edge and drips into a
// pool along the bottom (ripples where the drops land), a blood moon, blood rain (particles).
namespace ascent::ui {

namespace {

ccColor3B const BLACK { 0, 0, 0 };

// Dark blood (drips, the edge above) and the darker pool.
ccColor3B bloodColor(Theme const& theme) { return lerpColor(theme.primary, BLACK, .3f); }
ccColor3B poolColor(Theme const& theme) { return lerpColor(theme.primary, BLACK, .55f); }

// A flat ring bursting out on the pool where a drop lands: first after `delay`, then every `period`.
CCNode* createRipple(float radius, ccColor3B color, float delay, float period) {
    auto flat = CCNode::create();
    flat->setScaleY(.3f);
    auto ring = static_cast<CCNodeRGBA*>(createArcRing(radius, c4(color, 1.f)));
    ring->setOpacity(0);
    float burst = .7f;
    runLoopAfter(ring, delay, CCSequence::create(
        CCScaleTo::create(0.f, .2f),
        CCFadeTo::create(0.f, 190),
        CCSpawn::create(CCEaseSineOut::create(CCScaleTo::create(burst, 1.f)), CCFadeOut::create(burst), nullptr),
        CCDelayTime::create(period - burst),
        nullptr
    ));
    flat->addChild(ring);
    return flat;
}

// A drip hanging from its origin: it swells slowly, lets a drop fall `fall` points down and
// draws back, over and over. `firstLanding` and `period` tell when its drops land (for the ripple).
CCNode* createDrip(float width, float length, float fall, ccColor3B color, float& firstLanding, float& period) {
    auto node = CCNode::create();
    float grow = 2.5f + rnd() * 3.f;
    float drop = .35f + std::sqrt(fall) * .045f;
    float wait = .8f + rnd() * 1.5f;
    period = grow + drop + wait;
    float start = rnd() * period;

    // The body: a smooth disc stretched down from the top.
    auto body = createDisc(width / 2.f, color);
    body->setAnchorPoint({ .5f, 1.f });
    float s = body->getScaleX();
    float shortY = s * length * .45f / width;
    float longY = s * length / width;
    body->setScaleY(shortY);
    runLoopAfter(body, start, CCSequence::create(
        CCEaseSineIn::create(CCScaleTo::create(grow, s, longY)),
        CCEaseSineOut::create(CCScaleTo::create(.3f, s, shortY)),
        CCDelayTime::create(period - grow - .3f),
        nullptr
    ));
    node->addChild(body);

    // The drop at its tip: rides down with the body, falls, and grows back at the short tip.
    float r = width * .7f;
    CCPoint shortTip { 0.f, -length * .45f + r * .4f };
    CCPoint longTip { 0.f, -length + r * .4f };
    auto tip = createDisc(r, lerpColor(color, { 255, 60, 60 }, .25f));
    tip->setPosition(shortTip);
    runLoopAfter(tip, start, CCSequence::create(
        CCEaseSineIn::create(CCMoveTo::create(grow, longTip)),
        CCEaseIn::create(CCMoveBy::create(drop, { 0.f, -(fall - length) }), 2.f),
        CCFadeOut::create(0.f),
        CCPlace::create(shortTip),
        CCDelayTime::create(wait - .3f),
        CCFadeIn::create(.3f),
        nullptr
    ));
    node->addChild(tip);
    firstLanding = start + grow + drop;
    return node;
}

// Blood along the top edge: a dark band with a soft, lumpy lower edge and drips hanging from it,
// their drops falling into the pool at `poolY` (ripples there).
CCNode* createBleedingEdge(Theme const& theme, float width, float top, float poolY, int drips, float scale) {
    auto node = CCNode::create();
    auto color = bloodColor(theme);
    auto band = CCLayerColor::create({ color.r, color.g, color.b, 255 }, width, 18.f * scale);
    band->setPosition({ 0.f, top - 12.f * scale });
    node->addChild(band);
    for (float x = 0.f; x < width + 10.f; x += 9.f * scale) {
        auto blob = createDisc((5.f + rnd() * 7.f) * scale, color);
        blob->setPosition({ x, top - 12.f * scale });
        node->addChild(blob);
    }

    for (int i = 0; i < drips; i++) {
        float x = width * (i + .25f + rnd() * .5f) / drips;
        float length = (10.f + rnd() * 26.f) * scale;
        float hang = top - 12.f * scale;
        float fall = hang - poolY;
        float first = 0.f, period = 1.f;
        auto drip = createDrip((2.4f + rnd() * 1.8f) * scale, length, fall, color, first, period);
        drip->setPosition({ x, hang });
        node->addChild(drip);
        auto ripple = createRipple((9.f + rnd() * 5.f) * scale, lerpColor(theme.primary, { 255, 255, 255 }, .2f), first, period);
        ripple->setPosition({ x, poolY - 2.f * scale });
        node->addChild(ripple);
    }
    return node;
}

// The pool along the bottom: dark blood with a lumpy surface that breathes, and a faint sheen.
CCNode* createPool(Theme const& theme, float width, float height, float scale) {
    auto node = CCNode::create();
    auto deep = poolColor(theme);
    auto surface = lerpColor(deep, theme.primary, .35f);
    node->addChild(createVerticalGradient({ width, height }, { 10, 0, 2, 255 }, { deep.r, deep.g, deep.b, 255 }));
    for (float x = 0.f; x < width + 20.f; x += 22.f * scale) {
        auto lump = createDisc((14.f + rnd() * 10.f) * scale, deep);
        lump->setScaleY(lump->getScaleX() * .3f);
        lump->setPosition({ x, height });
        float sy = lump->getScaleY();
        float sx = lump->getScaleX();
        float period = 1.8f + rnd() * 1.4f;
        lump->runAction(CCRepeatForever::create(CCSequence::create(
            CCEaseSineInOut::create(CCScaleTo::create(period, sx, sy * 1.35f)),
            CCEaseSineInOut::create(CCScaleTo::create(period, sx, sy)),
            nullptr
        )));
        node->addChild(lump);
    }
    auto sheen = createVerticalGradient({ width, 3.f * scale }, { surface.r, surface.g, surface.b, 0 }, { surface.r, surface.g, surface.b, 120 });
    sheen->setPosition({ 0.f, height - 3.f * scale });
    node->addChild(sheen);
    return node;
}

// A dark red moon with a dim halo.
CCNode* createBloodMoon(Theme const& theme, float radius) {
    auto node = CCNode::create();
    node->addChild(createSoftGlow(radius * 2.2f, theme.primary, 70));
    node->addChild(createDisc(radius, lerpColor(theme.primary, BLACK, .2f)));
    auto shade = createDisc(radius * .92f, lerpColor(theme.primary, BLACK, .45f), 150);
    shade->setPosition({ radius * .18f, -radius * .12f });
    node->addChild(shade);
    return node;
}

// A five-pointed star inside a ring, in thin red lines over a soft red glow, slowly turning.
CCNode* createDemonStar(Theme const& theme, float radius) {
    auto node = CCNode::create();
    // The glow beats like a heart: two quick beats, then a rest.
    auto glow = createSoftGlow(radius * 1.5f, theme.primary, 120);
    glow->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineOut::create(CCScaleTo::create(.12f, 1.14f)),
        CCEaseSineIn::create(CCScaleTo::create(.14f, 1.f)),
        CCEaseSineOut::create(CCScaleTo::create(.12f, 1.09f)),
        CCEaseSineIn::create(CCScaleTo::create(.22f, 1.f)),
        CCDelayTime::create(.9f),
        nullptr
    )));
    node->addChild(glow);

    auto seal = CCNode::create();
    auto color = lerpColor(theme.primary, { 255, 255, 255 }, .1f);
    auto ring = createArcRing(radius, c4(color, .85f));
    seal->addChild(ring);
    auto lines = CCDrawNode::create();
    lines->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
    float r = radius * .96f;
    auto point = [r](int k) {
        float a = PI / 2.f + k * 2.f * PI / 5.f;
        return CCPoint { std::cos(a) * r, std::sin(a) * r };
    };
    for (int k = 0; k < 5; k++) {
        drawSolid(lines, { point(k), point(k + 2) }, .9f, c4(color, .7f));
    }
    seal->addChild(lines);
    seal->runAction(CCRepeatForever::create(CCRotateBy::create(40.f, 360.f)));
    node->addChild(seal);
    return node;
}

// A blood splatter: a blob, droplets scattered around it and a few streaks flung outward.
CCNode* createSplatter(float radius, ccColor3B color) {
    auto node = CCNode::create();
    node->addChild(createDisc(radius, color));
    for (int i = 0; i < 7; i++) {
        float a = rnd() * 2.f * PI;
        float d = radius * (1.3f + rnd() * 1.1f);
        auto drop = createDisc(radius * (.12f + rnd() * .22f), color);
        drop->setPosition({ std::cos(a) * d, std::sin(a) * d });
        node->addChild(drop);
    }
    for (int i = 0; i < 3; i++) {
        float a = rnd() * 2.f * PI;
        auto streak = createDisc(radius * .22f, color);
        streak->setScaleY(streak->getScaleX() * 3.5f);
        streak->setAnchorPoint({ .5f, 0.f });
        streak->setPosition({ std::cos(a) * radius * .7f, std::sin(a) * radius * .7f });
        streak->setRotation(90.f - a * 180.f / PI);
        node->addChild(streak);
    }
    return node;
}

// A row of GD spikes as black silhouettes with a red rim, standing along the bottom (heights 7-16
// points times `scale`).
CCNode* createSpikeRow(Theme const& theme, float width, float baseY, float scale = 1.f) {
    auto node = CCNode::create();
    auto rimColor = lerpColor(theme.primary, { 255, 255, 255 }, .1f);
    float x = 4.f + rnd() * 6.f;
    while (x < width) {
        float h = (7.f + rnd() * 9.f) * scale;
        for (int layer = 0; layer < 2; layer++) {
            auto spike = CCSprite::createWithSpriteFrameName("spike_01_001.png");
            float scale = h / std::max(spike->getContentHeight(), 1.f) * (layer == 0 ? 1.18f : 1.f);
            spike->setScale(scale);
            spike->setAnchorPoint({ .5f, 0.f });
            spike->setPosition({ x, baseY - (layer == 0 ? 1.f : 0.f) });
            spike->setColor(layer == 0 ? rimColor : ccColor3B { 8, 0, 2 });
            node->addChild(spike);
        }
        x += h * (.75f + rnd() * .6f);
    }
    return node;
}

// Blood rain inside an area: `count` smooth, slanted drops falling on a loop.
void addBloodRain(CCNode* parent, Theme const& theme, CCSize size, int count) {
    float slant = .15f;
    for (int i = 0; i < count; i++) {
        auto drop = createDisc(.45f + rnd() * .35f, lerpColor(lerpColor(theme.primary, BLACK, .4f), theme.primary, rnd()));
        drop->setScaleY(drop->getScaleX() * (4.f + rnd() * 5.f));
        drop->setRotation(std::atan(slant) * 180.f / PI);
        drop->setOpacity(static_cast<GLubyte>(130 + rnd() * 120));
        float x = rnd() * (size.width + size.height * slant);
        float fall = size.height + 20.f;
        float dur = fall / (110.f + rnd() * 90.f);
        drop->setPosition({ -50.f, 0.f });
        runLoopAfter(drop, rnd() * dur, CCSequence::create(
            CCPlace::create({ x, size.height + 10.f }),
            CCMoveBy::create(dur, { -fall * slant, -fall }),
            nullptr
        ));
        parent->addChild(drop);
    }
}

class BloodStyle : public Style {
public:
    void addMapDecor(CCNode* node, Theme const& theme, CCPoint) const override {
        auto win = CCDirector::get()->getWinSize();
        addVignette(node, win, 170, 120);
        auto moon = createBloodMoon(theme, 30.f);
        moon->setPosition({ win.width - 68.f, win.height - 78.f });
        node->addChild(moon);
        // Blood splattered on the empty spots: the corners and sides, away from the road.
        auto splatColor = lerpColor(theme.primary, BLACK, .35f);
        struct Splat { float x, y, radius; };
        for (auto [x, y, radius] : { Splat { .1f, .74f, 8.f }, Splat { .2f, .84f, 4.f }, Splat { .04f, .37f, 6.f },
                                     Splat { .96f, .4f, 7.f }, Splat { .9f, .58f, 4.f } }) {
            auto splat = createSplatter(radius, splatColor);
            splat->setPosition({ win.width * x, win.height * y });
            node->addChild(splat);
        }

        // Black spikes standing in the pool, like on the card.
        float poolH = 16.f;
        node->addChild(createSpikeRow(theme, win.width, poolH - 5.f, 1.6f), 2);
        node->addChild(createPool(theme, win.width, poolH, 1.f), 3);
        node->addChild(createBleedingEdge(theme, win.width, win.height, poolH, 9, 1.f), 1);
    }

    void addScreenDecor(CCNode* node, Theme const& theme, CCPoint goal) const override {
        // Blood running from the top into a shallow pool at the bottom, splatters on the sides
        // (outside the level panel). On the finale, the demon star turns behind the goal under
        // the blood moon.
        auto win = CCDirector::get()->getWinSize();
        addVignette(node, win, 170, 120);
        auto splatColor = lerpColor(theme.primary, BLACK, .35f);
        struct Splat { float x, y, radius; };
        for (auto [x, y, radius] : { Splat { .035f, .62f, 7.f }, Splat { .03f, .3f, 4.f },
                                     Splat { .965f, .4f, 6.f }, Splat { .97f, .72f, 4.f } }) {
            auto splat = createSplatter(radius, splatColor);
            splat->setPosition({ win.width * x, win.height * y });
            node->addChild(splat);
        }
        if (goal.y > 0.f) {
            auto moon = createBloodMoon(theme, 24.f);
            moon->setPosition({ win.width - 62.f, win.height - 70.f });
            node->addChild(moon);
            auto star = createDemonStar(theme, 62.f);
            star->setPosition(goal);
            node->addChild(star);
        }
        float poolH = 10.f;
        node->addChild(createPool(theme, win.width, poolH, 1.f), 3);
        node->addChild(createBleedingEdge(theme, win.width, win.height, poolH, 7, 1.f), 1);
    }

    CCNode* createCurrentMarker(Theme const& theme) const override {
        return createDashRing(24.f, c4(theme.accent, .9f));
    }

    void addCardDecor(CCNode* card, Theme const& theme, CCSize size) const override {
        // Pitch black with red: a demon star turning behind the goal face (centered 44 up the
        // banner), blood rain, blood dripping from the top into a pool along the bottom.
        auto black = CCLayerColor::create({ 0, 0, 0, 215 }, size.width, size.height);
        card->addChild(black);
        auto p = theme.primary;
        card->addChild(createVerticalGradient({ size.width, size.height * .55f }, { p.r, p.g, p.b, 90 }, { p.r, p.g, p.b, 0 }));

        auto star = createDemonStar(theme, 31.f);
        star->setPosition({ size.width / 2.f, 44.f });
        card->addChild(star);

        // Splatters on the empty sides, left of the star low and right of it high.
        auto splatColor = lerpColor(theme.primary, BLACK, .25f);
        auto left = createSplatter(5.f, splatColor);
        left->setPosition({ 17.f, 34.f });
        card->addChild(left);
        auto right = createSplatter(4.f, splatColor);
        right->setPosition({ size.width - 18.f, 66.f });
        card->addChild(right);

        addBloodRain(card, theme, size, 16);
        float poolH = 9.f;
        card->addChild(createSpikeRow(theme, size.width, poolH - 3.f), 2);
        card->addChild(createPool(theme, size.width, poolH, .5f), 3);
        card->addChild(createBleedingEdge(theme, size.width, size.height, poolH, 4, .6f), 1);
    }
};

}

std::unique_ptr<Style> makeBloodStyle() {
    return std::make_unique<BloodStyle>();
}

}
