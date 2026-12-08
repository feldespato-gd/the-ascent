#pragma once

#include "../Ui.hpp"

#include <memory>
#include <numbers>
#include <vector>

// Building blocks for campaign styles (Theme::style). Each style lives in its own file in this
// folder and overrides only what it draws differently. To add one: write a class deriving from
// Style, a make<Name>() factory below, and register it in Style.cpp (one line).
namespace ascent::ui {

using Line = std::vector<cocos2d::CCPoint>;

class Style {
public:
    virtual ~Style() = default;

    // Decorations behind the map nodes. goal = position of the finale node, or {-1, -1}.
    virtual void addMapDecor(cocos2d::CCNode* /*node*/, Theme const& /*theme*/, cocos2d::CCPoint /*goal*/) const {}
    // One stretch of the road between two chapters (default: GD's path dots, see drawDots).
    virtual void drawPath(cocos2d::CCDrawNode* draw, Line const& line, bool traveled, Theme const& theme) const;
    // Color of the traveled road dots (default: the theme's primary, a touch lighter).
    virtual cocos2d::ccColor3B pathColor(Theme const& theme) const;
    // Base circle of a chapter node (default: GD's gray circle tinted with the theme colors).
    virtual cocos2d::CCSprite* createNodeBase(cocos2d::CCNode* top, NodeState state, Theme const& theme) const;
    // Animated marker around the current chapter node (default: a turning ring of dashes).
    virtual cocos2d::CCNode* createCurrentMarker(Theme const& theme) const;
    // Small decorations inside a campaign card.
    virtual void addCardDecor(cocos2d::CCNode* /*card*/, Theme const& /*theme*/, cocos2d::CCSize /*size*/) const {}
    // Decorations behind the chapter screen: a lighter version of the map look around the level
    // panel. goal = center of the goal face on a finale screen, or {-1, -1} on a level list.
    virtual void addScreenDecor(cocos2d::CCNode* /*node*/, Theme const& /*theme*/, cocos2d::CCPoint /*goal*/) const {}
};

std::unique_ptr<Style> makeDefaultStyle();
std::unique_ptr<Style> makeInfernoStyle();
std::unique_ptr<Style> makeSummitStyle();
std::unique_ptr<Style> makeSonicStyle();
std::unique_ptr<Style> makeBloodStyle();
std::unique_ptr<Style> makeTempleStyle();

namespace kit {

constexpr float PI = std::numbers::pi_v<float>;

// Uniform random number in [0, 1).
float rnd();
cocos2d::ccColor4F c4(cocos2d::ccColor3B color, float alpha);

// Points every `step` along a polyline.
Line resample(Line const& line, float step);
void drawSolid(cocos2d::CCDrawNode* draw, Line const& line, float width, cocos2d::ccColor4F color);
// GD's path dots (uiDot_001, white with a black rim, like gauntlets and the world map), one
// every `step` along a line, as sprites on `parent`. `wave` > 0: they swell in turn along the line,
// one wave every `wave` seconds.
void drawDots(cocos2d::CCNode* parent, Line const& line, float step, float size, cocos2d::ccColor3B color, GLubyte opacity, float wave = 0.f);
// Points along a quadratic bezier.
Line bezier(cocos2d::CCPoint a, cocos2d::CCPoint ctrl, cocos2d::CCPoint b, int steps);
// Circle outline (segments), or every other segment when dashed.
void drawRing(cocos2d::CCDrawNode* draw, cocos2d::CCPoint center, float radius, int segments, float width, cocos2d::ccColor4F color, bool dashed = false);
// Smooth ring of arcs (sprites): 4 arcs = a closed ring, 3 = three arcs with gaps.
cocos2d::CCNode* createArcRing(float radius, cocos2d::ccColor4F color, int arcs = 4);
// Three smooth arcs turning around a node (the current-chapter marker).
cocos2d::CCNode* createDashRing(float radius, cocos2d::ccColor4F color);

// ---- Smooth pieces made from GD's own sprites (CCDrawNode shapes have jagged edges).

// Soft round glow: four quarter radial gradients (d_gradient_02), added onto what's behind.
cocos2d::CCNode* createSoftGlow(float radius, cocos2d::ccColor3B color, GLubyte opacity);
// An animated GD fire tongue (FireSheet_01, solid "_2" frames; variant 1-4 = shape), its base
// at the node's origin: the flame in the body color with a smaller hot core inside.
cocos2d::CCNode* createFlame(float height, cocos2d::ccColor3B body, cocos2d::ccColor3B core, int variant = 2);
// A soft GD cloud (d_cloud_02..05, picked at random), width in points.
cocos2d::CCSprite* createCloud(float width, GLubyte opacity);
// Vertical gradient filling `size`: `bottom` at the bottom edge fading to `top` at the top edge.
// (CCLayerGradient's own argument order is top color first, which is easy to get backwards.)
cocos2d::CCLayerGradient* createVerticalGradient(cocos2d::CCSize size, cocos2d::ccColor4B bottom, cocos2d::ccColor4B top);
// Darkens the top and bottom edges of an area (a card banner, the screen) towards black.
void addVignette(cocos2d::CCNode* parent, cocos2d::CCSize size, GLubyte top, GLubyte bottom);
// Runs `loop` on `node` forever, starting after `delay` seconds. (A CCRepeatForever inside a
// CCSequence never repeats: it has no duration, so the sequence ends right after the delay and
// the loop shows one frame.)
void runLoopAfter(cocos2d::CCNode* node, float delay, cocos2d::CCActionInterval* loop);
// A ring that keeps bursting out from its center and fading (a shockwave), every `period` seconds.
cocos2d::CCNode* createShockwave(float radius, cocos2d::ccColor3B color, float period, float delay);
// One piece of a smooth line: a strip of even width with soft edges (our own small texture,
// made once). Stretch it along a segment: scaleX = length / content width, scaleY = thickness
// / content height. Chains of these make continuous lines (stretched discs would make beads).
cocos2d::CCSprite* createLinePiece(cocos2d::ccColor3B color, GLubyte opacity);
// Glowing lines without bright joints: pieces made with createGlowLinePiece (opacity folded into
// the color) go in a node drawn with drawMax into a createMaxCanvas texture, which keeps the
// brightest value per pixel (GL_MAX) instead of adding overlaps up, and is shown additively.
// The content node stays out of the scene (retain it); redraw with drawMax when it changes.
cocos2d::CCSprite* createGlowLinePiece(cocos2d::ccColor3B color, GLubyte opacity);
cocos2d::CCRenderTexture* createMaxCanvas(cocos2d::CCSize size);
void drawMax(cocos2d::CCRenderTexture* canvas, cocos2d::CCNode* content);
// Sets a line piece from a to b, thickness points wide.
void placeLinePiece(cocos2d::CCSprite* piece, cocos2d::CCPoint a, cocos2d::CCPoint b, float thickness);
// Heavenly light behind a goal (The Long Climb): a warm breathing glow, two sets of light rays
// (shineBurst) turning against each other and a slow halo ring. `radius` = how far the rays reach.
cocos2d::CCNode* createDivineLight(float radius, cocos2d::ccColor3B color);
// A shaft of light falling from (0, 0) downward, `length` long, swaying and breathing slowly.
cocos2d::CCNode* createLightBeam(float length, float width, cocos2d::ccColor3B color, GLubyte opacity);

}

}
