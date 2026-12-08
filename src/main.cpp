#include <Geode/Geode.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "Layers.hpp"
#include "Ui.hpp"

#include <cmath>
#include <vector>

using namespace geode::prelude;
// A hexagon (pointy top) of radius r around c, clipped to the band y0..y1 (one slice of a
// vertical gradient; draw nodes have no gradient fill).
static std::vector<CCPoint> hexSlice(CCPoint c, float r, float y0, float y1) {
    std::vector<CCPoint> poly;
    for (int i = 0; i < 6; i++) {
        float a = 3.14159265f / 3.f * i + 3.14159265f / 2.f;
        poly.push_back(c + CCPoint { std::cos(a), std::sin(a) } * r);
    }
    auto clip = [](std::vector<CCPoint> const& in, float y, bool keepAbove) {
        std::vector<CCPoint> out;
        for (size_t i = 0; i < in.size(); i++) {
            auto a = in[i], b = in[(i + 1) % in.size()];
            bool ia = keepAbove ? a.y >= y : a.y <= y;
            bool ib = keepAbove ? b.y >= y : b.y <= y;
            if (ia) out.push_back(a);
            if (ia != ib) out.push_back(a + (b - a) * ((y - a.y) / (b.y - a.y)));
        }
        return out;
    };
    return clip(clip(poly, y0, true), y1, false);
}

static void fillHexGradient(CCDrawNode* draw, CCPoint c, float r, ccColor3B bottom, ccColor3B top, float alpha = 1.f) {
    // One piece for a flat color (overlapping translucent bands would show lines).
    int const BANDS = bottom.r == top.r && bottom.g == top.g && bottom.b == top.b ? 1 : 28;
    for (int k = 0; k < BANDS; k++) {
        float y0 = c.y - r + 2.f * r * k / BANDS, y1 = c.y - r + 2.f * r * (k + 1) / BANDS + .05f;
        auto pts = hexSlice(c, r, y0, y1);
        if (pts.size() < 3) continue;
        float t = (k + .5f) / BANDS;
        auto col = ascent::ui::lerpColor(bottom, top, t);
        draw->drawPolygon(pts.data(), static_cast<unsigned>(pts.size()), { col.r / 255.f * alpha, col.g / 255.f * alpha, col.b / 255.f * alpha, alpha }, 0.f, { 0.f, 0.f, 0.f, 0.f });
    }
}

// The button itself: a gold hexagon badge (the shape of the rank emblems) with GD's extreme
// face inside, a dark outline and a soft drop shadow like GD's buttons.
// tools/make-entry-icon.ps1 draws the same button for the mod page: keep the two in step.
static CCNode* createEntryIcon() {
    float const R = 20.f; // outer radius (outline)
    CCSize size { R * 2.f + 4.f, R * 2.f + 4.f };
    CCPoint c { size.width / 2 + .5f, size.height / 2 + 1.f };
    auto draw = CCDrawNode::create();
    draw->setContentSize(size);
    fillHexGradient(draw, c + CCPoint { .8f, -1.6f }, R, { 0, 0, 0 }, { 0, 0, 0 }, .45f); // the drop shadow
    fillHexGradient(draw, c, R, { 20, 10, 4 }, { 20, 10, 4 });
    fillHexGradient(draw, c, R * .93f, { 185, 115, 25 }, { 255, 225, 125 });
    fillHexGradient(draw, c, R * .78f, { 30, 4, 10 }, { 110, 14, 22 });

    auto node = CCNode::create();
    node->setContentSize(size);
    node->setAnchorPoint({ .5f, .5f });
    if (auto badge = ascent::ui::bakeSmooth(draw, size)) {
        badge->setPosition(size / 2);
        node->addChild(badge);
    }
    else node->addChild(draw);
    auto face = CCSprite::createWithSpriteFrameName("diffIcon_10_btn_001.png");
    face->setScale(R * 1.33f / face->getContentWidth());
    face->setPosition(c - CCPoint { 0.f, .4f });
    node->addChild(face);
    return node;
}

// Entry point: a button in the Create menu's bottom-left corner (where mods put their buttons).
class $modify(AscentCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;

        auto btn = CCMenuItemSpriteExtra::create(createEntryIcon(), this, menu_selector(AscentCreatorLayer::onAscent));
        btn->setID("the-ascent-button"_spr);

        if (auto menu = this->getChildByID("bottom-left-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        else {
            // Node IDs not available: place our own menu in the same corner.
            auto own = CCMenu::create();
            own->setID("the-ascent-menu"_spr);
            own->setPosition({ 26.f, 26.f });
            own->addChild(btn);
            this->addChild(own, 5);
        }
        return true;
    }

    void onAscent(CCObject*) {
        ascent::CampaignSelectLayer::open();
    }
};

// Campaign stars: a level beaten in normal mode (no practice, no start pos) while its
// chapter is unlocked gets a star, even if it was beaten before. Then the beat card shows
// what changed.
class $modify(AscentPlayLayer, PlayLayer) {
    void levelComplete() {
        bool counts = !m_isPracticeMode && !m_isTestMode && m_level;
        int id = counts ? m_level->m_levelID.value() : 0;
        auto before = counts ? ascent::snapshotProgress(id) : ascent::ProgressSnapshot {};
        PlayLayer::levelComplete();
        if (!counts) return;
        ascent::recordCampaignBeat(id); // a star only if GD saved the completion
        ascent::queueBeatToast(id, std::move(before), true);
    }

    // Steps: the % of a normal-mode death is remembered, and the card shows when it reaches
    // a new step. Checked before GD saves its own new best, so the snapshot has the old one.
    // Counted only if the player really died: noclip mods (Eclipse, QOLMod, Mega Hack...) hook
    // this too and skip the death, and their hook may run inside ours.
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        bool counts = !m_isPracticeMode && !m_isTestMode && !m_levelEndAnimationStarted && m_level
            && player && !player->m_isDead && object != m_anticheatSpike;
        int id = counts ? m_level->m_levelID.value() : 0;
        int percent = counts ? this->getCurrentPercentInt() : 0;
        int next = percent > 0 && percent < 100 ? ascent::nextStepAnywhere(id) : 0;
        if (next == 0) return PlayLayer::destroyPlayer(player, object); // no campaign level, or every step reached
        if (percent < next) {
            PlayLayer::destroyPlayer(player, object);
            if (player->m_isDead) ascent::recordPercent(id, percent);
            return;
        }
        // Only the cheap step counts before the original: with noclip this path can run every
        // frame while touching a hazard, and the full snapshot (XP, medals) is costly.
        auto steps = ascent::stepsSnapshot(id);
        PlayLayer::destroyPlayer(player, object);
        if (!player->m_isDead) return;
        // A death changes nothing but the steps, so the rest of the snapshot can be taken now.
        auto before = ascent::snapshotProgress(id);
        for (size_t i = 0; i < before.campaigns.size() && i < steps.size(); i++) before.campaigns[i].steps = steps[i];
        ascent::recordPercent(id, percent);
        ascent::queueBeatToast(id, std::move(before));
    }
};

// Save format version, for migrations if a future update changes how progress is saved. Version
// 1 = the first release: per campaign id "claimed-", "stars-", "steps-", "coins-", "unlocked-";
// per level "best-<id>"; "favorites", "seen-medals".
$on_mod(Loaded) {
    if (!Mod::get()->hasSavedValue("save-version")) Mod::get()->setSavedValue<int64_t>("save-version", 1);
}
