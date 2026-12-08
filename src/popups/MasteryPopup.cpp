#include "PopupKit.hpp"
#include "../Ui.hpp"
#include "../styles/StyleKit.hpp"

using namespace geode::prelude;

namespace ascent {

using namespace popups;

MasteryPopup* MasteryPopup::create(size_t campaign) {
    auto ret = new MasteryPopup();
    if (ret->init(campaign)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool MasteryPopup::init(size_t campaign) {
    float width = 380.f;
    float height = 250.f;
    if (!Popup::init(width, height, ui::PANEL_TEXTURE)) return false;
    fitToScreen(m_mainLayer, width);
    this->setID("MasteryPopup"_spr);
    fixButtonMenu(m_buttonMenu, { width, height });

    auto const& c = getCampaigns()[campaign];
    auto mastery = masteryFor(c);
    bool top = mastery.tier >= masteryTierCount();
    m_bgSprite->setColor(ui::lerpColor(c.theme.panel, { 0, 0, 0 }, .45f));
    auto title = ui::createTitle(fmt::format("{} Mastery", c.name), c.theme, 22.f, width - 80.f);
    title->setColor(ui::lerpColor(c.theme.accent, { 255, 255, 255 }, .2f));
    title->setPosition({ width / 2, height - 20.f });
    m_mainLayer->addChild(title);

    // Now: your crest and tier, the points you have, and what the next tier needs.
    auto icon = ui::createMasteryIcon(mastery.tier, 40.f, false, c.id);
    icon->setPosition({ 48.f, height - 60.f });
    m_mainLayer->addChild(icon);
    auto name = CCLabelBMFont::create(mastery.name.c_str(), "goldFont.fnt");
    name->setAnchorPoint({ 0.f, .5f });
    name->limitLabelWidth(140.f, .75f, .3f);
    name->setPosition({ 76.f, height - 52.f });
    if (mastery.tier == 0) name->setColor({ 170, 170, 180 });
    else name->setColor(ui::lerpColor(ui::masteryColor(mastery.tier, c.id), { 255, 255, 255 }, .35f));
    m_mainLayer->addChild(name);
    auto total = CCLabelBMFont::create(
        fmt::format("{} / {} mastery points in {}", mastery.points, mastery.max, c.name).c_str(), "chatFont.fnt");
    total->setAnchorPoint({ 0.f, .5f });
    total->limitLabelWidth(170.f, .55f, .3f);
    total->setColor({ 200, 200, 215 });
    total->setPosition({ 77.f, height - 70.f });
    m_mainLayer->addChild(total);
    auto next = CCLabelBMFont::create(
        (top ? std::string("Every point earned!")
             : fmt::format("{} more points for the next tier", mastery.nextMin - mastery.points)).c_str(),
        "bigFont.fnt");
    next->setAnchorPoint({ 1.f, .5f });
    next->limitLabelWidth(120.f, .35f, .15f);
    next->setColor({ 255, 215, 90 });
    next->setPosition({ width - 24.f, height - 60.f });
    m_mainLayer->addChild(next);

    // The ladder: every tier's crest over a track filled up to your points. Crests not reached
    // yet are dark silhouettes; names and the points each one needs underneath.
    int tiers = masteryTierCount();
    float ladderY = height - 108.f;
    float trackY = ladderY - 22.f;
    float spacing = (width - 40.f) / tiers;
    auto tierX = [&](int t) { return t <= 0 ? 20.f : 20.f + spacing * (t - .5f); };
    float firstX = tierX(0), lastX = tierX(tiers);
    // Your spot on the track, between the tier you hold and the next one.
    float youX = lastX;
    if (!top) {
        int s0 = masteryTierStart(mastery.tier, mastery.max), s1 = masteryTierStart(mastery.tier + 1, mastery.max);
        float k = s1 > s0 ? float(mastery.points - s0) / float(s1 - s0) : 0.f;
        youX = tierX(mastery.tier) + (tierX(mastery.tier + 1) - tierX(mastery.tier)) * std::clamp(k, 0.f, 1.f);
    }
    // Smooth pills (round-ended sprites) for the track and its fill.
    auto trackBg = ui::createPill({ lastX - firstX + 4.f, 4.f }, { 20, 18, 26 });
    trackBg->setPosition({ (firstX + lastX) / 2, trackY });
    m_mainLayer->addChild(trackBg);
    if (youX > firstX) {
        auto fillW = youX - firstX + 3.f;
        auto trackFill = ui::createPill({ std::max(fillW, 3.f), 3.f }, c.theme.accent);
        trackFill->setPosition({ firstX - 1.5f + fillW / 2, trackY });
        m_mainLayer->addChild(trackFill);
    }
    for (int t = 1; t <= tiers; t++) {
        float x = tierX(t);
        bool reached = mastery.tier >= t;
        float h = 24.f + t * 1.6f;
        // Reached: the crest. Not yet: its pre-drawn dark shape with a muted rim (a surprise).
        auto crest = ui::createMasteryIcon(t, h, !reached, c.id);
        crest->setPosition({ x, ladderY + 4.f });
        m_mainLayer->addChild(crest);
        auto dot = ui::createDisc(3.f, reached ? c.theme.accent : ccColor3B { 60, 60, 70 });
        dot->setPosition({ x, trackY });
        m_mainLayer->addChild(dot);
        auto tierName = CCLabelBMFont::create(reached ? masteryTierName(c, t).c_str() : "???", "bigFont.fnt"); // a surprise until reached
        tierName->limitLabelWidth(spacing - 4.f, .28f, .12f);
        tierName->setPosition({ x, trackY - 10.f });
        tierName->setColor(mastery.tier == t ? ccColor3B { 255, 215, 90 } : reached ? ccColor3B { 255, 255, 255 } : ccColor3B { 140, 140, 155 });
        m_mainLayer->addChild(tierName);
        auto need = CCLabelBMFont::create(fmt::format("{} pts", masteryTierStart(t, mastery.max)).c_str(), "chatFont.fnt");
        need->setScale(.42f);
        need->setColor({ 170, 170, 185 });
        need->setPosition({ x, trackY - 20.f });
        m_mainLayer->addChild(need);
    }
    // "You" marker on the track.
    auto you = ui::createDisc(4.f, { 255, 255, 255 });
    you->setPosition({ youX, trackY });
    m_mainLayer->addChild(you, 2);

    // Where points come from, with how far along each is.
    int questsDone = 0, questsAll = 0, questsMax = 0;
    for (auto const& q : c.quests) {
        questsMax += questPoints(q);
        questsAll++;
        if (questState(c, q).claimed) questsDone++;
    }
    struct Source { char const* frame; std::string label; std::string detail; };
    std::vector<Source> sources {
        { ui::campaignStarFrame(), fmt::format("Stars  {} / {}", countStars(c), countLevels(c)), "2 points each" },
        { "GJ_completesIcon_001.png", fmt::format("Checkpoints  {} / {}", claimedSteps(c), totalSteps(c)), "1 point each, claim in Progress" },
        { "usercoin_small01_001.png", fmt::format("Coins  {} / {}", claimedCoins(c), totalCoins(c)), "1 point each, claim in Coins" },
        { "rankIcon_1_001.png", fmt::format("Achievements  {} / {}", questsDone, questsAll), fmt::format("{} points in all", questsMax) },
    };
    float sy = 66.f;
    for (size_t i = 0; i < sources.size(); i++) {
        float x = i % 2 ? width / 2 + 8.f : 26.f;
        float y = sy - (i / 2) * 30.f;
        auto bg = CCDrawNode::create();
        ui::fillRoundedRect(bg, { x - 6.f, y - 13.f, width / 2 - 26.f, 26.f }, 5.f, { 0.f, 0.f, 0.f, .3f });
        m_mainLayer->addChild(bg);
        auto spr = CCSprite::createWithSpriteFrameName(sources[i].frame);
        spr->setScale(14.f / spr->getContentHeight());
        spr->setPosition({ x + 7.f, y });
        m_mainLayer->addChild(spr);
        auto label = CCLabelBMFont::create(sources[i].label.c_str(), "bigFont.fnt");
        label->setAnchorPoint({ 0.f, .5f });
        label->limitLabelWidth(width / 2 - 60.f, .3f, .15f);
        label->setPosition({ x + 20.f, y + 5.f });
        m_mainLayer->addChild(label);
        auto detail = CCLabelBMFont::create(sources[i].detail.c_str(), "chatFont.fnt");
        detail->setAnchorPoint({ 0.f, .5f });
        detail->limitLabelWidth(width / 2 - 60.f, .42f, .2f);
        detail->setColor({ 180, 180, 195 });
        detail->setPosition({ x + 20.f, y - 6.f });
        m_mainLayer->addChild(detail);
    }
    return true;
}

}
