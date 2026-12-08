#include "StyleKit.hpp"

#include <cmath>

using namespace geode::prelude;
using namespace ascent::ui::kit;

// Inferno (Inferno, the road to Nine Circles): the nine circles around a glowing abyss, a bed
// of GD fire along the bottom, lava path, gothic font.
namespace ascent::ui {

namespace {

ccColor3B const FIRE_CORE { 255, 220, 120 };

// Nine faint, evenly spaced circles around a soft glow below the screen (the abyss).
CCNode* createAbyss(Theme const& theme) {
    auto win = CCDirector::get()->getWinSize();
    auto node = CCNode::create();
    CCPoint center { win.width / 2, -win.height * .2f };

    auto glow = createSoftGlow(win.height * .95f, theme.primary, 110);
    glow->setPosition(center);
    glow->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineInOut::create(CCScaleTo::create(3.f, 1.06f)),
        CCEaseSineInOut::create(CCScaleTo::create(3.f, 1.f)),
        nullptr
    )));
    node->addChild(glow);

    // The circles: soft line pieces (draw-node segments have round caps, and their overlaps
    // would show as dots), drawn once into a screen-size texture with drawMax so their joints don't
    // add up into lines. Only the pieces on screen are made.
    CCSpriteBatchNode* rings = nullptr;
    for (int i = 0; i < 9; i++) {
        float radius = 120.f + i * 46.f;
        int count = static_cast<int>(2.f * PI * radius / 6.f);
        auto opacity = static_cast<GLubyte>(200 - i * 14);
        for (int s = 0; s < count; s++) {
            float a0 = 2.f * PI * s / count, a1 = 2.f * PI * (s + 1) / count;
            CCPoint p0 = center + CCPoint { std::cos(a0), std::sin(a0) } * radius;
            CCPoint p1 = center + CCPoint { std::cos(a1), std::sin(a1) } * radius;
            auto mid = (p0 + p1) * .5f;
            if (mid.x < -10.f || mid.x > win.width + 10.f || mid.y < -10.f || mid.y > win.height + 10.f) continue;
            auto piece = createGlowLinePiece(theme.primary, opacity);
            if (!rings) {
                rings = CCSpriteBatchNode::createWithTexture(piece->getTexture());
                rings->setBlendFunc({ GL_ONE, GL_ONE });
            }
            placeLinePiece(piece, p0, p1, 1.4f);
            rings->addChild(piece);
        }
    }
    if (rings) {
        if (auto canvas = createMaxCanvas(win)) {
            drawMax(canvas, rings);
            canvas->setPosition(win / 2);
            node->addChild(canvas);
        }
    }
    return node;
}

CCNode* createFireBed(Theme const& theme, float width, float height, bool glowingBase = true, float inset = 0.f) {
    // A wall of fire: overlapping tongues (each about half as wide as tall) a third of their
    // height apart, tall ones behind, short ones in front, on a glowing base that hides where
    // they start (or, without it, on whatever the caller puts under them). With an inset the
    // flames stay that far inside both ends (so the last one can't spill over a card's edge).
    auto node = CCNode::create();
    auto body = lerpColor(theme.primary, { 255, 120, 30 }, .5f);
    float spacing = height * .3f;
    float from = inset > 0.f ? inset : -spacing * .5f;
    float to = inset > 0.f ? width - inset + .01f : width + spacing;
    int i = 0;
    for (float x = from; x < to; x += spacing, i++) {
        float wave = .82f + .18f * std::sin(x * .05f);
        bool tall = i % 2 == 0;
        auto flame = createFlame(height * wave * (tall ? 1.f : .62f), body, FIRE_CORE);
        flame->setPosition({ x, -height * .08f });
        node->addChild(flame, tall ? 0 : 1);
    }
    if (glowingBase) {
        auto base = createVerticalGradient({ width, height * .3f }, { 255, 150, 60, 200 }, { body.r, body.g, body.b, 0 });
        base->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
        node->addChild(base, 2);
    }
    return node;
}

// Three broken circles turning around a point, every other one the other way (the emblem behind
// the goal on the card and the finale screen).
CCNode* createTurningCircles(Theme const& theme, float radius, float gap) {
    auto node = CCNode::create();
    for (int i = 0; i < 3; i++) {
        auto ring = createArcRing(radius + i * gap, c4(lerpColor(theme.primary, FIRE_CORE, .3f), .45f - i * .1f), 3);
        ring->setRotation(i * 40.f);
        ring->runAction(CCRepeatForever::create(CCRotateBy::create(14.f + i * 5.f, i % 2 ? -360.f : 360.f)));
        node->addChild(ring);
    }
    return node;
}

// A glow behind the goal, breathing.
CCNode* createPulsingGlow(float radius, ccColor3B color, GLubyte opacity) {
    auto glow = createSoftGlow(radius, color, opacity);
    glow->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineInOut::create(CCScaleTo::create(1.4f, 1.1f)),
        CCEaseSineInOut::create(CCScaleTo::create(1.4f, 1.f)),
        nullptr
    )));
    return glow;
}

class InfernoStyle : public Style {
public:
    void addMapDecor(CCNode* node, Theme const& theme, CCPoint) const override {
        auto win = CCDirector::get()->getWinSize();
        node->addChild(createAbyss(theme));
        auto p = theme.primary;
        node->addChild(createVerticalGradient({ win.width, 90.f }, { p.r, p.g, p.b, 110 }, { p.r, p.g, p.b, 0 }), 4);
        node->addChild(createFireBed(theme, win.width, 50.f), 5);
    }

    void addScreenDecor(CCNode* node, Theme const& theme, CCPoint goal) const override {
        // Like the map, lower: the abyss glowing below, dark above the header, a shorter wall of
        // fire along the bottom. On the finale, the circles turn around the goal.
        auto win = CCDirector::get()->getWinSize();
        node->addChild(createAbyss(theme));
        addVignette(node, win, 190, 0);
        auto p = theme.primary;
        node->addChild(createVerticalGradient({ win.width, 70.f }, { p.r, p.g, p.b, 90 }, { p.r, p.g, p.b, 0 }), 4);
        node->addChild(createFireBed(theme, win.width, 36.f), 5);
        if (goal.y > 0.f) {
            auto glow = createPulsingGlow(90.f, theme.primary, 170);
            glow->setPosition(goal);
            node->addChild(glow);
            auto circles = createTurningCircles(theme, 58.f, 13.f);
            circles->setPosition(goal);
            node->addChild(circles);
        }
    }

    // Lava-orange road dots (the theme red reads too dark on the dots).
    ccColor3B pathColor(Theme const&) const override { return { 255, 150, 60 }; }

    CCNode* createCurrentMarker(Theme const&) const override {
        return createDashRing(24.f, c4({ 255, 160, 70 }, .9f));
    }

    void addCardDecor(CCNode* card, Theme const& theme, CCSize size) const override {
        // Dark from above, burning from below: a vignette, heat rising off a wall of fire, the
        // circles turning around a glow behind the goal face (centered 44 up the banner), embers,
        // and tall flames climbing both sides.
        auto p = theme.primary;
        addVignette(card, size, 230, 0);
        card->addChild(createVerticalGradient({ size.width, size.height * .6f }, { p.r, p.g, p.b, 150 }, { p.r, p.g, p.b, 0 }));

        CCPoint face { size.width / 2, 44.f };
        auto glow = createPulsingGlow(58.f, theme.primary, 190);
        glow->setPosition(face);
        card->addChild(glow);
        auto circles = createTurningCircles(theme, 31.f, 9.f);
        circles->setPosition(face);
        card->addChild(circles);

        for (int i = 0; i < 16; i++) {
            auto ember = createDisc(.8f + rnd() * 1.2f, lerpColor(theme.primary, FIRE_CORE, .4f + rnd() * .6f), 0);
            ember->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
            float x = 8.f + rnd() * (size.width - 16.f);
            float dur = 2.2f + rnd() * 1.6f;
            runLoopAfter(ember, rnd() * dur, CCSequence::create(
                CCPlace::create({ x, 14.f }),
                CCSpawn::create(
                    CCEaseSineOut::create(CCMoveBy::create(dur, { (rnd() - .5f) * 24.f, size.height * .75f })),
                    CCSequence::create(CCFadeTo::create(dur * .25f, 230), CCDelayTime::create(dur * .35f), CCFadeOut::create(dur * .4f), nullptr),
                    nullptr
                ),
                nullptr
            ));
            card->addChild(ember);
        }

        // The fire burns on black ground: the flames start inside a solid dark strip along the
        // bottom (reaching under the banner edge, so nothing bright peeks out below it) that fades
        // upward. A glowing base or a fade over cut-off flames would leave a hard line there.
        // Tall flames climbing both sides, leaning in a little, so the fire frames the goal. Kept
        // inside the edges.
        auto sideBody = lerpColor(theme.primary, { 255, 120, 30 }, .5f);
        for (int side = 0; side < 2; side++) {
            for (int k = 0; k < 2; k++) {
                float h = k == 0 ? 58.f : 40.f;
                float x = k == 0 ? 14.f : 25.f;
                auto flame = createFlame(h, sideBody, FIRE_CORE, k == 0 ? 1 : 3);
                flame->setPosition({ side == 0 ? x : size.width - x, 2.f });
                flame->setRotation(side == 0 ? 7.f : -7.f);
                card->addChild(flame);
            }
        }

        auto bed = createFireBed(theme, size.width, 30.f, false, 7.f);
        bed->setPositionY(3.f);
        card->addChild(bed);
        auto ground = CCLayerColor::create({ 0, 0, 0, 255 }, size.width, 8.f);
        ground->setPositionY(-4.f);
        card->addChild(ground);
        auto fade = createVerticalGradient({ size.width, 10.f }, { 0, 0, 0, 255 }, { 0, 0, 0, 0 });
        fade->setPositionY(4.f);
        card->addChild(fade);
    }
};

}

std::unique_ptr<Style> makeInfernoStyle() {
    return std::make_unique<InfernoStyle>();
}

}
