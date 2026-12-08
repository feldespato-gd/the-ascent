#include "Ui.hpp"
#include "Medals.hpp"
#include "Progress.hpp"

#include <cmath>
#include <array>
#include <map>
#include <numbers>

using namespace geode::prelude;

// Rank emblems and mastery crests (pre-drawn art, see tools/make-emblems.ps1 and make-crests-<campaign>.ps1)
// and medal bases (make-medals.ps1).
namespace ascent::ui {

static constexpr float PI = std::numbers::pi_v<float>;

static ccColor4F c4(ccColor3B c, float a) {
    return { c.r / 255.f, c.g / 255.f, c.b / 255.f, a };
}

// One color per title, like leagues: iron, bronze, silver, gold, emerald, sapphire, amethyst,
// ruby, diamond, mythic flame (on an obsidian body), white-gold, prismatic. Neighbours and
// look-alikes (iron / silver, ruby / mythic) are kept apart by brightness or body.
ccColor3B titleColor(int index) {
    static constexpr std::array<ccColor3B, 12> COLORS = { {
        { 96, 104, 122 }, { 205, 127, 50 }, { 205, 216, 232 }, { 255, 200, 60 },
        { 60, 220, 130 }, { 70, 140, 255 }, { 175, 95, 255 }, { 255, 55, 85 },
        { 120, 240, 255 }, { 255, 125, 35 }, { 255, 240, 190 }, { 255, 120, 220 },
    } };
    return COLORS[std::clamp(index, 0, 11)];
}

// A turning ring of thin additive rays.
static CCNode* rayRing(float r, int count, float inner, float outer, float spread, std::vector<ccColor3B> colors, float alpha, float period) {
    auto rays = CCDrawNode::create();
    rays->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
    for (int i = 0; i < count; i++) {
        float a = 2 * PI * i / count;
        CCPoint tri[] = {
            { std::cos(a - spread) * r * inner, std::sin(a - spread) * r * inner },
            { std::cos(a) * r * outer, std::sin(a) * r * outer },
            { std::cos(a + spread) * r * inner, std::sin(a + spread) * r * inner },
        };
        rays->drawPolygon(tri, 3, c4(colors[i % colors.size()], alpha), 0.f, { 0, 0, 0, 0 });
    }
    // Baked smooth, then the sprite turns.
    auto holder = CCNode::create();
    holder->setContentSize({ r * outer * 2.f + 4.f, r * outer * 2.f + 4.f });
    rays->setPosition(holder->getContentSize() / 2);
    holder->addChild(rays);
    auto smooth = bakeSmooth(holder, holder->getContentSize(), true);
    if (!smooth) return holder;
    smooth->runAction(CCRepeatForever::create(CCRotateBy::create(std::abs(period), period > 0 ? 360.f : -360.f)));
    return smooth;
}

// The emblem art is drawn by tools/make-emblems.ps1 (System.Drawing: anti-aliased curves,
// gradients, a soft shadow) into resources/rank-<title>.png, plus rank-<title>-locked.png (the
// dark shape with a muted rim, for the profile ladder).
// Every title adds one ornament (corner gems, banner tails, crossed blades, wings, top gem,
// crown, jeweled crown, -, obsidian + flame ring, halo + great wings). The numeral, the glow and
// the turning rays (Legend+, prismatic from Transcendent) stay live here.
static char const* emblemFrame(int title, bool locked) {
    static std::array<std::string, 24> names = [] {
        std::array<std::string, 24> out;
        for (int i = 0; i < 12; i++) {
            out[i] = fmt::format("{}/rank-{}.png", Mod::get()->getID(), i);
            out[12 + i] = fmt::format("{}/rank-{}-locked.png", Mod::get()->getID(), i);
        }
        return out;
    }();
    auto const& name = names[std::clamp(title, 0, 11) + (locked && title > 0 ? 12 : 0)];
    auto cache = CCSpriteFrameCache::get();
    if (!cache->m_pSpriteFrames->objectForKey(name)) {
        auto tex = CCTextureCache::get()->addImage(name.c_str(), false);
        if (!tex) return nullptr;
        tex->setAntiAliasTexParameters();
        cache->addSpriteFrame(CCSpriteFrame::createWithTexture(tex, { { 0.f, 0.f }, tex->getContentSize() }), name.c_str());
    }
    return name.c_str();
}

CCNode* createRankEmblem(int rank, float radius, bool locked) {
    int tier = titleIndex(rank);
    locked = locked && tier > 0;
    auto color = titleColor(tier);
    auto light = tier == 9 ? ccColor3B { 255, 150, 60 } : lerpColor(color, { 255, 255, 255 }, .45f);
    float r = radius;

    auto node = CCNode::create();
    node->setContentSize({ r * 2, r * 2 });
    node->setAnchorPoint({ .5f, .5f });
    CCPoint c { r, r };

    if (!locked && tier >= 8) {
        // Soft glow, breathing, and turning rays.
        auto glow = createDisc(r * 1.25f, light, 70);
        glow->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
        glow->setPosition(c);
        glow->runAction(CCRepeatForever::create(CCSequence::create(
            CCFadeTo::create(1.4f, 120), CCFadeTo::create(1.4f, 60), nullptr)));
        node->addChild(glow, -2);
        auto rays = rayRing(r, 12, .7f, 1.45f, .09f, { color }, .3f, 16.f);
        rays->setPosition(c);
        node->addChild(rays, -1);
    }
    if (!locked && tier >= 11) {
        auto rays = rayRing(r, 9, .7f, 1.6f, .12f, { { 120, 220, 255 }, { 255, 220, 120 }, { 255, 120, 220 } }, .28f, -22.f);
        rays->setPosition(c);
        node->addChild(rays, -1);
    }

    if (auto frame = emblemFrame(tier, locked)) {
        auto art = CCSprite::createWithSpriteFrameName(frame);
        // The art is 3.6 radii square around the hexagon; the locked art draws it at .94.
        float span = locked ? 3.6f / .94f : 3.6f;
        art->setScale(r * span / std::max(art->getContentHeight(), 1.f));
        art->setPosition(c);
        node->addChild(art);
    }
    if (!locked) {
        auto num = CCLabelBMFont::create((rankDivision(rank) == 3 ? "III" : rankDivision(rank) == 2 ? "II" : "I"), "bigFont.fnt");
        num->limitLabelWidth(r * 1.05f, r / 32.f, .1f);
        num->setPosition({ c.x, c.y + r * .03f });
        if (tier == 9) num->setColor({ 255, 190, 120 });
        node->addChild(num, 2);
    }
    return node;
}
// The medal base is drawn by tools/make-medals.ps1 into resources/medal-<rarity>.png (ribbon,
// metal disc with a milled edge; beads for Rare, rim gems for Epic, a sunburst for Legendary)
// and medal-<rarity>-locked.png (the same, darkened). The
// medal's icon (a GD sprite) goes on top here.
static char const* medalFrame(int rarity, bool locked) {
    static std::array<std::string, 8> names = [] {
        std::array<std::string, 8> out;
        for (int i = 0; i < 4; i++) {
            out[i] = fmt::format("{}/medal-{}.png", Mod::get()->getID(), i);
            out[4 + i] = fmt::format("{}/medal-{}-locked.png", Mod::get()->getID(), i);
        }
        return out;
    }();
    auto const& name = names[std::clamp(rarity, 0, 3) + (locked ? 4 : 0)];
    auto cache = CCSpriteFrameCache::get();
    if (!cache->m_pSpriteFrames->objectForKey(name)) {
        auto tex = CCTextureCache::get()->addImage(name.c_str(), false);
        if (!tex) return nullptr;
        tex->setAntiAliasTexParameters();
        cache->addSpriteFrame(CCSpriteFrame::createWithTexture(tex, { { 0.f, 0.f }, tex->getContentSize() }), name.c_str());
    }
    return name.c_str();
}

CCNode* createMedalIcon(Medal const& medal, float radius, bool silhouette) {
    bool earned = medal.earned;
    silhouette = silhouette && !earned;
    float r = radius;

    auto node = CCNode::create();
    node->setContentSize({ r * 2, r * 2.4f });
    node->setAnchorPoint({ .5f, .5f });
    CCPoint c { r, r * 1.4f };

    if (auto frame = medalFrame(static_cast<int>(medal.rarity), !earned)) {
        auto art = CCSprite::createWithSpriteFrameName(frame);
        // The art is 2.8 radii square, the disc center .1 radii above its middle.
        art->setScale(r * 2.8f / std::max(art->getContentHeight(), 1.f));
        art->setPosition({ c.x, c.y - r * .1f });
        node->addChild(art);
    }

    campaignStarFrame(); // star medals use it: make sure the frame is registered
    auto icon = CCSprite::createWithSpriteFrameName(medal.icon);
    if (icon) {
        icon->setScale(r * 1.0f / std::max(icon->getContentWidth(), icon->getContentHeight()));
        icon->setPosition(c);
        if (silhouette) icon->setColor({ 95, 90, 108 }); // darkened, still readable
        else if (!earned) {
            icon->setColor({ 20, 20, 25 });
            icon->setOpacity(170);
        }
        node->addChild(icon, 2);
    }
    return node;
}

// Campaign mastery: each campaign has its own badge set (tools/make-crests-<id>.ps1 →
// mastery-<id>-<tier>.png + -locked): Red Tide (blood drops), Inferno (a burning pit), Breakpoint
// (a jet), Sanctum (a white flame), Altitude (a mountain shield). A campaign without its own set
// (e.g. a test campaign) borrows Altitude's.
static std::string badgeSet(std::string const& campaign) {
    if (campaign == "red-tide" || campaign == "inferno" || campaign == "breakpoint" || campaign == "sanctum"
        || campaign == "altitude") return campaign;
    return "altitude";
}

ccColor3B masteryColor(int tier, std::string const& id) {
    auto campaign = badgeSet(id);
    if (campaign == "red-tide") {
        // Blood, darker to brighter (the same colors as the art).
        static constexpr std::array<ccColor3B, 8> BLOOD = { {
            { 70, 58, 62 }, { 125, 48, 48 }, { 155, 38, 42 }, { 185, 32, 42 },
            { 210, 30, 45 }, { 228, 34, 50 }, { 242, 44, 60 }, { 255, 62, 72 },
        } };
        return BLOOD[std::clamp(tier, 0, 7)];
    }
    if (campaign == "breakpoint") {
        // Steel, Breakpoint's blues, then cyan and white (the same colors as the art).
        static constexpr std::array<ccColor3B, 8> JET = { {
            { 72, 76, 88 }, { 150, 160, 176 }, { 125, 150, 200 }, { 95, 145, 240 },
            { 70, 160, 255 }, { 70, 190, 255 }, { 95, 215, 255 }, { 185, 240, 255 },
        } };
        return JET[std::clamp(tier, 0, 7)];
    }
    if (campaign == "sanctum") {
        // Dark stone to moonlit grey (the same colors as the art).
        static constexpr std::array<ccColor3B, 8> STONE = { {
            { 54, 54, 60 }, { 74, 74, 82 }, { 96, 96, 106 }, { 120, 120, 132 },
            { 146, 146, 158 }, { 172, 172, 184 }, { 200, 200, 210 }, { 232, 234, 242 },
        } };
        return STONE[std::clamp(tier, 0, 7)];
    }

    if (campaign == "inferno") {
        // Fire, from a dull ember to hell red (the same colors as the art).
        static constexpr std::array<ccColor3B, 8> FIRE = { {
            { 70, 64, 62 }, { 150, 65, 38 }, { 185, 75, 34 }, { 215, 90, 34 },
            { 240, 108, 32 }, { 255, 122, 36 }, { 255, 100, 40 }, { 255, 76, 44 },
        } };
        return FIRE[std::clamp(tier, 0, 7)];
    }
    // Altitude: dark rock to vivid violet (the art's colors, the dark ones lifted to read as text).
    static constexpr std::array<ccColor3B, 8> PEAK = { {
        { 60, 56, 72 }, { 110, 96, 140 }, { 120, 100, 172 }, { 128, 100, 200 },
        { 138, 100, 226 }, { 148, 104, 240 }, { 160, 108, 250 }, { 178, 120, 255 },
    } };
    return PEAK[std::clamp(tier, 0, 7)];
}

// The badge art is pre-drawn with System.Drawing (anti-aliased curves, gradients, a soft shadow),
// plus a -locked version (the dark shape with a muted rim; runtime alpha-tested silhouettes
// would have ragged rims). Registered as frames on first use.
static char const* crestFrame(int tier, bool locked, std::string const& campaign) {
    static std::map<std::string, std::array<std::string, 16>> sets;
    auto set = badgeSet(campaign);
    auto it = sets.find(set);
    if (it == sets.end()) {
        std::array<std::string, 16> out;
        auto prefix = fmt::format("mastery-{}-", set);
        for (int i = 0; i < 8; i++) {
            out[i] = fmt::format("{}/{}{}.png", Mod::get()->getID(), prefix, i);
            out[8 + i] = fmt::format("{}/{}{}-locked.png", Mod::get()->getID(), prefix, i);
        }
        it = sets.emplace(set, out).first;
    }
    auto const& name = it->second[std::clamp(tier, 0, 7) + (locked && tier > 0 ? 8 : 0)];
    auto cache = CCSpriteFrameCache::get();
    if (!cache->m_pSpriteFrames->objectForKey(name)) {
        auto tex = CCTextureCache::get()->addImage(name.c_str(), false);
        if (!tex) return nullptr;
        tex->setAntiAliasTexParameters();
        cache->addSpriteFrame(CCSpriteFrame::createWithTexture(tex, { { 0.f, 0.f }, tex->getContentSize() }), name.c_str());
    }
    return name.c_str();
}

CCNode* createMasteryIcon(int tier, float height, bool locked, std::string const& campaign) {
    tier = std::clamp(tier, 0, 7);
    locked = locked && tier > 0;
    // Footprint: unit u, shield centered at c, room for the crown and laurels.
    float u = height / 2.6f;
    auto node = CCNode::create();
    node->setContentSize({ u * 2.3f, height });
    node->setAnchorPoint({ .5f, .5f });
    CCPoint c { u * 1.15f, u * 1.3f };

    // Paragon: a slowly turning burst behind it, only where the crest is big enough to carry it
    // (on a card-sized icon it reads as a muddy patch behind the crest).
    if (!locked && tier >= 7 && height >= 24.f) {
        auto light = lerpColor(masteryColor(tier, campaign), { 255, 255, 255 }, .45f);
        auto burst = CCSprite::createWithSpriteFrameName("shineBurst_001.png");
        burst->setScale(u * 3.f / burst->getContentWidth());
        burst->setColor(light);
        burst->setOpacity(110);
        burst->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
        burst->setPosition(c);
        burst->runAction(CCRepeatForever::create(CCRotateBy::create(14.f, 360.f)));
        node->addChild(burst, -1);
    }

    if (auto frame = crestFrame(tier, locked, campaign)) {
        auto crest = CCSprite::createWithSpriteFrameName(frame);
        // The art is 2.8 units square with the shield center .05 units below its middle; the
        // locked art draws the crest at .94 of that to fit its rim.
        float span = locked ? 2.8f / .94f : 2.8f;
        crest->setScale(u * span / std::max(crest->getContentHeight(), 1.f));
        crest->setPosition({ c.x, c.y + u * .05f });
        node->addChild(crest);
    }
    return node;
}
}
