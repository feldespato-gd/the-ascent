#include "StyleKit.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;
using namespace ascent::ui::kit;

// Temple (Sanctum, the road to Acropolis): a dark temple at night, black, grey and white. Stone
// columns framing the screen, the temple on the hill where the road ends, braziers burning with
// a pale, cold fire, fog and falling ash. The road is lit white where you've walked and dark stone
// ahead. Emblem: a ring of Greek key (meander) turning slowly behind the goal.
namespace ascent::ui {

namespace {

ccColor3B const STONE { 30, 30, 36 };
ccColor3B const STONE_DARK { 16, 16, 20 };
ccColor3B const MOONLIT { 150, 152, 168 };
ccColor3B const GHOST_FIRE { 96, 102, 128 }; // darker than the core, so the flicker shows
ccColor3B const GHOST_CORE { 236, 238, 246 };

// Draw-node colors are added premultiplied: a color with a low alpha still shows at full
// brightness (faint edges come out solid white), so scale the color by the alpha first.
ccColor4F pm(ccColor3B color, float alpha) {
    return { color.r / 255.f * alpha, color.g / 255.f * alpha, color.b / 255.f * alpha, alpha };
}

void fillRect(CCDrawNode* draw, float x0, float y0, float x1, float y1, ccColor4F color) {
    CCPoint p[] = { { x0, y0 }, { x1, y0 }, { x1, y1 }, { x0, y1 } };
    draw->drawPolygon(p, 4, color, 0.f, { 0, 0, 0, 0 });
}

// A Doric column, its base at the origin: a stepped base, a fluted shaft (moonlight along its
// right edge) and a capital. `broken`: snapped off two thirds up, no capital.
CCDrawNode* createColumn(float width, float height, float alpha, bool broken = false) {
    auto draw = CCDrawNode::create();
    float w = width / 2;
    float baseH = width * .3f, capH = width * .34f;
    auto stone = pm(STONE, alpha);
    fillRect(draw, -w * 1.3f, 0.f, w * 1.3f, baseH * .5f, stone);
    fillRect(draw, -w * 1.15f, baseH * .5f, w * 1.15f, baseH, stone);
    float top = broken ? height * .66f : height - capH;
    fillRect(draw, -w, baseH, w, top, stone);
    for (int k = 1; k < 4; k++) {
        float x = -w + k * width / 4;
        fillRect(draw, x - .6f, baseH, x + .6f, top, pm(STONE_DARK, alpha));
    }
    fillRect(draw, w * .62f, baseH, w, top, pm(MOONLIT, .14f * alpha));
    if (broken) {
        CCPoint jag[] = { { -w, top }, { w, top }, { -w * .3f, top + width * .55f } };
        draw->drawPolygon(jag, 3, stone, 0.f, { 0, 0, 0, 0 });
    }
    else {
        fillRect(draw, -w * 1.1f, top, w * 1.1f, top + capH * .4f, stone);
        fillRect(draw, -w * 1.35f, top + capH * .4f, w * 1.35f, height, stone);
        fillRect(draw, -w * 1.35f, height - 1.2f, w * 1.35f, height, pm(MOONLIT, .18f * alpha));
    }
    return draw;
}

// A temple front, its bottom center at the origin: steps, a dark doorway between six columns,
// the beam and the pediment, moonlight on the top edges.
CCNode* createTemple(float width, float height) {
    auto node = CCNode::create();
    auto draw = CCDrawNode::create();
    float w = width / 2;
    float stepH = height * .04f;
    for (int s = 0; s < 3; s++) {
        float inset = s * width * .025f;
        fillRect(draw, -w + inset, s * stepH, w - inset, (s + 1) * stepH, pm(STONE, 1.f));
        fillRect(draw, -w + inset, (s + 1) * stepH - .8f, w - inset, (s + 1) * stepH, pm(MOONLIT, .15f));
    }
    float floor = 3 * stepH;
    float colH = height * .56f;
    float inner = w * .86f;
    fillRect(draw, -inner, floor, inner, floor + colH, pm(STONE_DARK, 1.f)); // the dark inside
    node->addChild(draw);

    int columns = 6;
    float colW = width * .075f;
    for (int i = 0; i < columns; i++) {
        float x = -inner + colW / 2 + i * (2 * inner - colW) / (columns - 1);
        auto column = createColumn(colW, colH, 1.f);
        column->setPosition({ x, floor });
        node->addChild(column);
    }

    auto roof = CCDrawNode::create();
    float beamY = floor + colH;
    float beamH = height * .1f;
    fillRect(roof, -w * .95f, beamY, w * .95f, beamY + beamH, pm(STONE, 1.f));
    fillRect(roof, -w * .95f, beamY + beamH * .45f, w * .95f, beamY + beamH * .5f, pm(STONE_DARK, 1.f));
    float peakY = height;
    CCPoint gable[] = { { -w, beamY + beamH }, { w, beamY + beamH }, { 0.f, peakY } };
    roof->drawPolygon(gable, 3, pm(STONE, 1.f), 0.f, { 0, 0, 0, 0 });
    CCPoint tympanum[] = { { -w * .78f, beamY + beamH + 2.f }, { w * .78f, beamY + beamH + 2.f }, { 0.f, peakY - (peakY - beamY - beamH) * .25f } };
    roof->drawPolygon(tympanum, 3, pm(STONE_DARK, 1.f), 0.f, { 0, 0, 0, 0 });
    // Moonlight along the top of the roof.
    drawSolid(roof, { { -w, beamY + beamH }, { 0.f, peakY }, { w, beamY + beamH } }, 1.f, pm(MOONLIT, .22f));
    node->addChild(roof);
    return node;
}

// A brazier: a bowl on a thin stand with a pale, cold fire and a faint glow. Origin at its foot.
CCNode* createBrazier(float height) {
    auto node = CCNode::create();
    auto draw = CCDrawNode::create();
    float bowlW = height * .55f;
    fillRect(draw, -height * .05f, 0.f, height * .05f, height * .7f, pm(STONE, 1.f));
    fillRect(draw, -height * .2f, 0.f, height * .2f, height * .06f, pm(STONE, 1.f));
    CCPoint bowl[] = { { -bowlW / 2, height }, { bowlW / 2, height }, { bowlW * .28f, height * .7f }, { -bowlW * .28f, height * .7f } };
    draw->drawPolygon(bowl, 4, pm(STONE, 1.f), 0.f, { 0, 0, 0, 0 });
    fillRect(draw, -bowlW / 2, height - 1.f, bowlW / 2, height, pm(MOONLIT, .25f));
    auto glow = createSoftGlow(height * 1.1f, GHOST_FIRE, 70);
    glow->setPosition({ 0.f, height * 1.2f });
    glow->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineInOut::create(CCScaleTo::create(.9f + rnd() * .4f, 1.12f)),
        CCEaseSineInOut::create(CCScaleTo::create(.9f + rnd() * .4f, 1.f)),
        nullptr
    )));
    node->addChild(glow);
    node->addChild(draw);
    auto flame = createFlame(height * 1.1f, GHOST_FIRE, GHOST_CORE); // the same shape every time
    flame->setPosition({ 0.f, height * .92f });
    node->addChild(flame);
    return node;
}

// Low fog drifting sideways across `width`, wrapping around.
void addFog(CCNode* parent, float width, float y, int count, float cloudWidth, GLubyte opacity) {
    for (int i = 0; i < count; i++) {
        auto cloud = createCloud(cloudWidth * (.8f + rnd() * .5f), opacity);
        cloud->setColor({ 70, 70, 80 });
        float cy = y + (rnd() - .5f) * cloudWidth * .15f;
        float x = rnd() * width;
        float speed = 4.f + rnd() * 4.f;
        float margin = cloudWidth;
        cloud->setPosition({ x, cy });
        cloud->runAction(CCRepeatForever::create(CCSequence::create(
            CCMoveTo::create((width + margin - x) / speed, { width + margin, cy }),
            CCPlace::create({ -margin, cy }),
            CCMoveTo::create((x + margin) / speed, { x, cy }),
            nullptr
        )));
        parent->addChild(cloud);
    }
}

// The emblem: a band of Greek key (meander) between two smooth rings, turning slowly.
CCNode* createMeanderRing(float inner, float outer, ccColor3B color, float alpha) {
    auto node = CCNode::create();
    node->addChild(createArcRing(inner - 1.5f, c4(color, alpha)));
    node->addChild(createArcRing(outer + 1.5f, c4(color, alpha)));

    auto draw = CCDrawNode::create();
    float band = outer - inner;
    int units = std::max(8, static_cast<int>(std::round(2.f * PI * (inner + band / 2) / (band * 1.15f))));
    // One unit, (along the ring, out from the inner ring): a hook rising from the inner ring and
    // curling back inside itself. Straight runs along the ring are split so they follow the curve.
    std::vector<CCPoint> hook = { { 0.f, 0.f }, { 0.f, .88f }, { .78f, .88f }, { .78f, .3f }, { .34f, .3f }, { .34f, .6f }, { .56f, .6f } };
    for (int k = 0; k < units; k++) {
        Line line;
        for (size_t i = 0; i + 1 < hook.size(); i++) {
            for (int s = 0; s < 4; s++) {
                auto p = hook[i] + (hook[i + 1] - hook[i]) * (s / 4.f);
                float a = (k + p.x) * 2.f * PI / units;
                float r = inner + p.y * band;
                line.push_back({ std::cos(a) * r, std::sin(a) * r });
            }
        }
        auto last = hook.back();
        float a = (k + last.x) * 2.f * PI / units;
        line.push_back(CCPoint { std::cos(a), std::sin(a) } * (inner + last.y * band));
        drawSolid(draw, line, 1.1f, pm(color, alpha * .85f));
    }
    node->addChild(draw);
    node->runAction(CCRepeatForever::create(CCRotateBy::create(70.f, -360.f)));
    return node;
}

// A few stone steps across the bottom, each a little narrower (the temple's stair).
CCDrawNode* createStair(float width, float stepH, int steps) {
    auto draw = CCDrawNode::create();
    for (int s = 0; s < steps; s++) {
        float inset = s * width * .06f;
        fillRect(draw, inset, s * stepH, width - inset, (s + 1) * stepH, pm(STONE, 1.f));
        fillRect(draw, inset, (s + 1) * stepH - .8f, width - inset, (s + 1) * stepH, pm(MOONLIT, .18f));
    }
    return draw;
}

class TempleStyle : public Style {
public:
    void addMapDecor(CCNode* node, Theme const& theme, CCPoint goal) const override {
        // Night at the temple: dark above and below, the temple on the hill behind the goal with
        // a cold light behind it and a brazier on each side, a tall column framing each edge of the
        // screen, fog along the bottom.
        auto win = CCDirector::get()->getWinSize();
        addVignette(node, win, 210, 170);
        if (goal.y > 0.f) {
            auto light = createSoftGlow(170.f, MOONLIT, 55);
            light->setPosition({ goal.x, goal.y + 20.f });
            node->addChild(light);
            auto temple = createTemple(210.f, 88.f); // its roof stays under the header
            temple->setPosition({ goal.x, goal.y - 42.f });
            node->addChild(temple);
            for (float side : { -1.f, 1.f }) {
                auto brazier = createBrazier(26.f);
                brazier->setPosition({ goal.x + side * 185.f, goal.y - 42.f }); // clear of the upper row
                node->addChild(brazier);
            }
        }
        for (float x : { 18.f, win.width - 18.f }) {
            auto column = createColumn(24.f, win.height + 4.f, 1.f);
            column->setPosition({ x, -2.f });
            node->addChild(column);
        }
        addFog(node, win.width, 22.f, 5, 150.f, 80);
    }

    // The road is lit where you've walked (white) and dark stone ahead.
    void drawPath(CCDrawNode* draw, Line const& line, bool traveled, Theme const& theme) const override {
        if (traveled) drawDots(draw, line, 11.f, 8.f, { 236, 238, 248 }, 255, 2.4f);
        else drawDots(draw, line, 11.f, 7.f, { 96, 96, 110 }, 255);
    }

    ccColor3B pathColor(Theme const&) const override { return { 236, 238, 248 }; }

    void addCardDecor(CCNode* card, Theme const& theme, CCSize size) const override {
        // Dark stone: nearly black, a column on each side, the stair at the bottom with a pale
        // brazier on each side of it, a cold light behind the goal (centered 44 up the banner)
        // and the Greek key turning around it, fog and ash.
        auto dark = CCLayerColor::create({ 0, 0, 0, 150 }, size.width, size.height);
        card->addChild(dark);
        addVignette(card, size, 230, 90);
        CCPoint face { size.width / 2, 44.f };
        auto light = createSoftGlow(54.f, MOONLIT, 90);
        light->setPosition(face);
        card->addChild(light);
        auto meander = createMeanderRing(30.f, 37.f, { 200, 202, 215 }, .55f);
        meander->setPosition(face);
        card->addChild(meander);

        card->addChild(createStair(size.width, 3.5f, 3));
        for (float x : { 9.f, size.width - 9.f }) {
            auto column = createColumn(11.f, size.height + 2.f, 1.f);
            column->setPosition({ x, 0.f });
            card->addChild(column);
        }
        for (float x : { 28.f, size.width - 28.f }) {
            auto brazier = createBrazier(13.f);
            brazier->setPosition({ x, 10.5f });
            card->addChild(brazier);
        }
        addFog(card, size.width, 8.f, 2, 70.f, 70);

        for (int i = 0; i < 12; i++) {
            auto flake = createDisc(.5f + rnd() * .6f, lerpColor(MOONLIT, { 255, 255, 255 }, rnd() * .4f), static_cast<GLubyte>(80 + rnd() * 110));
            float x = rnd() * size.width;
            float dur = 4.f + rnd() * 3.f;
            runLoopAfter(flake, rnd() * dur, CCSequence::create(
                CCPlace::create({ x, size.height + 2.f }),
                CCMoveBy::create(dur, { 10.f + rnd() * 8.f, -size.height - 4.f }),
                nullptr
            ));
            card->addChild(flake);
        }
    }

    void addScreenDecor(CCNode* node, Theme const& theme, CCPoint goal) const override {
        // The columns framing the level panel, fog low, dark above. On the finale, the Greek key
        // turns around the goal in a cold light, a brazier burning on each side.
        auto win = CCDirector::get()->getWinSize();
        addVignette(node, win, 200, 150);
        for (float x : { 20.f, win.width - 20.f }) {
            auto column = createColumn(24.f, win.height + 4.f, 1.f);
            column->setPosition({ x, -2.f });
            node->addChild(column);
        }
        if (goal.y > 0.f) {
            auto light = createSoftGlow(110.f, MOONLIT, 80);
            light->setPosition(goal);
            node->addChild(light);
            auto meander = createMeanderRing(58.f, 70.f, { 200, 202, 215 }, .5f);
            meander->setPosition(goal);
            node->addChild(meander);
            for (float side : { -1.f, 1.f }) {
                auto brazier = createBrazier(30.f);
                brazier->setPosition({ goal.x + side * 120.f, goal.y - 70.f });
                node->addChild(brazier);
            }
        }
        addFog(node, win.width, 18.f, 5, 150.f, 70);
    }
};

}

std::unique_ptr<Style> makeTempleStyle() {
    return std::make_unique<TempleStyle>();
}

}
