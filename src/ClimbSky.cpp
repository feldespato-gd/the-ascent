#include "Ui.hpp"
#include "styles/StyleKit.hpp"
#include "MapLayout.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

// The Long Climb's sky (paged campaigns): one gradient rising through every page, and the
// scenery of the climb on top of it.

namespace ascent::ui {

ccColor3B climbSky(Campaign const& c, float t) {
    if (c.pages.empty()) return c.theme.background;
    int n = static_cast<int>(c.pages.size());
    auto colorAt = [&](int i) -> ccColor3B {
        if (i < n) return c.pages[std::max(i, 0)].theme.background;
        return lerpColor(c.pages.back().theme.background, { 255, 236, 190 }, .4f); // past the top: into the light
    };
    t = std::clamp(t, 0.f, static_cast<float>(n));
    int i = std::min(static_cast<int>(t), n);
    return lerpColor(colorAt(i), colorAt(i + 1), t - i);
}

CCNode* createSkyBand(Campaign const& c, float t0, float t1, CCSize size) {
    auto node = CCNode::create();
    node->setContentSize(size);
    // A few gradient slices, so the color follows the sky through its middle stops too.
    constexpr int SLICES = 4;
    for (int s = 0; s < SLICES; s++) {
        float a = t0 + (t1 - t0) * s / SLICES;
        float b = t0 + (t1 - t0) * (s + 1) / SLICES;
        auto lo = climbSky(c, a), hi = climbSky(c, b);
        auto slice = CCLayerGradient::create({ hi.r, hi.g, hi.b, 255 }, { lo.r, lo.g, lo.b, 255 }); // top color first
        slice->setContentSize({ size.width, size.height / SLICES + 1.f });
        slice->setPosition({ 0.f, size.height * s / SLICES });
        node->addChild(slice);
    }
    // Stars: few near the ground, most in the deep night halfway up, fading again into the light
    // at the top. Seeded by the band, so a page looks the same every time.
    float n = static_cast<float>(std::max<size_t>(c.pages.size(), 1));
    unsigned seed = static_cast<unsigned>(t0 * 977.f + 13.f);
    auto rand = [&seed] { seed = seed * 1103515245u + 12345u; return ((seed >> 16) & 0x7fff) / 32767.f; };
    auto night = [](float h) { h = std::clamp(h, 0.f, 1.f); return std::clamp(4.f * h * (1.f - h) * 1.2f, .15f, 1.f); };
    int count = static_cast<int>(25 + 70 * night((t0 + t1) / 2 / n));
    for (int i = 0; i < count; i++) {
        float y = rand();
        float height = (t0 + (t1 - t0) * y) / n;
        auto star = createDisc(.5f + rand() * (.5f + night(height)), { 230, 232, 255 }, 0);
        star->setPosition({ rand() * size.width, y * size.height });
        GLubyte alpha = static_cast<GLubyte>(30 + 160 * night(height) * (.4f + .6f * rand()));
        star->setOpacity(alpha);
        if (rand() < .3f) {
            float d = 1.2f + rand() * 2.f;
            star->runAction(CCRepeatForever::create(CCSequence::create(
                CCFadeTo::create(d, alpha / 3), CCFadeTo::create(d, alpha), nullptr
            )));
        }
        node->addChild(star);
    }
    return node;
}


// The ascent, a scene for each page: the dark ground you start from (rolling hills, a few warm
// lights), the moon and shooting stars, an aurora, then dawn rising behind one sea of clouds
// you climb above, and at the top shafts of light falling on the goal in its heavenly light.
CCNode* createClimbScenery(Campaign const& c, CCSize win) {
    auto sky = CCNode::create();
    sky->setContentSize({ win.width, win.height * c.pages.size() });
    size_t pages = c.pages.size();
    float top = win.height * pages;
    uint32_t seed = 7;
    auto rand = [&seed] { seed = seed * 1664525u + 1013904223u; return (seed >> 8) / 16777216.f; };
    auto loopForever = [](CCNode* node, CCFiniteTimeAction* a, CCFiniteTimeAction* b) {
        node->runAction(CCRepeatForever::create(CCSequence::create(a, b, nullptr)));
    };

    // Page 1: the ground. Two ranges of dark hills along the bottom, warm lights between them.
    {
        auto ridge = [&](float x, float base, float amp, float phase) {
            float t = x / win.width * 6.2832f;
            return base + amp * (.6f * std::sin(t * 1.3f + phase) + .4f * std::sin(t * 3.1f + phase * 2.f));
        };
        auto hills = CCDrawNode::create();
        hills->setBlendFunc({ GL_ONE, GL_ONE_MINUS_SRC_ALPHA });
        struct Range { float base, amp, phase; ccColor4F color; };
        Range const ranges[] = { { 34.f, 13.f, .7f, { .06f, .08f, .17f, 1.f } }, { 17.f, 9.f, 2.4f, { .02f, .03f, .08f, 1.f } } };
        for (auto const& r : ranges) {
            for (float x = -4.f; x < win.width + 4.f; x += 4.f) {
                CCPoint quad[4] = { { x, 0.f }, { x + 4.5f, 0.f }, { x + 4.5f, ridge(x + 4.5f, r.base, r.amp, r.phase) }, { x, ridge(x, r.base, r.amp, r.phase) } };
                hills->drawPolygon(quad, 4, r.color, 0.f, r.color);
            }
        }
        sky->addChild(hills);
        for (int i = 0; i < 9; i++) {
            float x = win.width * (.05f + rand() * .9f);
            float low = ridge(x, 17.f, 9.f, 2.4f) + 3.f, high = ridge(x, 34.f, 13.f, .7f) - 3.f;
            if (high <= low) continue;
            auto light = createDisc(1.f + rand() * .5f, { 255, 200, 120 }, 200);
            light->setPosition({ x, low + rand() * (high - low) });
            loopForever(light, CCFadeTo::create(1.5f + rand() * 2.f, 90), CCFadeTo::create(1.5f + rand() * 2.f, 220));
            sky->addChild(light);
        }
    }

    // Shooting stars on the night pages, now and then.
    auto shootingStar = [&](CCPoint from, float delay, float period) {
        auto star = CCNode::create();
        auto streak = kit::createSoftGlow(34.f, { 235, 240, 255 }, 220);
        streak->setScaleY(.07f);
        streak->setPositionX(17.f); // the bright head leads, the tail trails behind
        star->addChild(streak);
        CCPoint move { -170.f, -80.f };
        star->setRotation(-std::atan2(move.y, move.x) * 180.f / 3.14159f);
        star->setScale(0.f);
        sky->addChild(star);
        kit::runLoopAfter(star, delay, CCSequence::create(
            CCPlace::create(from),
            CCSpawn::create(CCMoveBy::create(1.1f, move), CCSequence::create(
                CCScaleTo::create(.25f, 1.f), CCDelayTime::create(.45f), CCScaleTo::create(.4f, 0.f), nullptr), nullptr),
            CCDelayTime::create(period), nullptr));
    };

    // Page 2: the moon, a crescent cut by the sky behind it.
    if (pages > 2) {
        float base = win.height;
        CCPoint at { win.width * .12f, base + win.height * .7f };
        auto halo = kit::createSoftGlow(70.f, { 170, 185, 255 }, 70);
        halo->setPosition(at);
        sky->addChild(halo);
        auto moon = createDisc(16.f, { 235, 238, 255 });
        moon->setPosition(at);
        sky->addChild(moon);
        auto shade = createDisc(15.f, climbSky(c, 1.7f));
        shade->setPosition(at + CCPoint { 7.f, 4.f });
        sky->addChild(shade);
        shootingStar({ win.width * .85f, base + win.height * .9f }, 2.f, 9.f);
        shootingStar({ win.width * .55f, base + win.height * .55f }, 7.f, 12.f);
    }

    // Page 3: an aurora, soft curtains of light swaying across the sky.
    if (pages > 3) {
        float base = win.height * 2;
        for (int i = 0; i < 11; i++) {
            float x = win.width * (-.05f + i * .11f);
            ccColor3B color = i % 3 == 1 ? ccColor3B { 170, 120, 255 } : ccColor3B { 90, 240, 200 };
            auto curtain = kit::createSoftGlow(60.f, color, static_cast<GLubyte>(26 + rand() * 16));
            curtain->setScaleX(.5f);
            curtain->setScaleY(1.5f);
            curtain->setPosition({ x, base + win.height * (.6f + .07f * std::sin(i * .9f)) });
            loopForever(curtain, CCEaseSineInOut::create(CCScaleTo::create(3.f + rand() * 3.f, .65f, 1.9f)),
                CCEaseSineInOut::create(CCScaleTo::create(3.f + rand() * 3.f, .45f, 1.3f)));
            sky->addChild(curtain);
        }
        shootingStar({ win.width * .3f, base + win.height * .95f }, 4.f, 14.f);
    }

    // The page under the top: dawn rising behind the clouds, then one sea of clouds at its top
    // edge. Above it is only light.
    if (pages > 1) {
        float seam = win.height * (pages - 1);
        auto dawn = kit::createSoftGlow(win.width * .6f, { 255, 170, 140 }, 80);
        dawn->setScaleY(.55f);
        dawn->setPosition({ win.width / 2, seam });
        sky->addChild(dawn);
        auto warm = c.pages.back().theme.background;
        struct Row { int count; float y, spread, width; GLubyte alpha; float white; };
        Row const rows[] = { { 10, 22.f, 14.f, 170.f, 150, .55f }, { 9, -6.f, 16.f, 200.f, 200, .7f }, { 8, -32.f, 12.f, 220.f, 230, .8f } };
        for (auto const& row : rows) {
            for (int i = 0; i < row.count; i++) {
                auto cloud = kit::createCloud(row.width + rand() * 70.f, row.alpha);
                cloud->setColor(lerpColor(warm, { 255, 246, 230 }, row.white));
                cloud->setPosition({ win.width * (-.06f + i * 1.12f / (row.count - 1)) + (rand() - .5f) * 24.f, seam + row.y + rand() * row.spread });
                cloud->setFlipX(rand() < .5f);
                float drift = 10.f + rand() * 14.f;
                loopForever(cloud, CCEaseSineInOut::create(CCMoveBy::create(8.f + rand() * 6.f, { drift, 0.f })),
                    CCEaseSineInOut::create(CCMoveBy::create(8.f + rand() * 6.f, { -drift, 0.f })));
                sky->addChild(cloud);
            }
        }
    }

    // Light from above, through the top two pages.
    for (int i = 0; i < 5; i++) {
        float x = win.width * (.18f + i * .16f) + (rand() - .5f) * 30.f;
        auto beam = kit::createLightBeam(win.height * (1.5f + rand() * .6f), 26.f + rand() * 22.f, { 255, 232, 180 }, static_cast<GLubyte>(22 + rand() * 18));
        auto fan = CCNode::create(); // fanning out from above the middle (the beam itself sways)
        fan->setPosition({ x, top + 10.f });
        fan->setRotation(-(x - win.width / 2) / win.width * 30.f);
        fan->addChild(beam);
        sky->addChild(fan);
    }

    // The goal, in the light.
    auto layout = layoutPagedMap(c, win);
    if (!layout.nodes.empty()) {
        auto light = kit::createDivineLight(130.f, { 255, 205, 110 });
        light->setPosition(layout.nodes.back());
        sky->addChild(light);
    }
    return sky;
}

}
