#include "StyleKit.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;
using namespace ascent::ui::kit;

// Sonic (Breakpoint, the road to Supersonic): smooth sound waves and an equalizer along the
// bottom. Card: sound waves running through the goal and a
// small equalizer.
namespace ascent::ui {

namespace {

// An equalizer along the bottom: smooth bars bouncing to the beat, taller toward the middle.
CCNode* createEqualizer(Theme const& theme, float from, float to, float maxHeight) {
    auto node = CCNode::create();
    float width = 5.f;
    float mid = (from + to) / 2;
    for (float x = from; x <= to; x += width + 4.f) {
        auto bar = createDisc(width / 2.f, lerpColor(theme.primary, theme.accent, rnd() * .35f), 120);
        bar->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
        bar->setAnchorPoint({ .5f, 0.f });
        bar->setPosition({ x, 4.f });
        float s = bar->getScaleX();
        float reach = .35f + .65f * (1.f - std::abs(x - mid) / std::max(mid - from, 1.f));
        auto height = [&] { return s * (4.f + rnd() * maxHeight * reach) / width; };
        auto beats = CCArray::create();
        for (int k = 0; k < 6; k++) {
            beats->addObject(CCEaseSineInOut::create(CCScaleTo::create(.16f + rnd() * .2f, s, height())));
        }
        bar->setScaleY(height());
        bar->runAction(CCRepeatForever::create(CCSequence::create(beats)));
        node->addChild(bar);
    }
    return node;
}

// A sound wave across the screen, like an audio visualizer: a few smooth sine curves layered on
// top of each other, each moving at its own pace, tapering to nothing at the screen edges and
// swelling and calming over time. Each curve is a chain of soft line pieces (smooth edges),
// updated every frame.
class SoundWave : public CCNode {
public:
    struct Curve {
        float amplitude;
        float wavelength;
        float speed; // phase speed, radians per second
        ccColor3B color;
        GLubyte opacity;
        float thickness;
    };

    static SoundWave* create(float width, std::vector<Curve> curves) {
        auto ret = new SoundWave();
        if (ret->initWave(width, std::move(curves))) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool initWave(float width, std::vector<Curve> curves) {
        if (!CCNode::init()) return false;
        m_width = width;
        m_curves = std::move(curves);
        m_time = rnd() * 10.f;
        // Every piece shares the line texture: one batch node draws them in a single call. The
        // batch is drawn each frame into a texture with drawMax (drawn straight to the screen,
        // overlapping joints would add up into bright lines), shown additively.
        m_half = 4.f;
        for (auto const& curve : m_curves) m_half = std::max(m_half, curve.amplitude + curve.thickness + 3.f);
        m_canvas = createMaxCanvas({ width, m_half * 2.f });
        if (!m_canvas) return true; // no render texture: an empty node rather than a null one
        m_canvas->setPosition({ width / 2, 0.f });
        this->addChild(m_canvas);
        for (auto const& curve : m_curves) {
            std::vector<CCSprite*> pieces;
            for (float x = 0.f; x < width; x += STEP) {
                auto piece = createGlowLinePiece(curve.color, curve.opacity);
                if (!m_batch) {
                    m_batch = CCSpriteBatchNode::createWithTexture(piece->getTexture());
                    m_batch->setBlendFunc({ GL_ONE, GL_ONE });
                    m_batch->retain(); // drawn into the canvas, never in the scene
                }
                m_batch->addChild(piece);
                pieces.push_back(piece);
            }
            m_pieces.push_back(std::move(pieces));
        }
        this->update(0.f);
        this->scheduleUpdate();
        return true;
    }

    void update(float dt) override {
        if (!m_canvas) return;
        m_time += dt;
        for (size_t c = 0; c < m_curves.size(); c++) {
            auto const& curve = m_curves[c];
            float swell = .65f + .35f * std::sin(m_time * .7f + c * 1.9f);
            auto y = [&](float x) {
                float taper = std::sin(x / m_width * PI);
                return curve.amplitude * swell * taper * taper * std::sin(x / curve.wavelength * 2.f * PI - m_time * curve.speed);
            };
            auto& pieces = m_pieces[c];
            for (size_t i = 0; i < pieces.size(); i++) {
                CCPoint a { i * STEP, m_half + y(i * STEP) };
                CCPoint b { (i + 1) * STEP, m_half + y((i + 1) * STEP) };
                // An even strip over the segment, barely overlapping its neighbours (stretched
                // discs would overlap and show bright beads at the joints).
                placeLinePiece(pieces[i], a, b, curve.thickness);
            }
        }
        if (m_batch) drawMax(m_canvas, m_batch);
    }

    ~SoundWave() override {
        if (m_batch) m_batch->release();
    }

private:
    static constexpr float STEP = 6.f;
    float m_width = 0.f;
    float m_time = 0.f;
    float m_half = 0.f; // half the canvas height
    CCRenderTexture* m_canvas = nullptr;
    CCSpriteBatchNode* m_batch = nullptr;
    std::vector<Curve> m_curves;
    std::vector<std::vector<CCSprite*>> m_pieces;
};


class SonicStyle : public Style {
public:
    void addMapDecor(CCNode* node, Theme const& theme, CCPoint) const override {
        // An equalizer along the bottom and sound waves between the rows.
        auto win = CCDirector::get()->getWinSize();
        node->addChild(createEqualizer(theme, 52.f, win.width - 52.f, 26.f));

        // Sound waves in the open bands between the rows: three layered curves each.
        auto white = lerpColor(theme.primary, { 255, 255, 255 }, .6f);
        auto low = SoundWave::create(win.width, {
            { 14.f, 120.f, 1.6f, theme.primary, 120, 2.2f },
            { 9.f, 75.f, -2.3f, white, 90, 1.4f },
            { 6.f, 48.f, 3.1f, theme.accent, 70, 1.2f },
        });
        low->setPosition({ 0.f, win.height * .33f });
        node->addChild(low);
        auto high = SoundWave::create(win.width, {
            { 10.f, 95.f, -1.4f, theme.primary, 90, 1.8f },
            { 6.f, 60.f, 2.2f, white, 70, 1.2f },
        });
        high->setPosition({ 0.f, win.height * .62f });
        node->addChild(high);
    }

    void addScreenDecor(CCNode* node, Theme const& theme, CCPoint goal) const override {
        // A sound wave behind the header and a low equalizer along the bottom. On the finale,
        // big sound waves run through the goal, like on the card.
        auto win = CCDirector::get()->getWinSize();
        auto white = lerpColor(theme.primary, { 255, 255, 255 }, .6f);
        node->addChild(createEqualizer(theme, 20.f, win.width - 20.f, 14.f));
        auto header = SoundWave::create(win.width, {
            { 9.f, 110.f, 1.4f, theme.primary, 80, 1.8f },
            { 5.f, 70.f, -2.1f, white, 60, 1.2f },
        });
        header->setPosition({ 0.f, win.height - 35.f });
        node->addChild(header);
        if (goal.y > 0.f) {
            auto glow = createSoftGlow(80.f, theme.accent, 110);
            glow->setPosition(goal);
            node->addChild(glow);
            auto waves = SoundWave::create(win.width, {
                { 20.f, 120.f, 1.6f, theme.primary, 130, 2.4f },
                { 13.f, 75.f, -2.3f, white, 100, 1.5f },
                { 8.f, 48.f, 3.1f, theme.accent, 80, 1.2f },
            });
            waves->setPosition({ 0.f, goal.y });
            node->addChild(waves);
        }
    }

    void addCardDecor(CCNode* card, Theme const& theme, CCSize size) const override {
        // Night over the city: dark from above, a cold glow behind the goal face (centered 44 up
        // the banner), sound waves running through it and an equalizer.
        addVignette(card, size, 220, 120);
        CCPoint face { size.width / 2, 44.f };
        auto glow = createSoftGlow(56.f, theme.accent, 120);
        glow->setPosition(face);
        card->addChild(glow);

        // Sound waves running through the goal, like on the map, and an equalizer.
        auto white = lerpColor(theme.primary, { 255, 255, 255 }, .6f);
        auto waves = SoundWave::create(size.width, {
            { 9.f, 60.f, 1.8f, theme.primary, 140, 1.6f },
            { 6.f, 38.f, -2.6f, white, 110, 1.1f },
            { 4.f, 26.f, 3.4f, theme.accent, 90, 1.f },
        });
        waves->setPosition({ 0.f, face.y });
        card->addChild(waves);
        card->addChild(createEqualizer(theme, 28.f, size.width - 28.f, 11.f));
    }
};

}

std::unique_ptr<Style> makeSonicStyle() {
    return std::make_unique<SonicStyle>();
}

}
