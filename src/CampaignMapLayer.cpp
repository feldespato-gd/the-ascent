#include "Layers.hpp"
#include "Ui.hpp"
#include "styles/StyleKit.hpp"

using namespace geode::prelude;

namespace ascent {

CampaignMapLayer* CampaignMapLayer::create(size_t campaign) {
    auto ret = new CampaignMapLayer();
    if (ret->init(campaign)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

CCScene* CampaignMapLayer::scene(size_t campaign) {
    auto scene = CCScene::create();
    scene->addChild(CampaignMapLayer::create(campaign));
    return scene;
}

bool CampaignMapLayer::init(size_t campaign) {
    if (!CCLayer::init()) return false;
    m_campaign = campaign;
    this->setID("CampaignMapLayer"_spr);

    auto const& c = getCampaigns()[m_campaign];
    auto win = CCDirector::get()->getWinSize();

    if (isPaged(c)) {
        // Start on the page of the chapter you're on.
        auto current = std::min(currentChapter(c), c.chapters.size() - 1);
        m_page = static_cast<int>(c.chapters[current].page);
        this->buildWorld();
    }
    else {
        this->addChild(ui::createBackground(c.theme), -2);
        auto layout = layoutMap(c, win);
        bool finale = !c.chapters.empty() && c.chapters.back().finale;
        this->addChild(ui::createMapDecor(c.theme, finale ? layout.nodes.back() : CCPoint { -1.f, -1.f }), -1);
        this->addChild(ui::EmberField::create(c.theme), -1);
    }

    auto menu = CCMenu::create();
    menu->setPosition({ 0, 0 });
    menu->setID("nav-menu"_spr);
    this->addChild(menu, 5);

    auto back = CCMenuItemSpriteExtra::create(
        CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"), this, menu_selector(CampaignMapLayer::onBack)
    );
    back->setPosition({ 25.f, win.height - 25.f });
    menu->addChild(back);

    auto info = CCMenuItemSpriteExtra::create(
        CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png"), this, menu_selector(CampaignMapLayer::onInfo)
    );
    info->setPosition({ win.width - 25.f, win.height - 25.f });
    menu->addChild(info);

    this->setKeypadEnabled(true);
    // The content is built in onEnter (before the first draw), so it refreshes on every return.
    return true;
}

void CampaignMapLayer::onEnter() {
    CCLayer::onEnter();
    // Coming back from the level browser: completions may have changed.
    this->build();
}

void CampaignMapLayer::onEnterTransitionDidFinish() {
    CCLayer::onEnterTransitionDidFinish();
    this->playUnlocks();
}

void CampaignMapLayer::playUnlocks() {
    auto const& c = getCampaigns()[m_campaign];
    auto key = "unlocked-" + c.id;
    // First visit (or first version with this): remember what's open without animating it all.
    bool first = !Mod::get()->hasSavedValue(key);
    std::set<std::string> seen;
    for (auto part : utils::string::split(Mod::get()->getSavedValue<std::string>(key, ""), ",")) {
        if (!part.empty()) seen.insert(part);
    }

    std::vector<size_t> fresh;
    std::string out;
    for (size_t i = 0; i < c.chapters.size(); i++) {
        if (!isUnlocked(c, i)) continue;
        if (!seen.contains(std::to_string(i))) fresh.push_back(i);
        if (!out.empty()) out += ",";
        out += std::to_string(i);
    }
    Mod::get()->setSavedValue<std::string>(key, out);
    if (first || !settingOn("unlock-animation")) return;

    float delay = .3f;
    // Paged: climb to the page of the newly opened chapter first.
    if (isPaged(c) && !fresh.empty() && fresh.back() != 0) {
        int page = static_cast<int>(c.chapters[fresh.back()].page);
        if (page != m_page) {
            this->showPage(page, true);
            delay = .9f;
        }
    }
    for (auto i : fresh) {
        if (i == 0) continue; // always open, nothing to break
        this->animateUnlock(i, delay);
        delay += .6f;
    }
}

void CampaignMapLayer::animateUnlock(size_t chapter, float delay) {
    if (chapter >= m_lockSpots.size() || !m_nodes) return;
    auto const& c = getCampaigns()[m_campaign];
    auto [pos, lockScale] = m_lockSpots[chapter];
    auto accent = themeFor(c, chapter).accent;

    auto node = CCNode::create();
    node->setPosition(pos);
    m_nodes->addChild(node, 20);

    auto lock = CCSprite::createWithSpriteFrameName("GJ_lock_001.png");
    lock->setScale(lockScale);
    node->addChild(lock);

    // Shake, then burst: shards fly out, a ring expands, the lock pops and fades.
    auto burst = CallFuncExt::create([node, accent, lockScale] {
        if (settingOn("sounds")) FMODAudioEngine::sharedEngine()->playEffect("unlockPath.ogg");
        float s = lockScale / .6f; // relative to a regular node
        for (int k = 0; k < 8; k++) {
            float a = k * 3.14159f / 4.f + .2f;
            auto shard = CCDrawNode::create();
            CCPoint tri[] = { { -2.5f, -2.f }, { 2.5f, -2.f }, { 0.f, 3.5f } };
            shard->drawPolygon(tri, 3, { accent.r / 255.f, accent.g / 255.f, accent.b / 255.f, 1.f }, .4f, { 0.f, 0.f, 0.f, .6f });
            shard->setRotation(-a * 57.3f + 90.f);
            node->addChild(shard);
            shard->runAction(CCSequence::create(
                CCSpawn::create(
                    CCEaseOut::create(CCMoveBy::create(.45f, { std::cos(a) * 30.f * s, std::sin(a) * 30.f * s }), 2.f),
                    CCSequence::create(CCDelayTime::create(.2f), CCScaleTo::create(.25f, 0.f), nullptr),
                    nullptr
                ),
                CCRemoveSelf::create(),
                nullptr
            ));
        }
        auto ring = CCDrawNode::create();
        for (int i = 0; i < 32; i++) {
            float a0 = 6.28318f * i / 32, a1 = 6.28318f * (i + 1) / 32;
            ring->drawSegment({ std::cos(a0) * 10.f, std::sin(a0) * 10.f }, { std::cos(a1) * 10.f, std::sin(a1) * 10.f },
                1.f, { accent.r / 255.f, accent.g / 255.f, accent.b / 255.f, .8f });
        }
        ring->setScale(s);
        node->addChild(ring);
        // Draw nodes can't fade: grow, then vanish.
        ring->runAction(CCSequence::create(CCScaleTo::create(.35f, 2.6f * s), CCRemoveSelf::create(), nullptr));
    });

    lock->runAction(CCSequence::create(
        CCDelayTime::create(delay),
        CCRotateTo::create(.05f, -14.f), CCRotateTo::create(.07f, 14.f),
        CCRotateTo::create(.07f, -10.f), CCRotateTo::create(.07f, 10.f), CCRotateTo::create(.05f, 0.f),
        burst,
        CCSpawn::create(CCScaleTo::create(.25f, lockScale * 1.8f), CCFadeOut::create(.25f), nullptr),
        CCRemoveSelf::create(),
        nullptr
    ));
}

namespace {

// Centripetal Catmull-Rom between p1 and p2 (p0 and p3 shape the tangents): smooth through every
// point, without the loops and overshoot of the uniform kind.
void appendSpline(std::vector<CCPoint>& out, CCPoint p0, CCPoint p1, CCPoint p2, CCPoint p3) {
    auto knot = [](float t, CCPoint a, CCPoint b) { return t + std::max(std::sqrt(a.getDistance(b)), .01f); };
    float t0 = 0.f, t1 = knot(t0, p0, p1), t2 = knot(t1, p1, p2), t3 = knot(t2, p2, p3);
    int steps = std::max(4, static_cast<int>(p1.getDistance(p2) / 5.f));
    for (int s = out.empty() ? 0 : 1; s <= steps; s++) {
        float t = t1 + (t2 - t1) * s / steps;
        auto a1 = p0 * ((t1 - t) / (t1 - t0)) + p1 * ((t - t0) / (t1 - t0));
        auto a2 = p1 * ((t2 - t) / (t2 - t1)) + p2 * ((t - t1) / (t2 - t1));
        auto a3 = p2 * ((t3 - t) / (t3 - t2)) + p3 * ((t - t2) / (t3 - t2));
        auto b1 = a1 * ((t2 - t) / (t2 - t0)) + a2 * ((t - t0) / (t2 - t0));
        auto b2 = a2 * ((t3 - t) / (t3 - t1)) + a3 * ((t - t1) / (t3 - t1));
        out.push_back(b1 * ((t2 - t) / (t2 - t1)) + b2 * ((t - t1) / (t2 - t1)));
    }
}

}

// The road: one smooth curve through the layout's road points, each chapter's stretch drawn on
// its own (traveled or not).
void CampaignMapLayer::drawRoad(CCDrawNode* draw, MapLayout const& layout) {
    auto const& c = getCampaigns()[m_campaign];
    auto const& way = layout.road;
    if (way.size() < 2) return;

    // Ends extended straight out, so the road leaves the first node and enters the last smoothly.
    auto at = [&](int k) {
        if (k < 0) return way[0].first * 2.f - way[1].first;
        if (k >= static_cast<int>(way.size())) return way.back().first * 2.f - way[way.size() - 2].first;
        return way[k].first;
    };
    std::vector<CCPoint> curve;
    for (size_t k = 0; k + 1 < way.size(); k++) {
        appendSpline(curve, at(int(k) - 1), at(int(k)), at(int(k) + 1), at(int(k) + 2));
        bool endOfStretch = way[k + 1].second != way[k].second;
        if (endOfStretch) {
            ui::drawPath(draw, curve, isCleared(c.chapters[way[k].second]), themeFor(c, way[k].second));
            curve.clear();
        }
    }
}

void CampaignMapLayer::build() {
    // The nodes may live in m_world: remove them first, while m_content still exists.
    if (m_nodes) m_nodes->removeFromParent();
    if (m_content) m_content->removeFromParent();
    m_pageNav = nullptr;
    auto const& c = getCampaigns()[m_campaign];
    auto win = CCDirector::get()->getWinSize();
    bool paged = isPaged(c) && m_world;
    auto titleColor = ui::lerpColor(c.theme.primary, { 255, 255, 255 }, .45f);

    m_content = CCNode::create();
    m_content->setID("map"_spr);
    this->addChild(m_content, 1);
    m_nodes = CCNode::create();
    m_nodes->setID("chapters"_spr);
    (paged ? m_world : m_content)->addChild(m_nodes, 1);

    // ---- Header
    auto title = ui::createTitle(c.name, c.theme, 24.f, win.width - 140.f);
    title->setPosition({ win.width / 2, win.height - 20.f });
    title->setColor(titleColor);
    m_content->addChild(title);

    // Toward the chapter goals (every level, except in pool chapters).
    int done = countProgress(c);
    int total = countGoal(c);
    // 210 wide, shorter on narrow screens (16:10, 4:3) so the whole row fits.
    float barW = win.width >= 560.f ? 210.f : std::clamp(win.width - 380.f, 110.f, 210.f);
    auto bar = ui::createProgressBar(barW, total ? float(done) / total : 0.f, c.theme.primary);
    bar->setPosition({ win.width / 2, win.height - 42.f });
    m_content->addChild(bar);

    // Demons beaten and chapters cleared.
    auto countText = barW >= 170.f ? fmt::format("{} / {} demons  -  {}", done, total, journeyText(c)) : fmt::format("{} / {} demons", done, total);
    auto count = CCLabelBMFont::create(countText.c_str(), "bigFont.fnt");
    count->limitLabelWidth(barW - 10.f, .32f, .15f);
    count->setPosition(bar->getPosition());
    m_content->addChild(count);

    // The demons bar is the main thing in the row; mastery is a small chip on its left (a
    // button: dark, thin accent rim, GD's small "i"), stars plain text on its right.
    float rowY = win.height - 42.f;
    float halfBar = bar->getContentWidth() / 2;
    auto pillMenu = CCMenu::create();
    pillMenu->setPosition({ 0.f, 0.f });
    m_content->addChild(pillMenu, 4);

    float chipW = 0.f;
    CCMenuItemSpriteExtra* chipBtn = nullptr;
    if (givesXP(c)) {
        auto mastery = masteryFor(c);
        bool topTier = mastery.tier >= masteryTierCount();
        float chipH = 15.f;
        auto label = CCLabelBMFont::create(mastery.name.c_str(), "goldFont.fnt");
        label->limitLabelWidth(70.f, .36f, .2f);
        if (mastery.tier == 0) label->setColor({ 175, 175, 185 });
        else label->setColor(ui::lerpColor(ui::masteryColor(mastery.tier, c.id), { 255, 255, 255 }, .35f));
        auto pts = CCLabelBMFont::create(
            (topTier ? std::string("Max") : fmt::format("{} / {}", mastery.points, mastery.nextMin)).c_str(), "bigFont.fnt");
        pts->setScale(.22f);
        pts->setColor({ 190, 190, 205 });
        float w = 23.f + label->getScaledContentWidth() + 5.f + pts->getScaledContentWidth() + 4.f + chipH;

        auto chip = CCNode::create();
        chip->setContentSize({ w, chipH });
        auto canvas = CCNode::create();
        canvas->setContentSize({ w + 4.f, chipH + 4.f });
        auto draw = CCDrawNode::create();
        draw->setPosition({ 2.f, 2.f });
        auto pm = [](ccColor3B col, float a) { return ccColor4F { col.r / 255.f * a, col.g / 255.f * a, col.b / 255.f * a, a }; };
        auto rim = ui::lerpColor(c.theme.accent, { 255, 255, 255 }, .1f);
        ui::fillRoundedRect(draw, { -.8f, -.8f, w + 1.6f, chipH + 1.6f }, chipH / 2 + .8f, pm(rim, .75f));
        ui::fillRoundedRect(draw, { 0.f, 0.f, w, chipH }, chipH / 2, pm(ui::lerpColor(c.theme.panel, { 0, 0, 0 }, .85f), 1.f));
        canvas->addChild(draw);
        if (auto plate = ui::bakeSmooth(canvas, canvas->getContentSize())) {
            plate->setPosition({ w / 2, chipH / 2 });
            chip->addChild(plate);
        }
        auto icon = ui::createMasteryIcon(mastery.tier, chipH + 5.f, false, c.id);
        // The widest badges (Altitude's side peaks, Sanctum's wings) fill their whole art: keep
        // them clear of the tier name.
        icon->setPosition({ 9.5f, chipH / 2 });
        chip->addChild(icon);
        label->setAnchorPoint({ 0.f, .5f });
        label->setPosition({ 22.f, chipH / 2 + .5f });
        chip->addChild(label);
        pts->setAnchorPoint({ 0.f, .5f });
        pts->setPosition({ label->getPositionX() + label->getScaledContentWidth() + 5.f, chipH / 2 });
        chip->addChild(pts);
        auto more = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
        more->setScale((chipH - 5.f) / more->getContentHeight());
        more->setPosition({ w - chipH / 2, chipH / 2 });
        chip->addChild(more);

        chipW = w;
        chipBtn = CCMenuItemSpriteExtra::create(chip, this, menu_selector(CampaignMapLayer::onMastery));
        auto btn = chipBtn;
        btn->setPosition({ win.width / 2 - halfBar - 10.f - w / 2, rowY });
        pillMenu->addChild(btn);
    }

    // Campaign stars, right of the bar: star, count, the "?".
    auto starIcon = CCSprite::createWithSpriteFrameName(ui::campaignStarFrame());
    starIcon->setScale(13.f / starIcon->getContentHeight());
    starIcon->setPosition({ win.width / 2 + halfBar + 14.f, rowY });
    m_content->addChild(starIcon);
    auto stars = CCLabelBMFont::create(fmt::format("{} / {}", countStars(c), countLevels(c)).c_str(), "bigFont.fnt");
    stars->setScale(.3f);
    stars->setAnchorPoint({ 0.f, .5f });
    stars->setPosition({ win.width / 2 + halfBar + 23.f, rowY });
    if (countStars(c) == countLevels(c)) stars->setColor(ui::PERFECT_COLOR);
    m_content->addChild(stars);
    auto starHelp = createStarsInfoButton();
    starHelp->setPosition({ stars->getPositionX() + stars->getScaledContentWidth() + 12.f, rowY });
    pillMenu->addChild(starHelp);

    // On a narrow screen the row (chip, bar, stars) can reach under the back arrow: slide it
    // right just enough (still inside the right edge).
    {
        float left = win.width / 2 - halfBar - (chipW > 0.f ? 10.f + chipW : 0.f);
        float right = starHelp->getPositionX() + 10.f;
        float dx = std::max(0.f, 48.f - left);
        dx = std::min(dx, std::max(0.f, win.width - 6.f - right));
        if (dx > 0.f) {
            for (CCNode* n : std::initializer_list<CCNode*> { bar, count, starIcon, stars, starHelp, chipBtn })
                if (n) n->setPositionX(n->getPositionX() + dx);
        }
    }

    // ---- Path and chapter nodes
    auto layout = paged ? layoutPagedMap(c, win) : layoutMap(c, win);
    auto const& points = layout.nodes;
    auto draw = CCDrawNode::create();
    this->drawRoad(draw, layout);
    m_nodes->addChild(draw);

    auto menu = CCMenu::create();
    menu->setPosition({ 0, 0 });
    menu->setID("chapter-menu"_spr);
    m_nodes->addChild(menu, 2);

    auto current = currentChapter(c);
    m_lockSpots.assign(c.chapters.size(), { CCPoint { 0.f, 0.f }, 1.f });
    for (size_t i = 0; i < c.chapters.size(); i++) {
        auto const& ch = c.chapters[i];
        auto const& theme = themeFor(c, i);
        bool unlocked = isUnlocked(c, i);
        bool cleared = isCleared(ch);
        bool isCurrent = i == current;
        bool isFinal = i + 1 == c.chapters.size();
        auto pos = points[i];

        bool finale = ch.finale && isFinal;
        // Pool chapters (tiers) show the face most of their levels have.
        auto face = ui::createFace(ch.goal > 0 ? commonDifficulty(ch) : hardestDifficulty(ch));
        face->setScale(.9f);
        // The goal stays recognisable even while locked.
        if (!unlocked) face->setColor(finale ? ccColor3B { 150, 150, 150 } : ccColor3B { 70, 70, 70 });

        auto base = ui::createNodeBase(
            face, cleared ? ui::NodeState::Cleared : unlocked ? ui::NodeState::Open : ui::NodeState::Locked, theme
        );
        auto baseSize = base->getContentSize();

        if (!unlocked) {
            auto lock = CCSprite::createWithSpriteFrameName("GJ_lock_001.png");
            lock->setScale(finale ? .42f : .6f);
            lock->setPosition(finale ? CCPoint { baseSize.width / 2, 9.f } : CCPoint { baseSize.width / 2, baseSize.height / 2 - 2.f });
            base->addChild(lock, 10);
        }
        else if (cleared) {
            auto check = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
            check->setScale(.7f);
            check->setPosition({ baseSize.width - 6.f, 8.f });
            base->addChild(check, 10);
        }
        // Every level of the chapter starred: a campaign star on the node.
        bool perfect = unlocked && countStars(ch) == static_cast<int>(ch.levels.size());
        if (perfect) {
            auto star = CCSprite::createWithSpriteFrameName(ui::campaignStarFrame());
            star->setScale(16.f / star->getContentHeight());
            star->setPosition({ 6.f, baseSize.height - 6.f });
            base->addChild(star, 10);
        }

        float scale = finale ? 1.f : isFinal ? .9f : .75f;
        base->setScale(scale);
        auto btn = CCMenuItemSpriteExtra::create(base, this, menu_selector(CampaignMapLayer::onChapter));
        btn->setTag(static_cast<int>(i));
        btn->setPosition(pos);
        menu->addChild(btn);
        float radius = baseSize.width * scale / 2;
        {
            // Same spot and size as the lock drawn on locked nodes above.
            CCPoint local = finale ? CCPoint { baseSize.width / 2, 9.f } : CCPoint { baseSize.width / 2, baseSize.height / 2 - 2.f };
            m_lockSpots[i] = { pos + (local - CCPoint { baseSize.width / 2, baseSize.height / 2 }) * scale, (finale ? .42f : .6f) * scale };
        }

        if (finale) {
            // The goal: a static double ring and a crown on top.
            auto ring = ui::createFinaleMarker(theme, radius);
            ring->setPosition(pos);
            m_nodes->addChild(ring, 1);
            auto crown = ui::createGoalCrown(radius * 1.1f);
            crown->setPosition({ pos.x, pos.y + radius + 8.f });
            m_nodes->addChild(crown, 3);
        }

        // Cleared chapters keep a ring: light, or gold when perfect (the goal has its own).
        if (cleared && !finale) {
            auto ring = ui::createClearedRing(theme, radius, perfect);
            ring->setPosition(pos);
            m_nodes->addChild(ring, 1);
        }

        // Marker around the chapter you're on.
        if (isCurrent && unlocked) {
            auto marker = ui::createCurrentMarker(theme);
            marker->setScale(radius / 21.f);
            marker->setPosition(pos);
            m_nodes->addChild(marker, 1);
        }

        // Labels under the node
        float below = radius;
        // Up to 100 wide, less on narrow screens where the nodes sit closer together.
        auto name = ui::createTitle(ch.name, theme, finale ? 15.f : 12.f, finale ? 120.f : std::min(100.f, win.width * .2f));
        name->setPosition({ pos.x, pos.y - below - (finale ? 10.f : 8.f) });
        if (!unlocked) name->setColor(finale ? ui::lerpColor(theme.accent, { 150, 150, 150 }, .5f) : ccColor3B { 140, 140, 140 });
        if (finale && unlocked) name->setColor(theme.accent);
        if (cleared) name->setColor(ui::lerpColor(theme.accent, { 255, 255, 255 }, .3f));
        m_nodes->addChild(name, 3);

        // Second line: progress, then "Cleared" (green) or "Perfect" (gold). The goal is named
        // after its level: it only gets a second line once beaten ("Conquered").
        if (finale && !cleared) continue;
        auto sub = perfect ? std::string(finale ? "Conquered - Perfect" : "Perfect")
            : cleared ? std::string(finale ? "Conquered" : "Cleared")
            : unlocked ? fmt::format("{} / {}", countProgress(ch), chapterGoal(ch)) : ch.goal > 0 ? fmt::format("Goal {}", chapterGoal(ch)) : toRoman(int(i + 1));
        auto progress = CCLabelBMFont::create(sub.c_str(), "goldFont.fnt");
        progress->limitLabelWidth(100.f, .34f, .2f);
        progress->setPosition({ pos.x, pos.y - below - (finale ? 24.f : 20.f) });
        if (!unlocked) progress->setOpacity(150);
        if (cleared) progress->setColor(perfect ? ui::PERFECT_COLOR : ui::CLEARED_COLOR);
        m_nodes->addChild(progress, 3);
    }

    // ---- Quests and the finish line
    auto bottom = CCMenu::create();
    bottom->setPosition({ 0, 0 });
    bottom->setID("bottom-menu"_spr);
    m_content->addChild(bottom, 4);

    // Red notification dot with the number of things ready to claim.
    auto addBadge = [](CCNode* btn, int count) {
        if (count <= 0) return;
        auto badge = ui::createCountBadge(count);
        auto bs = btn->getContentSize();
        badge->setPosition({ bs.width - 5.f, bs.height - 5.f });
        btn->addChild(badge, 10);
        badge->runAction(CCRepeatForever::create(CCSequence::create(
            CCEaseSineInOut::create(CCScaleTo::create(.8f, 1.08f)),
            CCEaseSineInOut::create(CCScaleTo::create(.8f, 1.f)),
            nullptr
        )));
    };

    // Round buttons, no text, a matching pair on Geode's dark purple circle (the mod's entry
    // button base; a fixed color, so they never blend into a campaign's background):
    // quests = GD's gold trophy, Progress = a gold "%" in gjFont39 (one of GD's level-text fonts).
    constexpr float BUTTON_SIZE = 34.f;
    auto makeButton = [&](CCNode* top, SEL_MenuHandler callback, CCPoint pos, int badge) {
        auto spr = CircleButtonSprite::create(top, CircleBaseColor::DarkPurple, CircleBaseSize::Medium);
        spr->setScale(BUTTON_SIZE / spr->getContentHeight());
        auto btn = CCMenuItemSpriteExtra::create(spr, this, callback);
        btn->setPosition(pos);
        bottom->addChild(btn);
        addBadge(btn, badge);
    };
    if (!c.quests.empty()) {
        makeButton(CCSprite::createWithSpriteFrameName("rankIcon_1_001.png"), menu_selector(CampaignMapLayer::onQuests), { 24.f, 24.f }, claimableQuests(c));
    }
    float nextY = 64.f;
    if (totalSteps(c) > 0) {
        auto pct = CCLabelBMFont::create("%", "gjFont39.fnt");
        pct->setColor({ 255, 215, 70 });
        makeButton(pct, menu_selector(CampaignMapLayer::onProgress), { 24.f, nextY }, claimableSteps(c));
        nextY += 40.f;
    }
    // Coins (above Progress): GD's silver coin, when the campaign has coins to claim.
    if (totalCoins(c) > 0) {
        auto coin = CCSprite::createWithSpriteFrameName("usercoin_small01_001.png");
        coin->setScale(1.6f);
        makeButton(coin, menu_selector(CampaignMapLayer::onCoins), { 24.f, nextY }, claimableCoins(c));
    }

    if (paged) this->buildPageNav();
}

// ---- Paged campaigns

void CampaignMapLayer::buildWorld() {
    // Every page is one screen, stacked upward (page 0 at the bottom, the goal's page at the
    // top), under one sky that shifts smoothly from page to page, from night into golden light.
    auto const& c = getCampaigns()[m_campaign];
    auto win = CCDirector::get()->getWinSize();
    m_world = CCNode::create();
    m_world->setID("world"_spr);
    this->addChild(m_world, 0);
    for (size_t p = 0; p < c.pages.size(); p++) {
        auto page = CCNode::create();
        page->setPosition({ 0.f, win.height * p });
        page->setContentSize(win);
        m_world->addChild(page, -1);
        page->addChild(ui::createSkyBand(c, static_cast<float>(p), p + 1.f, win), -2);
        page->addChild(ui::EmberField::create(c.pages[p].theme, 1.4f));
    }
    m_world->addChild(ui::createClimbScenery(c, win), -1); // over the page skies, under the road
    m_world->setPositionY(-win.height * m_page);
    // Darker under the header and along the bottom, fixed on screen.
    auto vignette = CCNode::create();
    ui::kit::addVignette(vignette, win, 170, 90);
    this->addChild(vignette, 0);
}

void CampaignMapLayer::showPage(int page, bool animate) {
    auto const& c = getCampaigns()[m_campaign];
    if (!m_world || c.pages.empty()) return;
    m_page = std::clamp(page, 0, static_cast<int>(c.pages.size()) - 1);
    auto win = CCDirector::get()->getWinSize();
    CCPoint target { 0.f, -win.height * m_page };
    m_world->stopAllActions();
    if (animate) m_world->runAction(CCEaseSineInOut::create(CCMoveTo::create(.6f, target)));
    else m_world->setPosition(target);
    this->buildPageNav();
}

void CampaignMapLayer::buildPageNav() {
    // Under the header: the page's name. Right edge: up and down arrows around a column of dots
    // (top dot = the top page). You can look at locked pages too: the road ahead.
    auto const& c = getCampaigns()[m_campaign];
    if (!m_content || c.pages.empty()) return;
    if (m_pageNav) m_pageNav->removeFromParent();
    auto win = CCDirector::get()->getWinSize();
    auto const& page = c.pages[m_page];
    m_pageNav = CCNode::create();
    m_pageNav->setID("page-nav"_spr);
    m_content->addChild(m_pageNav, 5);

    auto name = ui::createTitle(page.name, page.theme, 13.f, 220.f);
    name->setColor(ui::lerpColor(page.theme.accent, { 255, 255, 255 }, .2f));
    auto sub = CCLabelBMFont::create(page.subtitle.c_str(), "goldFont.fnt");
    sub->setScale(.42f);
    float gap = 8.f;
    float widthAll = name->getScaledContentWidth() + gap + sub->getScaledContentWidth();
    float y = win.height - 62.f;
    name->setAnchorPoint({ 0.f, .5f });
    name->setPosition({ win.width / 2 - widthAll / 2, y });
    sub->setAnchorPoint({ 0.f, .5f });
    sub->setPosition({ name->getPositionX() + name->getScaledContentWidth() + gap, y - 1.f });
    m_pageNav->addChild(name);
    if (!page.subtitle.empty()) m_pageNav->addChild(sub);

    auto menu = CCMenu::create();
    menu->setPosition({ 0, 0 });
    m_pageNav->addChild(menu);
    int count = static_cast<int>(c.pages.size());
    float x = win.width - 22.f;
    float dotGap = 14.f;
    float top = win.height / 2 + dotGap * (count - 1) / 2;
    for (int p = 0; p < count; p++) {
        auto dot = CCSprite::createWithSpriteFrameName(p == m_page ? "gj_navDotBtn_on_001.png" : "gj_navDotBtn_off_001.png");
        dot->setScale(.7f);
        auto btn = CCMenuItemSpriteExtra::create(dot, this, menu_selector(CampaignMapLayer::onPageDot));
        btn->setTag(p);
        btn->setPosition({ x, top - dotGap * (count - 1 - p) });
        menu->addChild(btn);
    }
    auto arrow = [&](bool up, float ay, SEL_MenuHandler fn) {
        auto spr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        spr->setScale(.55f);
        spr->setRotation(up ? 90.f : -90.f); // the sprite points left
        auto btn = CCMenuItemSpriteExtra::create(spr, this, fn);
        btn->setPosition({ x, ay });
        menu->addChild(btn);
    };
    if (m_page + 1 < count) arrow(true, top + 26.f, menu_selector(CampaignMapLayer::onPageUp));
    if (m_page > 0) arrow(false, top - dotGap * (count - 1) - 26.f, menu_selector(CampaignMapLayer::onPageDown));
}

// Next frame: showing a page rebuilds the menu this click is still running in.
void CampaignMapLayer::onPageUp(CCObject*) {
    Ref<CampaignMapLayer> self = this;
    Loader::get()->queueInMainThread([self] { self->showPage(self->m_page + 1, true); });
}

void CampaignMapLayer::onPageDown(CCObject*) {
    Ref<CampaignMapLayer> self = this;
    Loader::get()->queueInMainThread([self] { self->showPage(self->m_page - 1, true); });
}

void CampaignMapLayer::onPageDot(CCObject* sender) {
    Ref<CampaignMapLayer> self = this;
    int page = sender->getTag();
    Loader::get()->queueInMainThread([self, page] { self->showPage(page, true); });
}

void CampaignMapLayer::keyBackClicked() {
    this->onBack(nullptr);
}

void CampaignMapLayer::onBack(CCObject*) {
    CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade);
}

void CampaignMapLayer::onInfo(CCObject*) {
    auto const& c = getCampaigns()[m_campaign];
    if (isPaged(c)) {
        FLAlertLayer::create(
            nullptr,
            c.name.c_str(),
            fmt::format(
                "{}\n\nEach chapter is one <cy>GDDL tier</c>: beat the <cg>goal</c> number of its levels, any you like, "
                "to open the next tier. Use the <cl>arrows</c> on the right to climb the pages. "
                "Tap the <cp>heart</c> on a level to mark a favorite.",
                c.description
            ),
            "OK", nullptr, 340.f
        )->show();
        return;
    }
    FLAlertLayer::create(
        nullptr,
        c.name.c_str(),
        fmt::format(
            "{}\n\n"
            "Finish it for <cg>+{} XP</c>. Beat a level while its chapter is open to earn its <ca>star</c>.\n\n"
            "<ca>Campaign stars</c>, <cg>achievements</c>, <co>checkpoints</c> and <cl>coins</c> raise your <cp>mastery</c> here.",
            c.description, formatNumber(campaignBonusXP(c))
        ),
        "OK", nullptr, 340.f
    )->show();
}

void CampaignMapLayer::onChapter(CCObject* sender) {
    auto index = static_cast<size_t>(sender->getTag());
    if (index >= getCampaigns()[m_campaign].chapters.size()) return;
    CCDirector::get()->pushScene(CCTransitionFade::create(.4f, ChapterLayer::scene(m_campaign, index)));
}

void CampaignMapLayer::onMastery(CCObject*) {
    if (auto popup = MasteryPopup::create(m_campaign)) popup->show();
}

void CampaignMapLayer::onQuests(CCObject*) {
    // Refresh the map (badge, XP) after claiming.
    Ref<CampaignMapLayer> self = this;
    auto popup = QuestsPopup::create(m_campaign, [self] { self->build(); });
    if (popup) popup->show();
}

void CampaignMapLayer::onProgress(CCObject*) {
    Ref<CampaignMapLayer> self = this;
    auto popup = ProgressPopup::create(m_campaign, [self] { self->build(); });
    if (popup) popup->show();
}

void CampaignMapLayer::onCoins(CCObject*) {
    Ref<CampaignMapLayer> self = this;
    auto popup = ProgressPopup::create(m_campaign, [self] { self->build(); }, RewardKind::Coins);
    if (popup) popup->show();
}

}
