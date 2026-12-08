#include "StyleKit.hpp"

#include <cmath>
#include <random>

using namespace geode::prelude;

namespace ascent::ui {

namespace kit {

float rnd() {
    static std::mt19937 rng { std::random_device {}() };
    static std::uniform_real_distribution<float> dist(0.f, 1.f);
    return dist(rng);
}

ccColor4F c4(ccColor3B c, float a) {
    return { c.r / 255.f, c.g / 255.f, c.b / 255.f, a };
}

Line resample(Line const& line, float step) {
    Line out;
    if (line.empty()) return out;
    out.push_back(line.front());
    float carry = 0.f;
    for (size_t i = 0; i + 1 < line.size(); i++) {
        auto a = line[i];
        auto b = line[i + 1];
        float len = ccpDistance(a, b);
        float d = step - carry;
        while (d <= len) {
            out.push_back(ccpLerp(a, b, d / len));
            d += step;
        }
        carry = len - (d - step);
    }
    return out;
}

void drawSolid(CCDrawNode* draw, Line const& line, float width, ccColor4F color) {
    for (size_t s = 0; s + 1 < line.size(); s++) draw->drawSegment(line[s], line[s + 1], width, color);
}

void drawDots(CCNode* parent, Line const& line, float step, float size, ccColor3B color, GLubyte opacity, float wave) {
    auto pts = resample(line, step);
    for (size_t i = 0; i < pts.size(); i++) {
        auto dot = CCSprite::createWithSpriteFrameName("uiDot_001.png");
        if (!dot) return;
        float scale = size / dot->getContentWidth();
        dot->setScale(scale);
        dot->setColor(color);
        dot->setOpacity(opacity);
        dot->setPosition(pts[i]);
        parent->addChild(dot);
        if (wave > 0.f) {
            // Each dot starts its pulse a little after the previous one: a wave running along.
            float delay = std::fmod(i * .09f, wave);
            dot->runAction(CCSequence::create(
                CCDelayTime::create(delay),
                CallFuncExt::create([dot, scale, wave] {
                    dot->runAction(CCRepeatForever::create(CCSequence::create(
                        CCEaseSineOut::create(CCScaleTo::create(.25f, scale * 1.35f)),
                        CCEaseSineIn::create(CCScaleTo::create(.35f, scale)),
                        CCDelayTime::create(std::max(wave - .6f, 0.f)),
                        nullptr
                    )));
                }),
                nullptr
            ));
        }
    }
}

Line bezier(CCPoint a, CCPoint ctrl, CCPoint b, int steps) {
    Line pts;
    for (int i = 0; i <= steps; i++) {
        float t = static_cast<float>(i) / steps;
        float u = 1.f - t;
        pts.push_back({ u * u * a.x + 2 * u * t * ctrl.x + t * t * b.x, u * u * a.y + 2 * u * t * ctrl.y + t * t * b.y });
    }
    return pts;
}

void drawRing(CCDrawNode* draw, CCPoint center, float radius, int segments, float width, ccColor4F color, bool dashed) {
    for (int s = 0; s < segments; s += dashed ? 2 : 1) {
        float a0 = 2 * PI * s / segments;
        float a1 = 2 * PI * (s + 1) / segments;
        draw->drawSegment(
            { center.x + std::cos(a0) * radius, center.y + std::sin(a0) * radius },
            { center.x + std::cos(a1) * radius, center.y + std::sin(a1) * radius },
            width, color
        );
    }
}

CCNode* createArcRing(float radius, ccColor4F color, int arcs) {
    // GD's thin quarter-circle sprite (its circle's center is the bottom-right corner): smooth,
    // unlike CCDrawNode lines. 4 arcs close the ring, 3 leave even gaps. Fading the ring fades its arcs.
    auto node = CCNodeRGBA::create();
    node->setCascadeOpacityEnabled(true);
    node->setCascadeColorEnabled(true);
    for (int i = 0; i < arcs; i++) {
        auto arc = CCSprite::createWithSpriteFrameName("d_scaleFadeRing_01_001.png");
        arc->setAnchorPoint({ 1.f, 0.f });
        arc->setScale(radius / std::max(arc->getContentWidth(), 1.f));
        arc->setRotation(i * 360.f / arcs);
        arc->setColor({ GLubyte(color.r * 255), GLubyte(color.g * 255), GLubyte(color.b * 255) });
        arc->setOpacity(GLubyte(color.a * 255));
        node->addChild(arc);
    }
    return node;
}

CCNode* createDashRing(float radius, ccColor4F color) {
    auto node = CCNode::create();
    auto ring = createArcRing(radius, color, 3);
    ring->runAction(CCRepeatForever::create(CCRotateBy::create(6.f, 360.f)));
    node->addChild(ring);
    return node;
}

CCNode* createSoftGlow(float radius, ccColor3B color, GLubyte opacity) {
    // The gradient is brightest in its bottom-right corner: four of them around that corner.
    auto node = CCNode::create();
    for (int i = 0; i < 4; i++) {
        auto quarter = CCSprite::createWithSpriteFrameName("d_gradient_02_001.png");
        quarter->setAnchorPoint({ 1.f, 0.f });
        quarter->setScale(radius / std::max(quarter->getContentWidth(), 1.f));
        quarter->setRotation(i * 90.f);
        quarter->setColor(color);
        quarter->setOpacity(opacity);
        quarter->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
        node->addChild(quarter);
    }
    return node;
}

namespace {

// Flips through its child frames, one visible at a time.
class FlameNode : public CCNode {
public:
    static FlameNode* create(float frameTime, float start) {
        auto node = new FlameNode();
        node->init();
        node->autorelease();
        node->m_frameTime = frameTime;
        node->m_time = start * frameTime;
        node->scheduleUpdate();
        return node;
    }

    void addFrame(CCNode* frame) {
        frame->setVisible(m_frames.empty());
        m_frames.push_back(frame);
        addChild(frame);
    }

    void update(float dt) override {
        if (m_frames.empty()) return;
        m_time += dt;
        size_t shown = static_cast<size_t>(m_time / m_frameTime) % m_frames.size();
        if (shown == m_shown) return;
        m_frames[m_shown]->setVisible(false);
        m_frames[shown]->setVisible(true);
        m_shown = shown;
    }

private:
    float m_frameTime = .07f;
    float m_time = 0.f;
    size_t m_shown = 0;
    std::vector<CCNode*> m_frames;
};

}

CCNode* createFlame(float height, ccColor3B body, ccColor3B core, int variant) {
    auto cache = CCSpriteFrameCache::sharedSpriteFrameCache();
    auto name = [variant](int frame) { return fmt::format("Fire_{:02}_2_looped_{:03}.png", variant, frame); };
    // Geode's spriteFrameByName never returns null: a missing name gets a magenta placeholder
    // (missing fire frames 10-12 would flash as pink blocks). Look names up in the cache's own map.
    auto known = [cache](std::string const& frame) { return cache->m_pSpriteFrames->objectForKey(frame) != nullptr; };
    if (!known(name(1))) cache->addSpriteFramesWithFile("FireSheet_01.plist");

    auto frames = CCArray::create();
    for (int i = 1; i <= 30 && known(name(i)); i++) {
        frames->addObject(cache->spriteFrameByName(name(i).c_str()));
    }
    int count = static_cast<int>(frames->count());
    auto node = FlameNode::create(.06f + rnd() * .03f, rnd() * count);
    if (count == 0) return node;

    // One sprite per frame, shown one at a time (CCAnimate draws GD's fire frames as huge
    // pixelated blocks). Each frame is the solid flame shape in the body color plus a smaller
    // additive copy inside it as the hot core; both share the base point, so they stay aligned.
    for (int i = 0; i < count; i++) {
        auto frame = CCNode::create();
        for (bool inner : { false, true }) {
            auto sprite = CCSprite::createWithSpriteFrame(static_cast<CCSpriteFrame*>(frames->objectAtIndex(i)));
            sprite->setAnchorPoint({ .5f, 0.f });
            sprite->setScale(height * (inner ? .55f : 1.f) / std::max(sprite->getContentHeight(), 1.f));
            sprite->setColor(inner ? core : body);
            sprite->setOpacity(inner ? 220 : 235);
            if (inner) sprite->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
            frame->addChild(sprite);
        }
        node->addFrame(frame);
    }
    return node;
}

CCSprite* createCloud(float width, GLubyte opacity) {
    auto cloud = CCSprite::createWithSpriteFrameName(fmt::format("d_cloud_{:02}_001.png", 2 + static_cast<int>(rnd() * 4)).c_str());
    cloud->setScale(width / std::max(cloud->getContentWidth(), 1.f));
    cloud->setOpacity(opacity);
    return cloud;
}

CCLayerGradient* createVerticalGradient(CCSize size, ccColor4B bottom, ccColor4B top) {
    auto gradient = CCLayerGradient::create(top, bottom);
    gradient->setContentSize(size);
    return gradient;
}

void addVignette(CCNode* parent, CCSize size, GLubyte top, GLubyte bottom) {
    auto upper = createVerticalGradient({ size.width, size.height * .5f }, { 0, 0, 0, 0 }, { 0, 0, 0, top });
    upper->setPosition({ 0.f, size.height * .5f });
    parent->addChild(upper);
    parent->addChild(createVerticalGradient({ size.width, size.height * .4f }, { 0, 0, 0, bottom }, { 0, 0, 0, 0 }));
}

void runLoopAfter(CCNode* node, float delay, CCActionInterval* loop) {
    auto forever = CCRepeatForever::create(loop);
    if (delay <= 0.f) {
        node->runAction(forever);
        return;
    }
    Ref<CCAction> keep = forever; // held until the delay ends
    node->runAction(CCSequence::create(
        CCDelayTime::create(delay),
        CallFuncExt::create([node, keep] { node->runAction(keep); }),
        nullptr
    ));
}

// The line texture: 4 x 32 pixels, white, its alpha a soft bump across the height (solid in
// the middle half, fading to nothing at the edges), the same all along. Made once and kept.
// The premultiplied copy (color fading with the alpha) is for drawMax canvases.
static CCTexture2D* lineTexture(bool premultiplied = false) {
    static CCTexture2D* textures[2] = { nullptr, nullptr };
    auto& texture = textures[premultiplied ? 1 : 0];
    if (texture) return texture;
    constexpr int W = 4, H = 32;
    std::vector<unsigned char> pixels(W * H * 4);
    for (int y = 0; y < H; y++) {
        float d = std::abs((y + .5f) / H * 2.f - 1.f); // 0 at the middle, 1 at the edges
        float a = d < .5f ? 1.f : std::max(0.f, 1.f - (d - .5f) / .5f);
        a = a * a * (3.f - 2.f * a); // smoothstep
        for (int x = 0; x < W; x++) {
            auto p = &pixels[(y * W + x) * 4];
            p[3] = static_cast<unsigned char>(a * 255.f);
            p[0] = p[1] = p[2] = premultiplied ? p[3] : 255;
        }
    }
    texture = new CCTexture2D();
    texture->initWithData(pixels.data(), kCCTexture2DPixelFormat_RGBA8888, W, H, CCSize { float(W), float(H) });
    texture->setAntiAliasTexParameters();
    return texture; // kept for the whole session
}

CCSprite* createLinePiece(ccColor3B color, GLubyte opacity) {
    auto piece = CCSprite::createWithTexture(lineTexture());
    piece->setColor(color);
    piece->setOpacity(opacity);
    return piece;
}

CCSprite* createGlowLinePiece(ccColor3B color, GLubyte opacity) {
    auto piece = CCSprite::createWithTexture(lineTexture(true));
    float k = opacity / 255.f;
    piece->setColor({ GLubyte(color.r * k), GLubyte(color.g * k), GLubyte(color.b * k) });
    piece->setBlendFunc({ GL_ONE, GL_ONE }); // keeps blending on; GL_MAX ignores the factors
    return piece;
}

void drawMax(CCRenderTexture* canvas, CCNode* content) {
    canvas->beginWithClear(0.f, 0.f, 0.f, 0.f);
    glBlendEquation(GL_MAX);
    content->visit();
    glBlendEquation(GL_FUNC_ADD);
    canvas->end();
}

CCRenderTexture* createMaxCanvas(CCSize size) {
    auto canvas = CCRenderTexture::create(
        static_cast<int>(std::ceil(size.width)), static_cast<int>(std::ceil(size.height)), kCCTexture2DPixelFormat_RGBA8888
    );
    if (!canvas) return nullptr;
    canvas->getSprite()->setBlendFunc({ GL_ONE, GL_ONE }); // premultiplied light, added on top
    return canvas;
}

void placeLinePiece(CCSprite* piece, CCPoint a, CCPoint b, float thickness) {
    auto d = b - a;
    auto size = piece->getContentSize();
    // The visible width is about the solid middle plus half the fade: .75 of the texture height.
    piece->setScaleX((d.getLength() + .3f) / std::max(size.width, 1.f));
    piece->setScaleY(thickness / (.75f * std::max(size.height, 1.f)));
    piece->setRotation(-std::atan2(d.y, d.x) * 180.f / PI);
    piece->setPosition((a + b) * .5f);
}

// A thin ring of constant width, baked once at 2x: a chain of line pieces around the circle.
// GD's arc sprite scaled up to a big radius would get thick and pixelated.
static CCNode* createThinRing(float radius, ccColor3B color, float thickness) {
    CCSize canvas { radius * 2.f + thickness * 4.f, radius * 2.f + thickness * 4.f };
    auto root = CCNode::create();
    root->setContentSize(canvas);
    CCPoint center = canvas / 2;
    int count = std::max(24, static_cast<int>(2.f * PI * radius / 4.f));
    for (int i = 0; i < count; i++) {
        float a0 = 2.f * PI * i / count, a1 = 2.f * PI * (i + 1) / count;
        CCPoint p0 = center + CCPoint { std::cos(a0), std::sin(a0) } * radius;
        CCPoint p1 = center + CCPoint { std::cos(a1), std::sin(a1) } * radius;
        auto piece = createLinePiece(color, 255);
        placeLinePiece(piece, p0, p1, thickness);
        root->addChild(piece);
    }
    auto sprite = bakeSmooth(root, canvas);
    if (!sprite) return createArcRing(radius, c4(color, 1.f));
    sprite->setOpacityModifyRGB(true); // premultiplied: fading must dim the color too
    auto node = CCNodeRGBA::create();
    node->setCascadeOpacityEnabled(true);
    node->addChild(sprite);
    return node;
}

CCNode* createShockwave(float radius, ccColor3B color, float period, float delay) {
    auto ring = static_cast<CCNodeRGBA*>(createThinRing(radius, color, 1.6f));
    ring->setScale(.3f);
    ring->setOpacity(0);
    runLoopAfter(ring, delay, CCSequence::create(
        CCPlace::create({ 0.f, 0.f }),
        CCScaleTo::create(0.f, .3f),
        CCFadeTo::create(0.f, 200),
        CCSpawn::create(CCEaseSineOut::create(CCScaleTo::create(period * .7f, 1.f)), CCFadeOut::create(period * .7f), nullptr),
        CCDelayTime::create(period * .3f),
        nullptr
    ));
    return ring;
}

}

using namespace kit;

// ---- Defaults shared by every style

void Style::drawPath(CCDrawNode* draw, Line const& line, bool traveled, Theme const& theme) const {
    // Gauntlet-style road of GD's path dots: traveled = bigger dots in the path color with a wave
    // running along them, ahead = near-white dots.
    if (traveled) drawDots(draw, line, 11.f, 8.f, pathColor(theme), 255, 2.4f);
    else drawDots(draw, line, 11.f, 7.f, { 250, 235, 225 }, 255);
}

ccColor3B Style::pathColor(Theme const& theme) const {
    return lerpColor(theme.primary, { 255, 255, 255 }, .15f);
}

CCSprite* Style::createNodeBase(CCNode* top, NodeState state, Theme const& theme) const {
    auto base = CircleButtonSprite::create(top, CircleBaseColor::Gray, CircleBaseSize::Medium);
    // Tint the circle only: the face on it keeps its real difficulty color.
    base->setCascadeColorEnabled(false);
    switch (state) {
        case NodeState::Cleared: base->setColor(lerpColor(theme.accent, { 255, 255, 255 }, .2f)); break;
        case NodeState::Open: base->setColor(lerpColor(theme.primary, { 255, 255, 255 }, .25f)); break;
        case NodeState::Locked: base->setColor(lerpColor(theme.panel, { 90, 90, 90 }, .6f)); break;
    }
    return base;
}

CCNode* Style::createCurrentMarker(Theme const& theme) const {
    // Kept tight around the node (radius ~21 at map scale) so it never reaches the neighbours.
    return createDashRing(24.f, c4(theme.accent, .8f));
}

// ---- "default": plain lines and GD's own colored circle bases

namespace {

class DefaultStyle : public Style {
public:
    CCSprite* createNodeBase(CCNode* top, NodeState state, Theme const&) const override {
        auto color = state == NodeState::Cleared ? CircleBaseColor::Green
                   : state == NodeState::Open    ? CircleBaseColor::DarkPurple
                                                 : CircleBaseColor::Gray;
        return CircleButtonSprite::create(top, color, CircleBaseSize::Medium);
    }
};

}

std::unique_ptr<Style> makeDefaultStyle() {
    return std::make_unique<DefaultStyle>();
}

}

namespace ascent::ui::kit {

CCNode* createDivineLight(float radius, ccColor3B color) {
    auto node = CCNode::create();
    // Warm glow, breathing.
    auto glow = createSoftGlow(radius * .9f, color, 150);
    glow->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineInOut::create(CCScaleTo::create(3.f, 1.12f)),
        CCEaseSineInOut::create(CCScaleTo::create(3.f, 1.f)), nullptr)));
    node->addChild(glow);
    node->addChild(createSoftGlow(radius * .38f, { 255, 250, 235 }, 140));
    // Rays: one set turning slowly, a fainter, wider one turning the other way.
    auto cache = CCSpriteFrameCache::get();
    if (cache->m_pSpriteFrames->objectForKey("shineBurst_001.png")) {
        for (int i = 0; i < 2; i++) {
            auto rays = CCSprite::createWithSpriteFrameName("shineBurst_001.png");
            rays->setScale(radius * (i ? 2.3f : 1.8f) / std::max(rays->getContentWidth(), 1.f));
            rays->setColor(i ? color : ccColor3B { 255, 245, 215 });
            rays->setOpacity(i ? 70 : 110);
            rays->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
            rays->runAction(CCRepeatForever::create(CCRotateBy::create(i ? 90.f : 60.f, i ? -360.f : 360.f)));
            node->addChild(rays);
        }
    }
    // Halo ring.
    auto halo = createArcRing(radius * .42f, { color.r / 255.f, color.g / 255.f, color.b / 255.f, .55f }, 4);
    halo->runAction(CCRepeatForever::create(CCRotateBy::create(30.f, 360.f)));
    node->addChild(halo);
    return node;
}

CCNode* createLightBeam(float length, float width, ccColor3B color, GLubyte opacity) {
    // A soft glow squeezed into a long thin shaft; its upper half sits above the origin, off the top.
    auto beam = CCNode::create();
    auto glow = createSoftGlow(length, color, opacity);
    glow->setScaleX(width / length);
    beam->addChild(glow);
    float sway = 2.f + rnd() * 2.f;
    beam->setRotation(-sway);
    beam->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineInOut::create(CCRotateTo::create(9.f + rnd() * 5.f, sway)),
        CCEaseSineInOut::create(CCRotateTo::create(9.f + rnd() * 5.f, -sway)), nullptr)));
    return beam;
}

}
