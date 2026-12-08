#include "Layers.hpp"
#include <map>
#include "Ui.hpp"
#include "styles/StyleKit.hpp"
#include <random>

using namespace geode::prelude;

namespace ascent {

static Theme const MENU_THEME {
    .primary = { 170, 110, 255 },
    .secondary = { 30, 20, 50 },
    .background = { 55, 35, 95 },
    .backgroundID = 1,
};

static constexpr CCSize CARD_SIZE { 150.f, 200.f };
// Three cards a page on 16:9 and 16:10 (shrunk a little on 16:10 to clear the page arrows), four
// on ultrawide (21:9, about 750 points wide),
// two on narrower screens (4:3, 5:4: about 400-430 points wide).
static size_t cardsPerPage(CCSize win) { return win.width >= 700.f ? 4 : win.width >= 490.f ? 3 : 2; }
static float cardScale(CCSize win, size_t count) {
    float row = CARD_SIZE.width * count + 14.f * (count - 1);
    return std::min(1.f, (win.width - 72.f) / row);
}
// A node shown scaled inside a box of its scaled size (so a menu item gets the right hit area).
static constexpr float BADGE_SCALE = 1.15f;

static CCNode* scaledNode(CCNode* card, float scale) {
    auto box = CCNode::create();
    box->setContentSize(card->getContentSize() * scale);
    box->setAnchorPoint({ .5f, .5f });
    card->setScale(scale);
    card->setPosition(box->getContentSize() / 2);
    box->addChild(card);
    return box;
}

// Over GD's purple backdrop, a few quiet details: faint light rays turning slowly behind the
// header, dark mountain ranges along the bottom (the climb, peeking out around the cards), and a
// soft vignette. Kept faint so the cards stay the main thing.
static CCNode* createMenuBackdrop(CCSize win) {
    auto node = CCNode::create();

    auto rays = CCSprite::createWithSpriteFrameName("shineBurst_001.png");
    rays->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
    rays->setColor({ 200, 150, 255 });
    rays->setOpacity(40);
    rays->setScale(win.width * 1.1f / rays->getContentWidth());
    rays->setPosition({ win.width / 2, win.height + 10.f });
    rays->runAction(CCRepeatForever::create(CCRotateBy::create(90.f, 360.f)));
    node->addChild(rays);
    auto glow = ui::kit::createSoftGlow(150.f, { 170, 110, 255 }, 55);
    glow->setPosition({ win.width / 2, win.height + 10.f });
    node->addChild(glow);

    // Twinkling stars: calm, so they don't fight the cards' own
    // particles (fire, rings, ash, blood).
    std::mt19937 rng(11);
    auto rnd = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); };
    for (int i = 0; i < 40; i++) {
        auto star = ui::createDisc(rnd(.4f, 1.f), { 225, 215, 255 }, 0);
        star->setPosition({ rnd(0.f, win.width), rnd(win.height * .25f, win.height) });
        GLubyte peak = static_cast<GLubyte>(rnd(80.f, 190.f));
        float period = rnd(1.8f, 3.6f);
        star->setOpacity(static_cast<GLubyte>(peak * rnd(.2f, 1.f)));
        ui::kit::runLoopAfter(star, rnd(0.f, 3.f), CCSequence::create(
            CCFadeTo::create(period, peak), CCFadeTo::create(period, static_cast<GLubyte>(peak * .2f)), nullptr));
        node->addChild(star);
    }

    auto range = [&](float height, int peaks, ccColor4F fill, unsigned seed) {
        std::mt19937 r(seed);
        auto rr = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(r); };
        auto canvas = CCNode::create();
        canvas->setContentSize({ win.width, height + 4.f });
        auto draw = CCDrawNode::create();
        std::vector<CCPoint> ridge;
        float step = win.width / peaks;
        for (int i = 0; i <= peaks * 2; i++) {
            float x = i * step / 2 + rr(-step * .12f, step * .12f);
            // Peaks and saddles in turn, higher toward the sides so they show around the cards.
            float edge = std::abs(x / win.width - .5f) * 2.f;
            float lift = height * (.55f + .45f * edge);
            float y = i % 2 ? lift * rr(.75f, 1.f) : lift * rr(.3f, .5f);
            ridge.push_back({ std::clamp(x, 0.f, win.width), y });
        }
        for (size_t i = 0; i + 1 < ridge.size(); i++) {
            float x1 = ridge[i + 1].x + (i + 2 < ridge.size() ? .5f : 0.f);
            CCPoint q[] = { { ridge[i].x, 0.f }, ridge[i], { x1, ridge[i + 1].y }, { x1, 0.f } };
            draw->drawPolygon(q, 4, fill, 0.f, { 0, 0, 0, 0 });
        }
        canvas->addChild(draw);
        if (auto sprite = ui::bakeSmooth(canvas, canvas->getContentSize())) {
            sprite->setAnchorPoint({ .5f, 0.f });
            sprite->setPosition({ win.width / 2, 0.f });
            node->addChild(sprite);
        }
    };
    range(120.f, 6, { .09f, .05f, .16f, .75f }, 5);
    range(78.f, 8, { .04f, .02f, .08f, .9f }, 17);

    ui::kit::addVignette(node, win, 120, 110);
    return node;
}

void openLevels(std::string const& ids) {
    auto search = GJSearchObject::create(SearchType::MapPackOnClick, ids);
    CCDirector::get()->pushScene(CCTransitionFade::create(.5f, LevelBrowserLayer::scene(search)));
}

CampaignSelectLayer* CampaignSelectLayer::create() {
    auto ret = new CampaignSelectLayer();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

CCScene* CampaignSelectLayer::scene() {
    auto scene = CCScene::create();
    scene->addChild(CampaignSelectLayer::create());
    return scene;
}

void CampaignSelectLayer::open() {
    CCDirector::get()->pushScene(CCTransitionFade::create(.5f, CampaignSelectLayer::scene()));
}

bool CampaignSelectLayer::init() {
    if (!CCLayer::init()) return false;
    this->setID("CampaignSelectLayer"_spr);
    auto win = CCDirector::get()->getWinSize();

    this->addChild(ui::createBackground(MENU_THEME), -2);
    this->addChild(createMenuBackdrop(win), -2);

    // Header: the title on the left (next to the back arrow), the rank badge on the right
    // (built in build()), a fading gold line under both.
    // Title in GD's Roman serif (gjFont19, white, tinted gold), tagline in small spaced capitals
    // (gjFont41): epic, like a monument.
    auto title = CCLabelBMFont::create("The Ascent", "gjFont19.fnt");
    title->setAnchorPoint({ 0.f, .5f });
    title->setPosition({ 50.f, win.height - 34.f });
    // Narrower on narrow screens, so the rank badge (it shrinks too) still fits beside it.
    title->limitLabelWidth(std::min(175.f, (win.width - 100.f) * .4f), 1.f, .3f);
    title->setColor({ 255, 205, 92 });
    this->addChild(title);

    auto tagline = CCLabelBMFont::create("ROADMAPS TO LEGENDARY DEMONS", "gjFont41.fnt");
    tagline->setAnchorPoint({ 0.f, .5f });
    tagline->limitLabelWidth(168.f, .5f, .15f);
    tagline->setColor({ 215, 208, 240 });
    tagline->setOpacity(210);
    tagline->setPosition({ 52.f, win.height - 56.f });
    this->addChild(tagline);

    for (int side = -1; side <= 1; side += 2) {
        ccColor3B gold { 240, 190, 75 };
        auto line = CCLayerGradient::create({ gold.r, gold.g, gold.b, 0 }, { gold.r, gold.g, gold.b, 110 }, { side * 1.f, 0.f });
        float w = (win.width - 40.f) / 2;
        line->setContentSize({ w, 1.f });
        line->setPosition({ side < 0 ? 20.f : win.width / 2, win.height - 74.f });
        this->addChild(line);
    }
    auto gem = CCSprite::createWithSpriteFrameName("checkpoint_01_shine_001.png");
    gem->setScale(7.f / gem->getContentHeight());
    gem->setColor({ 240, 190, 75 });
    gem->setPosition({ win.width / 2, win.height - 74.f });
    this->addChild(gem);

    auto menu = CCMenu::create();
    menu->setPosition({ 0, 0 });
    menu->setID("nav-menu"_spr);
    this->addChild(menu, 5);

    auto back = CCMenuItemSpriteExtra::create(
        CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"), this, menu_selector(CampaignSelectLayer::onBack)
    );
    back->setPosition({ 25.f, win.height - 25.f });
    menu->addChild(back);

    auto info = CCMenuItemSpriteExtra::create(
        CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png"), this, menu_selector(CampaignSelectLayer::onInfo)
    );
    info->setPosition({ win.width - 22.f, 22.f });
    menu->addChild(info);

    this->setKeypadEnabled(true);
    // The content is built in onEnter (before the first draw), so it refreshes on every return.
    return true;
}

void CampaignSelectLayer::onEnter() {
    CCLayer::onEnter();
    // Progress may have changed while playing. Remember GD's best % so steps survive a deleted level.
    syncBestPercents();
    this->build();
}

void CampaignSelectLayer::onEnterTransitionDidFinish() {
    CCLayer::onEnterTransitionDidFinish();
}

void CampaignSelectLayer::build() {
    if (m_content) m_content->removeFromParent();
    auto win = CCDirector::get()->getWinSize();

    m_content = CCMenu::create();
    m_content->setPosition({ 0, 0 });
    m_content->setID("cards-menu"_spr);
    this->addChild(m_content, 2);

    // Rank badge (tap for the profile)
    // Up to BADGE_SCALE, less when the screen is narrow (between the title and the right edge).
    float titleRight = 50.f + std::min(175.f, (win.width - 100.f) * .4f) + 10.f;
    float badgeScale = std::min(BADGE_SCALE, (win.width - 22.f - titleRight) / 236.f);
    auto badgeBtn = CCMenuItemSpriteExtra::create(scaledNode(this->createRankBadge(), badgeScale), this, menu_selector(CampaignSelectLayer::onRank));
    badgeBtn->m_scaleMultiplier = 1.08f;
    badgeBtn->setPosition({ win.width - 22.f - badgeBtn->getContentWidth() / 2, win.height - 42.f });
    m_content->addChild(badgeBtn);

    // Cards, three per page (two on narrow screens; campaigns are ordered by how hard their goal is), then a "Coming
    // Soon" card for the roads still to come.
    auto const& campaigns = getCampaigns();
    size_t slots = campaigns.empty() ? 0 : campaigns.size() + 1;
    size_t perPage = cardsPerPage(win);
    float scale = cardScale(win, perPage);
    int pages = std::max(1, static_cast<int>((slots + perPage - 1) / perPage));
    m_page = std::clamp(m_page, 0, pages - 1);
    size_t first = static_cast<size_t>(m_page) * perPage;
    size_t last = std::min(slots, first + perPage);

    std::vector<CCNode*> cards;
    for (size_t i = first; i < last; i++) {
        if (i == campaigns.size()) {
            auto btn = CCMenuItemSpriteExtra::create(scaledNode(this->createComingSoonCard(), scale), this, menu_selector(CampaignSelectLayer::onComingSoon));
            btn->m_scaleMultiplier = 1.05f;
            cards.push_back(btn);
            continue;
        }
        auto card = isPaged(campaigns[i]) ? this->createClimbCard(i) : this->createCard(i);
        auto btn = CCMenuItemSpriteExtra::create(scaledNode(card, scale), this, menu_selector(CampaignSelectLayer::onCampaign));
        btn->setTag(static_cast<int>(i));
        btn->m_scaleMultiplier = 1.05f;
        cards.push_back(btn);
    }

    float spacing = (CARD_SIZE.width + 14.f) * scale;
    float startX = win.width / 2 - spacing * (cards.size() - 1) / 2;
    float cardY = win.height / 2 - 38.f;
    for (size_t i = 0; i < cards.size(); i++) {
        cards[i]->setPosition({ startX + spacing * i, cardY });
        m_content->addChild(cards[i]);
    }

    if (pages > 1) {
        for (int dir = -1; dir <= 1; dir += 2) {
            int target = m_page + dir;
            if (target < 0 || target >= pages) continue;
            auto spr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
            spr->setScale(.6f);
            spr->setFlipX(dir > 0);
            auto arrow = CCMenuItemSpriteExtra::create(spr, this, menu_selector(CampaignSelectLayer::onPage));
            arrow->setTag(target);
            arrow->setPosition({ dir < 0 ? 18.f : win.width - 18.f, cardY });
            m_content->addChild(arrow);
        }
        // Page dots under the cards (GD's own, tap one to jump to that page).
        for (int i = 0; i < pages; i++) {
            auto spr = CCSprite::createWithSpriteFrameName(i == m_page ? "gj_navDotBtn_on_001.png" : "gj_navDotBtn_off_001.png");
            spr->setScale(.55f);
            auto dot = CCMenuItemSpriteExtra::create(spr, this, menu_selector(CampaignSelectLayer::onPage));
            dot->setTag(i);
            dot->setPosition({ win.width / 2 + (i - (pages - 1) / 2.f) * 15.f, 11.f });
            m_content->addChild(dot);
        }
    }

    if (campaigns.empty()) {
        auto err = CCLabelBMFont::create("No campaigns could be loaded.\nCheck the logs.", "bigFont.fnt");
        err->setScale(.4f);
        err->setPosition({ win.width / 2, 30.f });
        err->setColor({ 255, 90, 90 });
        m_content->addChild(err);
    }
}

CCNode* CampaignSelectLayer::createRankBadge() {
    auto rank = rankFor(totalXP());
    CCSize size { 236.f, 46.f };
    auto node = CCNode::create();
    node->setContentSize(size);
    node->setAnchorPoint({ .5f, .5f });

    // A dark plate with a thin rim in the league color and GD's small "i" by the bar, like the
    // mastery chip on the map: it reads as something to tap (it opens the profile).
    auto tierColor = ui::titleColor(titleIndex(rank.rank));
    {
        CCSize plate { size.width - 14.f, size.height - 8.f };
        auto canvas = CCNode::create();
        canvas->setContentSize({ plate.width + 4.f, plate.height + 4.f });
        auto draw = CCDrawNode::create();
        draw->setPosition({ 2.f, 2.f });
        auto pm = [](ccColor3B col, float a) { return ccColor4F { col.r / 255.f * a, col.g / 255.f * a, col.b / 255.f * a, a }; };
        ui::fillRoundedRect(draw, { -1.f, -1.f, plate.width + 2.f, plate.height + 2.f }, 9.f, pm(ui::lerpColor(tierColor, { 255, 255, 255 }, .1f), .8f));
        ui::fillRoundedRect(draw, { 0.f, 0.f, plate.width, plate.height }, 8.f, pm({ 10, 8, 20 }, .88f));
        canvas->addChild(draw);
        if (auto bg = ui::bakeSmooth(canvas, canvas->getContentSize())) {
            bg->setPosition({ size.width / 2 + 7.f, size.height / 2 });
            node->addChild(bg);
        }
    }

    // The rank emblem (it grows ornaments with each title), overlapping the panel's left edge.
    auto emblem = ui::createRankEmblem(rank.rank, 20.f);
    emblem->setPosition({ 24.f, size.height / 2 });
    node->addChild(emblem);

    float left = 54.f;
    auto title = CCLabelBMFont::create(rank.title.c_str(), "goldFont.fnt");
    title->setAnchorPoint({ 0.f, .5f });
    title->limitLabelWidth(110.f, .6f, .2f);
    title->setPosition({ left, size.height / 2 + 9.f });
    title->setColor(ui::lerpColor(tierColor, { 255, 255, 255 }, .25f));
    node->addChild(title);

    // New medals waiting in the profile.
    if (int fresh = unseenMedals(); fresh > 0) {
        auto badge = ui::createCountBadge(fresh);
        badge->setPosition({ size.width - 2.f, size.height - 4.f });
        node->addChild(badge, 5);
    }

    auto rankLabel = CCLabelBMFont::create(fmt::format("RANK {}", rank.rank).c_str(), "bigFont.fnt");
    rankLabel->setScale(.25f);
    rankLabel->setAnchorPoint({ 1.f, .5f });
    rankLabel->setOpacity(160);
    rankLabel->setPosition({ size.width - 10.f, size.height / 2 + 9.f });
    node->addChild(rankLabel);

    float barW = size.width - left - 26.f;
    auto more = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
    more->setScale(11.f / more->getContentHeight());
    more->setPosition({ size.width - 12.f, size.height / 2 - 8.f });
    node->addChild(more);
    auto bar = ui::createProgressBar(barW, float(rank.xpIntoRank) / rank.xpForNext, tierColor);
    bar->setPosition({ left + barW / 2, size.height / 2 - 8.f });
    node->addChild(bar);

    auto xp = CCLabelBMFont::create(
        (rank.maxed ? std::string("Top rank") : fmt::format("{} / {} XP", formatNumber(rank.xpIntoRank), formatNumber(rank.xpForNext))).c_str(), "bigFont.fnt"
    );
    xp->setScale(.22f);
    xp->setPosition(bar->getPosition());
    node->addChild(xp);
    return node;
}

// A campaign's own pre-drawn card frame (tools/make-card-<id>.ps1 -> resources/card-<id>.png),
// or null when it has none (then the card is GD's rounded square in its colors). The art is the
// card plus its 2-point rim (154 x 204 points) with the banner window cut out: it goes over the
// banner, under the live content.
static CCSprite* createCardArt(std::string const& id) {
    static std::map<std::string, bool> known;
    auto file = fmt::format("card-{}.png", id);
    auto it = known.find(id);
    if (it == known.end()) {
        auto files = CCFileUtils::get();
        auto full = files->fullPathForFilename(fmt::format("{}/{}", Mod::get()->getID(), file).c_str(), false);
        it = known.emplace(id, files->isFileExist(full)).first;
    }
    if (!it->second) return nullptr;
    auto name = fmt::format("{}/{}", Mod::get()->getID(), file);
    auto tex = CCTextureCache::get()->addImage(name.c_str(), false);
    if (!tex) return nullptr;
    tex->setAntiAliasTexParameters();
    return CCSprite::createWithTexture(tex);
}

CCNode* CampaignSelectLayer::createCard(size_t index) {
    auto const& c = getCampaigns()[index];
    // A finished campaign shows it: a gold-touched rim (full gold with every star), a crown on
    // the goal, "Conquered!".
    bool finished = currentChapter(c) >= c.chapters.size();
    bool allStars = countStars(c) == countLevels(c);
    auto size = CARD_SIZE;
    auto card = CCNode::create();
    card->setContentSize(size);
    card->setAnchorPoint({ .5f, .5f });

    // A campaign with its own pre-drawn frame (rim, body, banner frame) uses it; the others get a
    // rounded card in the campaign's color, a thin rim around a dark body.
    auto art = createCardArt(c.id);
    if (!art) {
        auto rim = CCScale9Sprite::create("square02b_001.png", { 0, 0, 80, 80 });
        rim->setContentSize(size + CCSize { 4.f, 4.f });
        rim->setPosition(size / 2);
        rim->setColor(finished && allStars ? ui::PERFECT_COLOR
            : finished ? ui::lerpColor(c.theme.primary, ui::PERFECT_COLOR, .5f)
            : ui::lerpColor(c.theme.primary, { 0, 0, 0 }, .2f));
        card->addChild(rim);

        auto body = CCScale9Sprite::create("square02b_001.png", { 0, 0, 80, 80 });
        body->setContentSize(size);
        body->setPosition(size / 2);
        body->setColor(ui::lerpColor(c.theme.panel, { 0, 0, 0 }, .78f));
        card->addChild(body);
    }

    // Banner at the top: the campaign's world (background, glow, decor), clipped to the card.
    constexpr float INSET = 4.f;
    CCSize bannerSize { size.width - INSET * 2, 104.f };
    CCPoint bannerPos { INSET, size.height - INSET - bannerSize.height };
    card->addChild(this->createBanner(c.theme, bannerSize, bannerPos));
    if (art) {
        art->setScale((size.width + 4.f) / std::max(art->getContentWidth(), 1.f));
        art->setPosition(size / 2);
        card->addChild(art);
    }


    auto name = ui::createTitle(c.name, c.theme, 16.f, bannerSize.width - 14.f);
    name->setPosition({ size.width / 2, bannerPos.y + bannerSize.height - 12.f });
    name->setColor(ui::lerpColor(c.theme.primary, { 255, 255, 255 }, .55f));
    card->addChild(name);

    auto const& goal = goalLevel(c);
    auto face = ui::createFace(goal.difficulty);
    face->setPosition({ size.width / 2, bannerPos.y + 44.f });
    face->setScale(1.25f);
    card->addChild(face);
    if (finished) {
        auto crown = ui::createCrown(24.f);
        crown->setPosition({ size.width / 2, bannerPos.y + 72.f });
        card->addChild(crown);
    }

    // Goal first: the card is the road to one level.
    auto roadTo = CCLabelBMFont::create("ROAD TO", "bigFont.fnt");
    roadTo->setScale(.26f);
    roadTo->setOpacity(150);
    roadTo->setPosition({ size.width / 2, 81.f });
    card->addChild(roadTo);

    auto goalName = CCLabelBMFont::create(goal.name.c_str(), "goldFont.fnt");
    goalName->limitLabelWidth(size.width - 16.f, .62f, .2f);
    goalName->setPosition({ size.width / 2, 67.5f });
    card->addChild(goalName);


    // Toward the chapter goals (every level, except in pool chapters).
    int done = countProgress(c);
    int total = countGoal(c);
    auto bar = ui::createProgressBar(size.width - 24.f, total ? float(done) / total : 0.f, c.theme.primary);
    bar->setPosition({ size.width / 2, 49.f });
    card->addChild(bar);

    auto count = CCLabelBMFont::create(fmt::format("{} / {} demons", done, total).c_str(), "bigFont.fnt");
    count->setScale(.26f);
    count->setPosition(bar->getPosition());
    card->addChild(count);

    // Chapters cleared, then stars.
    // Kept small and neutral so the goal name stays the headline (the demon bar already shows
    // the progress); "Conquered!" keeps its green.
    auto journey = CCLabelBMFont::create(finished ? "Conquered!" : journeyText(c).c_str(), "bigFont.fnt");
    journey->setScale(finished ? .3f : .24f);
    // Pre-drawn frames have a footer plate up to y 25: centered between it and the bar there.
    journey->setPosition({ size.width / 2, art ? 35.5f : 30.f });
    journey->setColor(finished ? ui::CLEARED_COLOR : ccColor3B { 185, 185, 200 });
    card->addChild(journey);
    if (finished) {
        // GD's green check on the top-left corner (the claim badge sits top-right), so a finished
        // road reads at a glance.
        auto check = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
        check->setScale(20.f / check->getContentHeight());
        check->setPosition({ 3.f, size.height - 3.f });
        card->addChild(check, 20);
    }

    auto stars = CCLabelBMFont::create(fmt::format("{} / {}", countStars(c), countLevels(c)).c_str(), "bigFont.fnt");
    stars->setScale(.28f);
    if (allStars) stars->setColor(ui::PERFECT_COLOR);
    auto star = CCSprite::createWithSpriteFrameName(ui::campaignStarFrame());
    star->setScale(11.f / star->getContentHeight());
    float rowWidth = 11.f + 4.f + stars->getScaledContentWidth();
    // Count first, then the star: centered, or on the right with the mastery tier on the left.
    float rowX = (size.width - rowWidth) / 2;
    if (givesXP(c)) {
        // The campaign's own mastery badge, big enough to show its shape (at 13 the dark
        // unranked art reads as a smudge), over a soft glow in the campaign's color so even the
        // unranked shape stands out from the dark body.
        auto mastery = masteryFor(c);
        auto glowColor = mastery.tier == 0 ? c.theme.primary : ui::masteryColor(mastery.tier, c.id);
        auto glow = ui::kit::createSoftGlow(13.f, glowColor, mastery.tier == 0 ? 70 : 120);
        glow->setPosition({ 17.f, 14.f });
        card->addChild(glow);
        auto icon = ui::createMasteryIcon(mastery.tier, 20.f, false, c.id);
        icon->setPosition({ 17.f, 14.f });
        card->addChild(icon);
        // Unranked: plain grey text (gold would read as an achievement); from the first
        // tier, the tier's own color, like the map chip.
        CCLabelBMFont* tierName;
        if (mastery.tier == 0) {
            tierName = CCLabelBMFont::create(mastery.name.c_str(), "bigFont.fnt");
            tierName->limitLabelWidth(size.width / 2 - 26.f, .3f, .15f);
            tierName->setColor({ 150, 150, 165 });
        }
        else {
            tierName = CCLabelBMFont::create(mastery.name.c_str(), "goldFont.fnt");
            tierName->limitLabelWidth(size.width / 2 - 26.f, .42f, .2f);
            tierName->setColor(ui::lerpColor(ui::masteryColor(mastery.tier, c.id), { 255, 255, 255 }, .35f));
        }
        tierName->setAnchorPoint({ 0.f, .5f });
        tierName->setPosition({ 30.f, 12.f });
        card->addChild(tierName);
        rowX = size.width - 10.f - rowWidth;
    }
    stars->setAnchorPoint({ 0.f, .5f });
    stars->setPosition({ rowX, 12.f });
    card->addChild(stars);
    star->setPosition({ stars->getPositionX() + stars->getScaledContentWidth() + 4.f + 5.5f, 12.f });
    card->addChild(star);

    // Quests and steps ready to claim: little red dot on the corner.
    if (int ready = claimableQuests(c) + claimableSteps(c) + claimableCoins(c); ready > 0) {
        auto badge = ui::createCountBadge(ready);
        badge->setPosition({ size.width - 4.f, size.height - 4.f });
        card->addChild(badge, 5);
    }

    return card;
}

// The Long Climb is a different kind of campaign, and its card is built differently: a double
// gold frame around its whole sky (blue at the bottom, crimson at the top, like its map), and
// instead of one goal, a ladder of its pages from easy to extreme with your progress on each.
CCNode* CampaignSelectLayer::createClimbCard(size_t index) {
    auto const& c = getCampaigns()[index];
    ccColor3B const GOLD { 240, 190, 75 };
    ccColor3B const GOLD_DARK { 150, 105, 35 };
    bool finished = currentChapter(c) >= c.chapters.size();
    auto size = CARD_SIZE;
    auto card = CCNode::create();
    card->setContentSize(size);
    card->setAnchorPoint({ .5f, .5f });

    // Frame: gold rim, a dark band, a thin darker gold line, then the sky.
    auto layer = [&](float inset, ccColor3B color) {
        auto s = CCScale9Sprite::create("square02b_001.png", { 0, 0, 80, 80 });
        s->setContentSize(size + CCSize { -inset * 2, -inset * 2 });
        s->setPosition(size / 2);
        s->setColor(color);
        card->addChild(s);
    };
    layer(-2.f, finished ? ui::PERFECT_COLOR : GOLD);
    layer(0.f, { 14, 10, 24 });
    layer(4.f, GOLD_DARK);
    layer(5.f, { 10, 8, 20 });

    CCSize skySize { size.width - 12.f, size.height - 12.f };
    auto stencil = CCDrawNode::create();
    ui::fillRoundedRect(stencil, { 0.f, 0.f, skySize.width, skySize.height }, 6.f, { 1.f, 1.f, 1.f, 1.f });
    auto clip = CCClippingNode::create(stencil);
    clip->setContentSize(skySize);
    clip->setPosition({ 6.f, 6.f });
    clip->addChild(ui::createSkyBand(c, 0.f, static_cast<float>(c.pages.size()), skySize));
    auto shade = CCLayerColor::create({ 0, 0, 0, 70 }, skySize.width, skySize.height);
    clip->addChild(shade);
    card->addChild(clip);

    // Gold beads in the corners.
    for (float x : { 6.f, size.width - 6.f }) {
        for (float y : { 6.f, size.height - 6.f }) {
            auto bead = ui::createDisc(3.f, GOLD);
            bead->setPosition({ x, y });
            card->addChild(bead);
        }
    }

    auto title = CCLabelBMFont::create(c.name.c_str(), "goldFont.fnt");
    title->limitLabelWidth(size.width - 24.f, .62f, .3f);
    title->setPosition({ size.width / 2, size.height - 20.f });
    card->addChild(title);
    auto caption = CCLabelBMFont::create("EVERY TIER, ONE BY ONE", "bigFont.fnt");
    caption->setScale(.2f);
    caption->setOpacity(170);
    caption->setPosition({ size.width / 2, size.height - 33.f });
    card->addChild(caption);

    // The ladder: one face per page, bottom to top, joined by gold dots. Left: beaten toward the
    // page's goals. Right: the page. The page you're on gets a turning gold ring.
    static constexpr std::array<char const*, 5> FACES = { "easy", "medium", "hard", "insane", "extreme" };
    size_t pages = c.pages.size();
    size_t current = finished ? pages : c.chapters[std::min(currentChapter(c), c.chapters.size() - 1)].page;
    float bottom = 46.f, top = size.height - 52.f;
    float step = pages > 1 ? (top - bottom) / (pages - 1) : 0.f;
    float cx = size.width / 2;
    for (size_t p = 0; p < pages; p++) {
        float y = bottom + step * p;
        int done = 0, goal = 0;
        size_t firstChapter = c.chapters.size();
        for (size_t i = 0; i < c.chapters.size(); i++) {
            if (c.chapters[i].page != p) continue;
            done += countProgress(c.chapters[i]);
            goal += chapterGoal(c.chapters[i]);
            firstChapter = std::min(firstChapter, i);
        }
        bool open = firstChapter < c.chapters.size() && isUnlocked(c, firstChapter);
        bool complete = goal > 0 && done >= goal;

        if (p + 1 < pages) {
            for (int k = 1; k <= 3; k++) {
                auto dot = ui::createDisc(1.3f, p < current ? GOLD : ccColor3B { 150, 150, 170 }, p < current ? 255 : 130);
                dot->setPosition({ cx, y + step * k / 4.f });
                card->addChild(dot);
            }
        }
        auto face = ui::createFace(FACES[std::min(p, FACES.size() - 1)]);
        face->setScale(.55f);
        face->setPosition({ cx, y });
        if (!open) face->setColor({ 70, 70, 80 });
        card->addChild(face);
        if (p == current) {
            auto ring = ui::kit::createDashRing(13.f, ui::kit::c4(GOLD, .9f));
            ring->setPosition({ cx, y });
            card->addChild(ring);
        }
        if (finished && p + 1 == pages) {
            auto crown = ui::createCrown(16.f);
            crown->setPosition({ cx, y + 15.f });
            card->addChild(crown);
        }

        auto name = c.pages[p].name;
        if (auto pos = name.find(" Demons"); pos != std::string::npos) name.erase(pos);
        auto right = CCLabelBMFont::create(name.c_str(), "bigFont.fnt");
        right->limitLabelWidth(46.f, .24f, .12f);
        right->setAnchorPoint({ 0.f, .5f });
        right->setPosition({ cx + 16.f, y });
        right->setColor(open ? ui::lerpColor(c.pages[p].theme.accent, { 255, 255, 255 }, .3f) : ccColor3B { 120, 120, 135 });
        card->addChild(right);

        auto left = CCLabelBMFont::create(fmt::format("{} / {}", done, goal).c_str(), "bigFont.fnt");
        left->limitLabelWidth(44.f, .24f, .12f);
        left->setAnchorPoint({ 1.f, .5f });
        left->setPosition({ cx - 16.f, y });
        left->setColor(complete ? ui::CLEARED_COLOR : open ? ccColor3B { 255, 255, 255 } : ccColor3B { 120, 120, 135 });
        card->addChild(left);
    }

    // Bottom: all of it, then stars.
    int done = countProgress(c);
    int total = countGoal(c);
    auto bar = ui::createProgressBar(size.width - 28.f, total ? float(done) / total : 0.f, GOLD);
    bar->setPosition({ size.width / 2, 26.f });
    card->addChild(bar);
    auto count = CCLabelBMFont::create(fmt::format("{} / {} demons", done, total).c_str(), "bigFont.fnt");
    count->setScale(.26f);
    count->setPosition(bar->getPosition());
    card->addChild(count);
    bool allStars = countStars(c) == countLevels(c);
    auto stars = CCLabelBMFont::create(fmt::format("{} / {}", countStars(c), countLevels(c)).c_str(), "bigFont.fnt");
    stars->setScale(.24f);
    if (allStars) stars->setColor(ui::PERFECT_COLOR);
    auto star = CCSprite::createWithSpriteFrameName(ui::campaignStarFrame());
    star->setScale(9.f / star->getContentHeight());
    float rowWidth = 9.f + 4.f + stars->getScaledContentWidth();
    stars->setAnchorPoint({ 0.f, .5f });
    stars->setPosition({ (size.width - rowWidth) / 2, 13.f });
    card->addChild(stars);
    star->setPosition({ stars->getPositionX() + stars->getScaledContentWidth() + 4.f + 4.5f, 13.f });
    card->addChild(star);
    return card;
}

// The "Coming Soon" card hints at the shelved Long Climb: its card, veiled. The same double gold
// frame around the climb's sky (night blue at the bottom to gold at the top), dimmed, and the
// ladder of its five difficulties as dark silhouettes, with a glowing "?" on the extreme at
// the top. No progress, no name: just "Every tier, one by one".
CCNode* CampaignSelectLayer::createComingSoonCard() {
    // Built like a road card, so the row looks alike: its own pre-drawn frame (card-soon.png, gold
    // and night), the shelved climb's sky in the banner with the extreme veiled as its goal,
    // "ROAD TO ???", the five tiers it will climb instead of a bar, and "COMING SOON" in the footer.
    ccColor3B const GOLD { 220, 175, 85 };
    auto size = CARD_SIZE;
    auto card = CCNode::create();
    card->setContentSize(size);
    card->setAnchorPoint({ .5f, .5f });

    auto art = createCardArt("soon");
    if (!art) {
        auto rim = CCScale9Sprite::create("square02b_001.png", { 0, 0, 80, 80 });
        rim->setContentSize(size + CCSize { 4.f, 4.f });
        rim->setPosition(size / 2);
        rim->setColor({ 160, 120, 50 });
        card->addChild(rim);
        auto body = CCScale9Sprite::create("square02b_001.png", { 0, 0, 80, 80 });
        body->setContentSize(size);
        body->setPosition(size / 2);
        body->setColor({ 18, 14, 34 });
        card->addChild(body);
    }

    // The banner: the climb's sky (from its page colors, since the campaign isn't loaded while
    // shelved) under a dark veil, lighter toward the light at the top.
    constexpr float INSET = 4.f;
    CCSize bannerSize { size.width - INSET * 2, 104.f };
    CCPoint bannerPos { INSET, size.height - INSET - bannerSize.height };
    Campaign sky;
    for (ccColor3B bg : { ccColor3B { 10, 16, 38 }, ccColor3B { 22, 24, 66 }, ccColor3B { 50, 32, 92 },
                          ccColor3B { 100, 52, 100 }, ccColor3B { 140, 96, 52 } }) {
        Page page;
        page.theme.background = bg;
        sky.pages.push_back(page);
    }
    auto stencil = CCDrawNode::create();
    ui::fillRoundedRect(stencil, { 0.f, 0.f, bannerSize.width, bannerSize.height }, 7.f, { 1.f, 1.f, 1.f, 1.f });
    auto clip = CCClippingNode::create(stencil);
    clip->setContentSize(bannerSize);
    clip->setPosition(bannerPos);
    clip->addChild(ui::createSkyBand(sky, 0.f, 5.f, bannerSize));
    auto veil = CCLayerGradient::create({ 0, 0, 0, 60 }, { 0, 0, 0, 150 }); // top color first
    veil->setContentSize(bannerSize);
    clip->addChild(veil);
    card->addChild(clip);
    if (art) {
        art->setScale((size.width + 4.f) / std::max(art->getContentWidth(), 1.f));
        art->setPosition(size / 2);
        card->addChild(art);
    }

    auto title = CCLabelBMFont::create("Coming Soon", "goldFont.fnt");
    title->limitLabelWidth(bannerSize.width - 14.f, .62f, .3f);
    title->setPosition({ size.width / 2, bannerPos.y + bannerSize.height - 12.f });
    card->addChild(title);
    auto caption = CCLabelBMFont::create("EVERY TIER, ONE BY ONE", "bigFont.fnt");
    caption->setScale(.2f);
    caption->setOpacity(170);
    caption->setPosition({ size.width / 2, bannerPos.y + bannerSize.height - 25.f });
    card->addChild(caption);

    // The goal, veiled: the extreme as a dark silhouette in a breathing gold glow, with a "?".
    float goalY = bannerPos.y + 40.f;
    auto glow = ui::kit::createSoftGlow(30.f, GOLD, 110);
    glow->setPosition({ size.width / 2, goalY });
    glow->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineInOut::create(CCScaleTo::create(1.6f, 1.15f)),
        CCEaseSineInOut::create(CCScaleTo::create(1.6f, 1.f)),
        nullptr
    )));
    card->addChild(glow);
    auto face = ui::createFace("extreme");
    face->setScale(1.1f);
    face->setColor({ 34, 26, 30 });
    face->setPosition({ size.width / 2, goalY });
    card->addChild(face);
    auto mark = CCLabelBMFont::create("?", "goldFont.fnt");
    mark->setScale(.8f);
    mark->setPosition({ size.width / 2, goalY - 1.f });
    card->addChild(mark);

    auto roadTo = CCLabelBMFont::create("ROAD TO", "bigFont.fnt");
    roadTo->setScale(.26f);
    roadTo->setOpacity(150);
    roadTo->setPosition({ size.width / 2, 81.f });
    card->addChild(roadTo);
    auto goalName = CCLabelBMFont::create("???", "goldFont.fnt");
    goalName->setScale(.62f);
    goalName->setPosition({ size.width / 2, 67.5f });
    card->addChild(goalName);

    // Where the road cards have their bar: the five tiers in the dark, easy to extreme, joined by dots.
    static constexpr std::array<char const*, 5> FACES = { "easy", "medium", "hard", "insane", "extreme" };
    float x0 = 27.f, step = 24.f, rowY = 49.f;
    for (size_t p = 0; p < FACES.size(); p++) {
        float x = x0 + step * p;
        if (p + 1 < FACES.size()) {
            for (int k = 1; k <= 2; k++) {
                auto dot = ui::createDisc(.9f, { 150, 150, 170 }, 110);
                dot->setPosition({ x + step * k / 3.f, rowY });
                card->addChild(dot);
            }
        }
        auto tier = ui::createFace(FACES[p]);
        tier->setScale(.42f);
        tier->setColor({ 44, 40, 60 });
        tier->setPosition({ x, rowY });
        card->addChild(tier);
        auto q = CCLabelBMFont::create("?", "goldFont.fnt");
        q->setScale(.26f);
        q->setOpacity(130);
        q->setPosition({ x, rowY - .5f });
        card->addChild(q);
    }

    auto line = CCLabelBMFont::create("A climb through every tier", "bigFont.fnt");
    line->limitLabelWidth(size.width - 30.f, .24f, .15f);
    line->setColor({ 185, 185, 200 });
    line->setPosition({ size.width / 2, art ? 35.5f : 30.f });
    card->addChild(line);
    auto soon = CCLabelBMFont::create("COMING SOON", "bigFont.fnt");
    soon->setScale(.3f);
    soon->setColor(GOLD);
    soon->setPosition({ size.width / 2, 13.f });
    card->addChild(soon);
    return card;
}


void CampaignSelectLayer::onComingSoon(CCObject*) {
    FLAlertLayer::create(
        "Coming Soon",
        "A different kind of road: <cy>a climb through every tier</c>, from your first easy demon to your first extreme.",
        "OK"
    )->show();
}

CCNode* CampaignSelectLayer::createBanner(Theme const& theme, CCSize size, CCPoint pos) {
    auto stencil = CCDrawNode::create();
    ui::fillRoundedRect(stencil, { 0.f, 0.f, size.width, size.height }, 7.f, { 1.f, 1.f, 1.f, 1.f });
    auto clip = CCClippingNode::create(stencil);
    clip->setContentSize(size);
    clip->setPosition(pos);

    auto name = fmt::format("game_bg_{:02}_001.png", theme.backgroundID);
    if (auto bg = CCSprite::create(name.c_str())) {
        bg->setScale(std::max(size.width / bg->getContentWidth(), size.height / bg->getContentHeight()));
        bg->setPosition(size / 2);
        bg->setColor(theme.background);
        clip->addChild(bg);
    }
    // Darker towards the bottom so the labels read; the campaign's glow on the side it heads to.
    auto shade = CCLayerGradient::create({ 0, 0, 0, 50 }, { 0, 0, 0, 160 });
    shade->setContentSize(size);
    clip->addChild(shade);
    auto p = theme.primary;
    auto glow = theme.ascending
        ? CCLayerGradient::create({ p.r, p.g, p.b, 80 }, { p.r, p.g, p.b, 0 })
        : CCLayerGradient::create({ p.r, p.g, p.b, 0 }, { p.r, p.g, p.b, 80 });
    glow->setContentSize({ size.width, size.height * .6f });
    glow->setPosition({ 0.f, theme.ascending ? size.height * .4f : 0.f });
    clip->addChild(glow);
    clip->addChild(ui::createCardDecor(theme, size));

    // A thin line in the campaign's color where the banner meets the card body.
    auto edge = CCLayerColor::create({ p.r, p.g, p.b, 200 }, size.width, 1.f);
    clip->addChild(edge);
    return clip;
}

void CampaignSelectLayer::keyBackClicked() {
    this->onBack(nullptr);
}

void CampaignSelectLayer::onBack(CCObject*) {
    CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade);
}

void CampaignSelectLayer::onInfo(CCObject*) {
    FLAlertLayer::create(
        nullptr,
        "The Ascent",
        // Short on purpose: one line per topic, a colored name first (a heading line above each
        // would overflow the screen).
        "<cl>Roads</c>: each leads to one legendary demon. Clear a chapter to open the next.\n"
        "<co>Rank</c>: demons, chapters, campaigns and medals give XP.\n"
        "<cy>Mastery</c>: stars, checkpoints, coins and achievements, per campaign.\n"
        "Tap your rank for your <cp>medals</c> and titles.",
        "OK", nullptr, 380.f
    )->show();
}

void CampaignSelectLayer::onRank(CCObject*) {
    ProfileLayer::open();
}

void CampaignSelectLayer::onPage(CCObject* sender) {
    m_page = sender->getTag();
    this->build();
}

void CampaignSelectLayer::onCampaign(CCObject* sender) {
    auto index = static_cast<size_t>(sender->getTag());
    if (index >= getCampaigns().size()) return;
    CCDirector::get()->pushScene(CCTransitionFade::create(.5f, CampaignMapLayer::scene(index)));
}

}
