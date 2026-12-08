#include "Layers.hpp"
#include "Ui.hpp"
#include "styles/StyleKit.hpp"

using namespace geode::prelude;

namespace ascent {

static ccColor3B const STEP_LIT { 255, 225, 100 };
static ccColor3B const STEP_DIM { 110, 110, 125 };

// A rounded bar from x0 to x1 (solid colors only: the round ends overlap the middle).
static void addPill(CCNode* parent, float x0, float x1, float y, float thickness, ccColor3B color) {
    x1 = std::max(x1, x0 + thickness);
    auto pill = ui::createPill({ x1 - x0, thickness }, color);
    pill->setPosition({ (x0 + x1) / 2, y });
    parent->addChild(pill);
}

// Steps as a progress bar to 100%: filled up to the best %, with a marker at each step that
// lights up once reached. Optional "20%" labels over the markers. Centered on its position.
static CCNode* createStepBar(Level const& level, float width, float thickness, bool labels) {
    auto node = CCNode::create();
    node->setContentSize({ width, thickness });
    node->setAnchorPoint({ .5f, .5f });
    float y = thickness / 2;
    int best = bestProgress(level);
    addPill(node, -1.f, width + 1.f, y, thickness + 2.f, { 0, 0, 0 });
    addPill(node, 0.f, width, y, thickness, { 45, 42, 60 });
    // Orange while in progress, green once beaten.
    if (best > 0) addPill(node, 0.f, width * best / 100.f, y, thickness, best >= 100 ? ccColor3B { 80, 200, 80 } : ccColor3B { 255, 160, 50 });
    for (int t : stepThresholds(level)) {
        bool lit = best >= t;
        float x = width * t / 100.f;
        auto rim = ui::createDisc(thickness * .85f + 1.f, { 0, 0, 0 });
        rim->setPosition({ x, y });
        node->addChild(rim);
        // Beaten: the markers turn green with the bar, so it reads as one solid "complete".
        auto mark = ui::createDisc(thickness * .85f, best >= 100 ? ccColor3B { 150, 255, 150 } : lit ? STEP_LIT : STEP_DIM);
        mark->setPosition({ x, y });
        node->addChild(mark);
        if (labels) {
            auto label = CCLabelBMFont::create(fmt::format("{}%", t).c_str(), "bigFont.fnt");
            label->setScale(.26f);
            label->setColor(best >= 100 ? ui::CLEARED_COLOR : lit ? STEP_LIT : ccColor3B { 170, 170, 185 });
            label->setPosition({ x, y + thickness + 7.f });
            node->addChild(label);
        }
    }
    return node;
}

// The finale's steps: a wide step bar with labels, the best % at its right end. Centered.
static CCNode* createStepRow(Level const& level) {
    auto node = CCNode::create();
    float width = 200.f;
    auto bar = createStepBar(level, width, 6.f, true);
    node->addChild(bar);
    int best = bestProgress(level);
    auto label = CCLabelBMFont::create(fmt::format("Progress {}%", std::max(best, 0)).c_str(), "bigFont.fnt");
    label->setScale(.3f);
    label->setAnchorPoint({ 0.f, .5f });
    label->setColor({ 255, 200, 120 });
    label->setPosition({ width / 2 + 10.f, 0.f });
    node->addChild(label);
    return node;
}

// Where the goal face sits on a finale screen (the style draws its emblem around it).
static CCPoint finaleCenter(CCSize win) {
    return { win.width / 2, win.height * .58f };
}

ChapterLayer* ChapterLayer::create(size_t campaign, size_t chapter) {
    auto const& campaigns = getCampaigns();
    if (campaign >= campaigns.size() || chapter >= campaigns[campaign].chapters.size()) return nullptr;
    auto ret = new ChapterLayer();
    if (ret->init(campaign, chapter)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

CCScene* ChapterLayer::scene(size_t campaign, size_t chapter) {
    auto scene = CCScene::create();
    if (auto layer = ChapterLayer::create(campaign, chapter)) scene->addChild(layer);
    return scene;
}

bool ChapterLayer::init(size_t campaign, size_t chapter) {
    if (!CCLayer::init()) return false;
    m_campaign = campaign;
    m_chapter = chapter;
    this->setID("ChapterLayer"_spr);

    auto const& c = getCampaigns()[m_campaign];
    auto win = CCDirector::get()->getWinSize();

    // The campaign's look (its page's, in a paged campaign) behind the screen, around the goal
    // on a finale.
    auto const& ch = c.chapters[m_chapter];
    auto const& theme = themeFor(c, m_chapter);
    bool finale = ch.finale && ch.levels.size() == 1;
    // Start a pool on the page with the first level still to beat.
    for (size_t i = 0; i < ch.levels.size(); i++) {
        if (!isCompleted(ch.levels[i])) { m_listPage = static_cast<int>(i / LIST_PAGE); break; }
    }
    if (isPaged(c)) {
        // The Long Climb: its page's stretch of the sky, as on the map.
        float t = static_cast<float>(ch.page);
        this->addChild(ui::createSkyBand(c, t, t + 1.f, win), -2);
        if (finale) {
            auto light = ui::kit::createDivineLight(110.f, { 255, 205, 110 });
            light->setPosition(finaleCenter(win));
            this->addChild(light, -1);
        }
    }
    else {
        this->addChild(ui::createBackground(theme), -2);
        this->addChild(ui::createScreenDecor(theme, finale ? finaleCenter(win) : CCPoint { -1.f, -1.f }), -1);
    }
    this->addChild(ui::EmberField::create(theme, .8f), -1);

    auto menu = CCMenu::create();
    menu->setPosition({ 0, 0 });
    menu->setID("nav-menu"_spr);
    this->addChild(menu, 5);

    auto back = CCMenuItemSpriteExtra::create(
        CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"), this, menu_selector(ChapterLayer::onBack)
    );
    back->setPosition({ 25.f, win.height - 25.f });
    menu->addChild(back);

    this->setKeypadEnabled(true);
    // The content is built in onEnter (before the first draw), so it refreshes on every return.
    return true;
}

void ChapterLayer::onEnter() {
    CCLayer::onEnter();
    // Coming back from the level browser: completions may have changed.
    this->build();
}

void ChapterLayer::build() {
    if (m_content) m_content->removeFromParent();
    auto const& c = getCampaigns()[m_campaign];
    auto const& ch = c.chapters[m_chapter];
    auto const& theme = themeFor(c, m_chapter);
    auto win = CCDirector::get()->getWinSize();
    bool unlocked = isUnlocked(c, m_chapter);
    bool cleared = isCleared(ch);
    bool perfect = countStars(ch) == static_cast<int>(ch.levels.size());

    m_content = CCNode::create();
    m_content->setID("chapter"_spr);
    this->addChild(m_content, 1);

    auto buttons = CCMenu::create();
    buttons->setPosition({ 0, 0 });
    buttons->setID("level-menu"_spr);
    m_content->addChild(buttons, 3);

    // ---- Header
    auto number = CCLabelBMFont::create(
        (ch.subtitle.empty() ? fmt::format("Chapter {}", toRoman(int(m_chapter + 1))) : ch.subtitle).c_str(), "goldFont.fnt"
    );
    number->limitLabelWidth(win.width - 140.f, .5f, .25f);
    number->setPosition({ win.width / 2, win.height - 14.f });
    m_content->addChild(number);

    auto title = ui::createTitle(ch.name, theme, 24.f, win.width - 140.f);
    title->setPosition({ win.width / 2, win.height - 35.f });
    title->setColor(ui::lerpColor(theme.primary, { 255, 255, 255 }, .45f));
    m_content->addChild(title);

    // One line, shrunk to fit: a wrapped second line would run into the title and the panel.
    auto desc = CCLabelBMFont::create(ch.description.c_str(), "chatFont.fnt");
    desc->limitLabelWidth(win.width - 80.f, .7f, .4f);
    desc->setPosition({ win.width / 2, win.height - 56.f });
    desc->setOpacity(220);
    m_content->addChild(desc);

    // Top right: what clearing this chapter gives (the finale screen shows its own rewards).
    if (!(ch.finale && ch.levels.size() == 1) && givesXP(c)) {
        auto caption = CCLabelBMFont::create(perfect ? "Perfect clear" : cleared ? "Chapter cleared" : "Clear bonus", "bigFont.fnt");
        caption->limitLabelWidth(90.f, .3f, .15f);
        caption->setColor(perfect ? ui::PERFECT_COLOR : cleared ? ui::CLEARED_COLOR : ccColor3B { 210, 210, 220 });
        caption->setAnchorPoint({ 1.f, .5f });
        caption->setPosition({ win.width - 12.f, win.height - 18.f });
        m_content->addChild(caption);
        auto bonusXP = CCLabelBMFont::create(fmt::format("+{} XP", formatNumber(chapterBonusXP(ch))).c_str(), "goldFont.fnt");
        bonusXP->limitLabelWidth(90.f, .6f, .3f);
        bonusXP->setAnchorPoint({ 1.f, .5f });
        bonusXP->setPosition({ win.width - 12.f, win.height - 34.f });
        if (cleared) bonusXP->setColor(ui::CLEARED_COLOR);
        m_content->addChild(bonusXP);
    }

    if (ch.finale && ch.levels.size() == 1) {
        title->setColor(theme.accent);
        this->buildFinale(buttons);
        return;
    }

    // ---- Level list on a tinted panel: a pool bigger than a screen is split into pages of 6
    // (arrows on the panel's sides).
    float rowW = std::min(win.width - 110.f, 460.f);
    float listTop = win.height - 72.f;
    float listBottom = 44.f;
    size_t n = ch.levels.size();
    int goal = chapterGoal(ch);
    int pages = static_cast<int>((n + LIST_PAGE - 1) / LIST_PAGE);
    m_listPage = std::clamp(m_listPage, 0, std::max(pages - 1, 0));
    size_t first = n > LIST_PAGE ? static_cast<size_t>(m_listPage) * LIST_PAGE : 0;
    size_t shown = n > LIST_PAGE ? std::min(LIST_PAGE, n - first) : n;
    size_t slots = n > LIST_PAGE ? LIST_PAGE : n; // same row height on every page
    float rowH = std::min(36.f, (listTop - listBottom - 30.f) / std::max<size_t>(slots, 1));

    float panelH = 26.f + rowH * slots + 10.f;
    auto panel = CCScale9Sprite::create(ui::PANEL_TEXTURE);
    panel->setContentSize({ rowW + 20.f, panelH });
    panel->setColor(ui::lerpColor(theme.panel, { 0, 0, 0 }, .35f));
    panel->setOpacity(225);
    panel->setPosition({ win.width / 2, listTop - panelH / 2 });
    m_content->addChild(panel, -1);

    // Panel top strip, laid out from the right edge: [trains ...........][n / n star ?].
    int done = countCompleted(ch);
    float stripY = listTop - 14.f;
    float rightX = win.width / 2 + rowW / 2;
    auto starHelp = createStarsInfoButton();
    starHelp->setPosition({ rightX - 6.f, stripY });
    buttons->addChild(starHelp);
    auto starIcon = CCSprite::createWithSpriteFrameName(ui::campaignStarFrame());
    starIcon->setScale(14.f / starIcon->getContentHeight());
    starIcon->setPosition({ rightX - 25.f, stripY });
    m_content->addChild(starIcon);
    auto starCount = CCLabelBMFont::create(fmt::format("{} / {}", countStars(ch), n).c_str(), "bigFont.fnt");
    starCount->setScale(.32f);
    starCount->setAnchorPoint({ 1.f, .5f });
    starCount->setPosition({ rightX - 35.f, stripY });
    if (perfect) starCount->setColor(ui::PERFECT_COLOR);
    m_content->addChild(starCount);
    // Silver coins of the chapter, left of the stars (gold once all collected).
    float stripLeftOf = starCount->getPositionX() - starCount->getScaledContentWidth();
    if (int maxCoins = chapterMaxCoins(ch); maxCoins > 0) {
        int coins = chapterCoins(ch);
        auto coinIcon = CCSprite::createWithSpriteFrameName("usercoin_small01_001.png");
        coinIcon->setScale(13.f / coinIcon->getContentHeight());
        coinIcon->setPosition({ stripLeftOf - 14.f, stripY });
        m_content->addChild(coinIcon);
        auto coinCount = CCLabelBMFont::create(fmt::format("{} / {}", coins, maxCoins).c_str(), "bigFont.fnt");
        coinCount->setScale(.32f);
        coinCount->setAnchorPoint({ 1.f, .5f });
        coinCount->setPosition({ stripLeftOf - 24.f, stripY });
        if (coins >= maxCoins) coinCount->setColor(ui::PERFECT_COLOR);
        m_content->addChild(coinCount);
        stripLeftOf = coinCount->getPositionX() - coinCount->getScaledContentWidth();
    }

    // Left of the stars: the goal of a pool chapter ("Beat 20 of these 30"), or what the chapter trains.
    if (goal < static_cast<int>(n)) {
        auto text = fmt::format("Beat {} of these {}", goal, n);
        if (pages > 1) text += fmt::format("  -  page {} / {}", m_listPage + 1, pages);
        auto label = CCLabelBMFont::create(text.c_str(), "goldFont.fnt");
        float labelRight = stripLeftOf - 14.f;
        label->limitLabelWidth(labelRight - (win.width / 2 - rowW / 2), .42f, .15f);
        label->setAnchorPoint({ 0.f, .5f });
        label->setPosition({ win.width / 2 - rowW / 2, stripY });
        m_content->addChild(label);
    }
    else if (!ch.trains.empty()) {
        std::string text = "Trains: ";
        for (size_t i = 0; i < ch.trains.size(); i++) text += (i ? ", " : "") + ch.trains[i];
        auto trains = CCLabelBMFont::create(text.c_str(), "goldFont.fnt");
        float trainsRight = stripLeftOf - 14.f;
        trains->limitLabelWidth(trainsRight - (win.width / 2 - rowW / 2), .42f, .15f);
        trains->setAnchorPoint({ 0.f, .5f });
        trains->setPosition({ win.width / 2 - rowW / 2, stripY });
        m_content->addChild(trains);
    }

    bool hearts = isPaged(c); // favorites: The Long Climb, where you pick your levels
    float y = listTop - 26.f - rowH / 2;
    for (size_t i = first; i < first + shown; i++) {
        auto const& lv = ch.levels[i];
        auto row = this->createRow(lv, unlocked, rowW, rowH - 3.f, hearts);
        row->setPosition({ win.width / 2, y });
        m_content->addChild(row);

        if (unlocked) {
            // Play button, or GD's green replay button once beaten (the check sits on the face).
            auto spr = CCSprite::createWithSpriteFrameName(isCompleted(lv) ? "GJ_replayBtn_001.png" : "GJ_playBtn2_001.png");
            spr->setScale((rowH - 13.f) / spr->getContentHeight());
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ChapterLayer::onLevel));
            btn->setTag(static_cast<int>(i));
            btn->setPosition({ win.width / 2 + rowW / 2 - 20.f, y });
            buttons->addChild(btn);
        }
        if (hearts) {
            // In the XP column (this campaign gives no XP yet).
            bool fav = isFavorite(lv.id);
            auto spr = CCSprite::createWithSpriteFrameName(fav ? "gj_heartOn_001.png" : "gj_heartOff_001.png");
            spr->setScale((rowH - 14.f) / spr->getContentHeight());
            if (!fav) spr->setOpacity(120);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ChapterLayer::onFavorite));
            btn->setTag(static_cast<int>(i));
            btn->setPosition({ win.width / 2 - rowW / 2 + (rowW - 165.f), y });
            buttons->addChild(btn);
        }
        y -= rowH;
    }

    // Pages: arrows on the panel's sides.
    if (pages > 1) {
        float midY = listTop - 26.f - rowH * slots / 2;
        auto arrow = [&](bool next, float x) {
            auto spr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
            spr->setScale(.6f);
            spr->setFlipX(next);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ChapterLayer::onListPage));
            btn->setTag(next ? 1 : -1);
            btn->setPosition({ x, midY });
            buttons->addChild(btn);
        };
        if (m_listPage > 0) arrow(false, win.width / 2 - rowW / 2 - 26.f);
        if (m_listPage + 1 < pages) arrow(true, win.width / 2 + rowW / 2 + 26.f);
    }

    // ---- Footer: levels beaten on the left, the lock note on the right.
    float left = win.width / 2 - rowW / 2;
    float right = win.width / 2 + rowW / 2;
    float footerY = std::min(24.f, listTop - panelH - 20.f);

    // 200 wide (the bar gets taller with its width: room for the text inside), less when the
    // list is narrow (4:3) so it clears the lock note on the right.
    float barW = std::min(200.f, rowW * .45f);
    // Toward the goal (every level, except in pool chapters).
    int toward = std::min(done, goal);
    auto bar = ui::createProgressBar(barW, goal ? float(toward) / goal : 0.f, cleared ? ccColor3B { 90, 255, 90 } : theme.primary);
    bar->setPosition({ left + barW / 2, footerY });
    m_content->addChild(bar);
    auto count = CCLabelBMFont::create(fmt::format("{} / {} levels", toward, goal).c_str(), "bigFont.fnt");
    count->limitLabelWidth(barW - 20.f, .34f, .15f);
    count->setPosition(bar->getPosition());
    m_content->addChild(count);

    if (!unlocked) {
        auto lock = CCSprite::createWithSpriteFrameName("GJ_lock_001.png");
        lock->setScale(.5f);
        auto prev = c.chapters[m_chapter - 1].name;
        auto text = CCLabelBMFont::create(fmt::format("Clear {} to unlock", prev).c_str(), "bigFont.fnt");
        text->limitLabelWidth(rowW * .5f, .38f, .2f);
        text->setColor({ 255, 120, 120 });
        text->setAnchorPoint({ 1.f, .5f });
        text->setPosition({ right, footerY });
        lock->setPosition({ right - text->getScaledContentWidth() - 6.f - lock->getScaledContentWidth() / 2, footerY });
        m_content->addChild(lock);
        m_content->addChild(text);
    }
}

// The campaign's goal: one level, shown big instead of in a list.
void ChapterLayer::buildFinale(CCMenu* buttons) {
    auto const& c = getCampaigns()[m_campaign];
    auto const& ch = c.chapters[m_chapter];
    auto const& lv = ch.levels.front();
    auto const& theme = themeFor(c, m_chapter);
    auto win = CCDirector::get()->getWinSize();
    bool unlocked = isUnlocked(c, m_chapter);
    bool done = isCompleted(lv);
    bool pending = !unlocked && isBeaten(lv);
    float cx = win.width / 2;

    // Big face inside the goal ring, a crown on top.
    CCPoint center = finaleCenter(win);
    auto face = ui::createFace(lv.difficulty); // no "HARD DEMON" text: the face says it
    face->setScale(1.5f);
    face->setPosition(center);
    if (!unlocked) face->setColor({ 150, 150, 150 });
    m_content->addChild(face, 2);
    auto ring = ui::createFinaleMarker(theme, 40.f);
    ring->setPosition(center);
    m_content->addChild(ring, 1);
    auto crown = ui::createGoalCrown(44.f);
    crown->setPosition({ center.x, center.y + 52.f });
    m_content->addChild(crown, 3);

    auto name = ui::createTitle(lv.name, theme, 26.f, win.width - 160.f);
    name->setPosition({ cx, center.y - 66.f });
    name->setColor(theme.accent);
    m_content->addChild(name);

    auto creator = CCLabelBMFont::create(fmt::format("by {}", lv.creator).c_str(), "goldFont.fnt");
    creator->setScale(.55f);
    creator->setPosition({ cx, center.y - 88.f });
    m_content->addChild(creator);

    // XP and the star on one line.
    auto info = CCLabelBMFont::create(
        fmt::format("+{} XP   +{} XP campaign bonus",
            formatNumber(levelXP(lv)), formatNumber(campaignBonusXP(c))).c_str(),
        "bigFont.fnt"
    );
    info->limitLabelWidth(win.width - 200.f, .32f, .2f);
    info->setOpacity(200);
    info->setPosition({ cx - 10.f, center.y - 106.f });
    m_content->addChild(info);
    auto star = CCSprite::createWithSpriteFrameName(ui::campaignStarFrame());
    star->setScale(14.f / star->getContentHeight());
    star->setPosition({ cx - 10.f + info->getScaledContentWidth() / 2 + 14.f, center.y - 106.f });
    if (!isStarred(lv)) {
        star->setColor({ 120, 120, 130 });
        star->setOpacity(150);
    }
    m_content->addChild(star);
    auto starHelp = createStarsInfoButton();
    starHelp->setPosition({ star->getPositionX() + 16.f, center.y - 106.f });
    buttons->addChild(starHelp);

    float footerY = 30.f;
    if (done) {
        auto text = CCLabelBMFont::create("Conquered!", "goldFont.fnt");
        text->setScale(.7f);
        text->setColor({ 120, 255, 120 });
        text->setPosition({ cx - 60.f, footerY });
        m_content->addChild(text);
        auto replay = ui::createTextButton("Replay", this, menu_selector(ChapterLayer::onPlayAll), "GJ_button_01.png", .65f);
        replay->setPosition({ cx + 60.f, footerY });
        buttons->addChild(replay);
    }
    else if (unlocked) {
        int best = bestProgress(lv);
        if (!stepThresholds(lv).empty()) {
            auto steps = createStepRow(lv);
            steps->setPosition({ cx - 20.f, footerY + 28.f });
            m_content->addChild(steps);
        }
        else if (best > 0) {
            auto label = CCLabelBMFont::create(fmt::format("Progress {}%", best).c_str(), "bigFont.fnt");
            label->setScale(.32f);
            label->setColor({ 255, 200, 120 });
            label->setPosition({ cx, footerY + 26.f });
            m_content->addChild(label);
        }
        auto play = ui::createTextButton(fmt::format("Climb {}", lv.name).c_str(), this, menu_selector(ChapterLayer::onPlayAll), "GJ_button_01.png", .8f);
        play->setPosition({ cx, footerY });
        buttons->addChild(play);
    }
    else {
        auto lock = CCSprite::createWithSpriteFrameName("GJ_lock_001.png");
        lock->setScale(.5f);
        auto text = CCLabelBMFont::create(
            pending ? "Beaten - counts once every chapter is cleared" : "Clear every chapter to unlock",
            "bigFont.fnt"
        );
        text->limitLabelWidth(win.width - 160.f, .38f, .2f);
        text->setColor({ 255, 120, 120 });
        float total = lock->getScaledContentWidth() + 6.f + text->getScaledContentWidth();
        lock->setPosition({ cx - total / 2 + lock->getScaledContentWidth() / 2, footerY });
        text->setPosition({ cx + total / 2 - text->getScaledContentWidth() / 2, footerY });
        m_content->addChild(lock);
        m_content->addChild(text);
    }
}

CCNode* ChapterLayer::createRow(Level const& level, bool unlocked, float width, float height, bool hearts) {
    bool done = isCompleted(level);
    // Beaten in GD, but the chapter is still locked: shown, doesn't count yet.
    bool pending = !unlocked && isBeaten(level);
    bool starred = isStarred(level);

    auto row = CCNode::create();
    row->setContentSize({ width, height });
    row->setAnchorPoint({ .5f, .5f });

    // One polygon: a translucent 9-slice shows misaligned dark bands on some row heights.
    auto bg = CCDrawNode::create();
    ui::fillRoundedRect(bg, { 0.f, 0.f, width, height }, 6.f, ccColor4F { 0.f, 0.f, 0.f, .35f });
    // Beaten: a slim green stripe on the left edge.
    // Flush with the edge: the part of the row's rounded rect left of x = 3, so it follows the
    // corners (the 6 pt corner arcs meet x = 3 at 120 and 240 degrees).
    if (done) {
        std::vector<CCPoint> pts;
        for (int a = 120; a <= 180; a += 6) {
            float r = a * 3.14159265f / 180.f;
            pts.push_back({ 6.f + 6.f * std::cos(r), height - 6.f + 6.f * std::sin(r) });
        }
        for (int a = 180; a <= 240; a += 6) {
            float r = a * 3.14159265f / 180.f;
            pts.push_back({ 6.f + 6.f * std::cos(r), 6.f + 6.f * std::sin(r) });
        }
        ccColor4F green { .31f, .8f, .31f, 1.f };
        bg->drawPolygon(pts.data(), static_cast<unsigned>(pts.size()), green, 0.f, green);
    }
    row->addChild(bg);

    auto face = ui::createFace(level.difficulty);
    face->setScale(height / 52.f);
    face->setPosition({ 20.f, height / 2 });
    if (!unlocked) face->setColor({ 90, 90, 90 });
    row->addChild(face);
    if (done) {
        // Beaten: a small check on the face's corner (the right side has the replay button).
        auto check = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
        check->setScale(.34f * height / 33.f);
        check->setPosition({ 20.f + height * .3f, height / 2 - height * .26f });
        row->addChild(check, 2);
    }

    // Right side, from the right edge: play/check/lock (20), star (46), progress (98), XP (165).
    float xpX = width - 165.f;
    float progressX = width - 98.f;
    // Name and creator get everything left of the XP column.
    float textW = xpX - 30.f - 42.f - 8.f;
    auto name = CCLabelBMFont::create(level.name.c_str(), "bigFont.fnt");
    name->setAnchorPoint({ 0.f, .5f });
    name->limitLabelWidth(textW, .48f, .2f);
    name->setPosition({ 42.f, height / 2 + 5.f });
    if (!unlocked) name->setColor({ 150, 150, 150 });
    row->addChild(name);

    auto creator = CCLabelBMFont::create(fmt::format("by {}", level.creator).c_str(), "goldFont.fnt");
    creator->setAnchorPoint({ 0.f, .5f });
    creator->limitLabelWidth(textW - (level.coins > 0 ? level.coins * 10.f + 8.f : 0.f), .4f, .2f); // room for its coins
    creator->setPosition({ 42.f, height / 2 - 8.f });
    row->addChild(creator);
    // Its silver coins after the creator, lit when collected.
    if (level.coins > 0) {
        int got = unlocked ? coinsCollected(level.id) : 0;
        float x = 42.f + creator->getScaledContentWidth() + 8.f;
        for (int i = 0; i < level.coins; i++) {
            auto coin = CCSprite::createWithSpriteFrameName("usercoin_small01_001.png");
            coin->setScale(9.f / coin->getContentHeight());
            coin->setPosition({ x + i * 10.f, height / 2 - 8.f });
            if (i >= got) {
                coin->setColor({ 60, 60, 70 });
                coin->setOpacity(170);
            }
            row->addChild(coin);
        }
    }

    auto xp = CCLabelBMFont::create(fmt::format("+{} XP", formatNumber(levelXP(level))).c_str(), "goldFont.fnt");
    xp->setScale(.45f);
    xp->setPosition({ xpX, height / 2 });
    if (done) xp->setOpacity(130);
    if (!hearts) row->addChild(xp); // with hearts, the heart button sits in this column

    // Campaign star: gold when earned, dark until then (darker while the chapter is locked).
    auto star = CCSprite::createWithSpriteFrameName(ui::campaignStarFrame());
    star->setScale((height - 10.f) / star->getContentHeight());
    star->setPosition({ width - 46.f, height / 2 });
    if (!starred) {
        star->setColor(unlocked ? ccColor3B { 120, 120, 130 } : ccColor3B { 80, 80, 90 });
        star->setOpacity(150);
    }
    row->addChild(star);

    if (pending) {
        auto check = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
        check->setScale(.6f);
        check->setPosition({ width - 20.f, height / 2 });
        if (pending) {
            check->setColor({ 120, 120, 120 });
            check->setOpacity(160);
            auto note = CCLabelBMFont::create("Counts once\nunlocked", "bigFont.fnt", 200.f, kCCTextAlignmentCenter);
            note->setScale(.22f);
            note->setColor({ 170, 170, 170 });
            note->setPosition({ progressX, height / 2 });
            row->addChild(note);
        }
        row->addChild(check);
    }
    else {
        // (A beaten level keeps its progress bar, full and green, and has a replay button on the
        // right, added by build, with its check on the face.)
        int best = bestProgress(level);
        // Progress: a small bar to 100% with a marker per step,
        // the best % above it.
        auto bar = createStepBar(level, 56.f, 4.f, false);
        bar->setPosition({ progressX, height / 2 - 4.f });
        row->addChild(bar);
        auto label = CCLabelBMFont::create(best > 0 ? fmt::format("Progress {}%", best).c_str() : "Progress", "bigFont.fnt");
        label->setScale(.22f);
        label->setColor(done ? ui::CLEARED_COLOR : best > 0 ? ccColor3B { 255, 200, 120 } : ccColor3B { 170, 170, 185 });
        label->setPosition({ progressX, height / 2 + 7.f });
        row->addChild(label);
        if (!unlocked) {
            auto lock = CCSprite::createWithSpriteFrameName("GJ_lock_001.png");
            lock->setScale(.42f);
            lock->setPosition({ width - 20.f, height / 2 });
            row->addChild(lock);
        }
    }
    return row;
}

void ChapterLayer::keyBackClicked() {
    this->onBack(nullptr);
}

void ChapterLayer::onBack(CCObject*) {
    CCDirector::get()->popSceneWithTransition(.4f, PopTransition::kPopTransitionFade);
}

void ChapterLayer::onPlayAll(CCObject*) {
    openLevels(idList(getCampaigns()[m_campaign].chapters[m_chapter].levels));
}

void ChapterLayer::onFavorite(CCObject* sender) {
    auto const& levels = getCampaigns()[m_campaign].chapters[m_chapter].levels;
    auto index = static_cast<size_t>(sender->getTag());
    if (index >= levels.size()) return;
    toggleFavorite(levels[index].id);
    // Next frame: rebuilding removes the menu this click is still running in.
    Ref<ChapterLayer> self = this;
    Loader::get()->queueInMainThread([self] { self->build(); });
}

void ChapterLayer::onListPage(CCObject* sender) {
    m_listPage += sender->getTag();
    Ref<ChapterLayer> self = this;
    Loader::get()->queueInMainThread([self] { self->build(); });
}

void ChapterLayer::onLevel(CCObject* sender) {
    auto const& levels = getCampaigns()[m_campaign].chapters[m_chapter].levels;
    auto index = static_cast<size_t>(sender->getTag());
    if (index >= levels.size()) return;
    openLevels(std::to_string(levels[index].id));
}

}

namespace ascent {

void showStarsInfo() {
    FLAlertLayer::create(
        nullptr,
        "Campaign Stars and Progress",
        // A star needs a beat made here, with the chapter open (recordCampaignBeat): GD's old
        // completions don't count, whether from before the mod was installed or from before the
        // chapter unlocked. Say so plainly: players otherwise wonder why beaten levels show no star.
        // Kept to a few short lines so it doesn't fill the screen.
        "<ca>Campaign stars</c>: beat a level in normal mode while its chapter is open. "
        "Older completions <cr>don't count</c>. Stars raise <cy>mastery</c> and unlock <cp>medals</c>.\n\n"
        "<co>Progress</c>: reach the checkpoints on a level's bar, then claim them for <cy>mastery</c>.",
        "OK", nullptr, 340.f
    )->show();
}

// Plain CCObject target: the button works the same on any screen.
class StarsInfoTarget : public CCObject {
public:
    void onInfo(CCObject*) { showStarsInfo(); }
};

CCMenuItemSpriteExtra* createStarsInfoButton() {
    // Lives for the whole session (menu items don't retain their target).
    static auto target = new StarsInfoTarget();
    auto spr = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
    spr->setScale(.45f);
    return CCMenuItemSpriteExtra::create(spr, target, menu_selector(StarsInfoTarget::onInfo));
}

}
