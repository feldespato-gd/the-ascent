#pragma once

#include "Campaign.hpp"
#include "Medals.hpp"

// Shared visual helpers.
namespace ascent::ui {

// Full-screen themed background: tinted game_bg, dark shade and a glow from below.
cocos2d::CCNode* createBackground(Theme const& theme);

// The Long Climb (paged campaigns): one sky rising through every page. t is measured in pages
// (0 = bottom of page 0, 1 = bottom of page 1...): each page's backgroundColor at its bottom,
// blended smoothly, brightening into light past the top.
cocos2d::ccColor3B climbSky(Campaign const& campaign, float t);
// A band of that sky from t0 (bottom) to t1 (top), size wide and tall: a smooth gradient with
// stars, more and brighter higher up.
cocos2d::CCNode* createSkyBand(Campaign const& campaign, float t0, float t1, cocos2d::CCSize size);
// The climb's scenery over the whole world (every page stacked, page 0 at the bottom): a scene
// per page, one sea of clouds under the top page, light beams and the light behind the goal.
cocos2d::CCNode* createClimbScenery(Campaign const& campaign, cocos2d::CCSize win);

// GD-style progress bar of the given width. pct in [0, 1].
cocos2d::CCNode* createProgressBar(float width, float pct, cocos2d::ccColor3B color);

// Sprite frame name of the campaign star: GD's big star recolored violet (resources/
// campaign-star.png, made by tools/make-star.ps1), so it doesn't read as GD's own level stars.
// Registered as a frame on first use, so it works anywhere a frame name does.
char const* campaignStarFrame();

// Demon face for a difficulty name ("easy" ... "extreme"): the plain face, or with longName
// GD's sprite with the difficulty name under it.
cocos2d::CCSprite* createFace(std::string const& difficulty, bool longName = false);

// Text button in GD style.
CCMenuItemSpriteExtra* createTextButton(
    char const* text, cocos2d::CCObject* target, cocos2d::SEL_MenuHandler callback,
    char const* bg = "GJ_button_01.png", float scale = .8f
);

cocos2d::ccColor3B lerpColor(cocos2d::ccColor3B a, cocos2d::ccColor3B b, float t);

// Filled circle. (CCDrawNode::drawDot renders as a square in GD.)
void fillCircle(cocos2d::CCDrawNode* draw, cocos2d::CCPoint center, float radius, cocos2d::ccColor4F color);

// Filled regular polygon (sides corners, first corner pointing up).
void fillPolygon(cocos2d::CCDrawNode* draw, cocos2d::CCPoint center, float radius, int sides, cocos2d::ccColor4F color);

// Smooth filled circle (a GD sprite), centered on its position.
cocos2d::CCSprite* createDisc(float radius, cocos2d::ccColor3B color, GLubyte opacity = 255);
// GD's daily crown, scaled to width, with its white border closed around the bottom too.
cocos2d::CCNode* createCrown(float width);
// Flat white silhouette of a node (anchor .5) drawn on a canvas of that size; tint it with
// setColor. Translucent parts (glows, rays) come out fainter than the solid body.
// threshold: alpha below it is left out (0 keeps faint glows and shadows in the shape).
cocos2d::CCSprite* createSilhouette(cocos2d::CCNode* node, cocos2d::CCSize canvas, float threshold = 0.f);
// The node (centered in canvas, in points) rendered at 2x into a smooth sprite of canvas size:
// soft edges for CCDrawNode shapes. Static only (animations freeze). additive: for glows/rays.
cocos2d::CCSprite* bakeSmooth(cocos2d::CCNode* node, cocos2d::CCSize canvas, bool additive = false);
// A smooth rounded bar (round ends), anchored at its center. Solid colors only.
cocos2d::CCNode* createPill(cocos2d::CCSize size, cocos2d::ccColor3B color);

// Filled rectangle with rounded corners (also handy as a clipping stencil).
void fillRoundedRect(cocos2d::CCDrawNode* draw, cocos2d::CCRect rect, float radius, cocos2d::ccColor4F color);

// Small round red counter, for things waiting to be claimed.
cocos2d::CCNode* createCountBadge(int count);

// ---- Per-campaign style (Theme::style) ----

// Popup / panel texture: a light square that takes the theme's panel tint well.
constexpr char const* PANEL_TEXTURE = "GJ_square06.png";
// What has been achieved: green = cleared or beaten, gold = perfect (every campaign star).
constexpr cocos2d::ccColor3B CLEARED_COLOR { 120, 255, 120 };
constexpr cocos2d::ccColor3B PERFECT_COLOR { 255, 210, 70 };

// Label in the theme's title font, scaled to the given height (fonts differ a lot in size).
cocos2d::CCLabelBMFont* createTitle(std::string const& text, Theme const& theme, float height, float maxWidth = 0.f);

// Decorations behind the map (each style draws its own: Inferno's circles and fire, Summit's storm,
// Sonic's sound, Blood's drips). goal = position of the finale node, or {-1, -1}.
cocos2d::CCNode* createMapDecor(Theme const& theme, cocos2d::CCPoint goal = { -1.f, -1.f });

// Crown resting on the goal (the finale), width in points. Bobs gently.
cocos2d::CCNode* createGoalCrown(float width);

// Static double ring around the finale node (radius = node radius).
cocos2d::CCNode* createFinaleMarker(Theme const& theme, float radius);

// Static ring around a cleared chapter node (radius = node radius): a thin light ring, or a gold
// double ring once every level in it is starred.
cocos2d::CCNode* createClearedRing(Theme const& theme, float radius, bool perfect);

// Draws one path segment (a polyline) in the theme's style.
void drawPath(cocos2d::CCDrawNode* draw, std::vector<cocos2d::CCPoint> const& line, bool traveled, Theme const& theme);

enum class NodeState { Locked, Open, Cleared };
// Base circle of a chapter node, tinted for the theme.
cocos2d::CCSprite* createNodeBase(cocos2d::CCNode* top, NodeState state, Theme const& theme);

// Animated marker around the current chapter node.
cocos2d::CCNode* createCurrentMarker(Theme const& theme);

// Decoration in a campaign card's banner (size = banner size; clipped to it, so it may reach the edges).
cocos2d::CCNode* createCardDecor(Theme const& theme, cocos2d::CCSize size);

// Decoration behind the chapter screen. goal = center of the goal face on a finale screen, or
// {-1, -1} on a level list.
cocos2d::CCNode* createScreenDecor(Theme const& theme, cocos2d::CCPoint goal = { -1.f, -1.f });

// ---- Ranks and medals (Emblems.cpp) ----

// League color of a title (index from titleIndex).
cocos2d::ccColor3B titleColor(int index);
// Hexagon emblem with the rank's division (III, II, I); gains ornaments with each title. radius = hexagon size.
// locked: a title not reached yet (its dark shape with a muted rim: no numeral, glow or rays).
cocos2d::CCNode* createRankEmblem(int rank, float radius, bool locked = false);
// Medal disc with ribbon in its rarity color (dark when not earned).
// silhouette: a locked medal drawn as itself, darkened (its rarity color still shows faintly)
// (the medal case).
cocos2d::CCNode* createMedalIcon(Medal const& medal, float radius, bool silhouette = false);
// Campaign mastery tier 1-7 as a crest (pre-drawn art); tier 0 = unranked. height = the art height.
// locked: the tier not reached yet (its dark shape with a muted rim, no light).
// campaign: a campaign id with its own badge set (Red Tide's blood drops); others get the crests.
cocos2d::CCNode* createMasteryIcon(int tier, float height, bool locked = false, std::string const& campaign = "");
cocos2d::ccColor3B masteryColor(int tier, std::string const& campaign = "");

// Ambient particles: rising embers, drifting snow,
// sound pings, blood rain, or falling ash. (Particles.cpp)
class EmberField : public cocos2d::CCNode {
public:
    enum class Mode { Embers, Snow, Pings, Blood, Ash };
    static EmberField* create(cocos2d::ccColor3B color, float rate = .09f);
    static EmberField* create(cocos2d::ccColor3B color, float rate, Mode mode);
    // Particles for a campaign theme (theme.particles). density 1 = map screen.
    static EmberField* create(Theme const& theme, float density = 1.f);
    void update(float dt) override;

protected:
    using cocos2d::CCNode::init;
    bool init(cocos2d::ccColor3B color, float rate, Mode mode);
    void spawn(float startY, bool prewarm);

    cocos2d::ccColor3B m_color;
    float m_rate = .09f;
    float m_timer = 0.f;
    Mode m_mode = Mode::Embers;
};

}
