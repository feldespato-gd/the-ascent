#include "Layers.hpp"
#include "Ui.hpp"
#include "styles/StyleKit.hpp"

using namespace geode::prelude;

namespace ascent {

// Page and claim buttons rebuild the page they sit on, which removes the tapped button inside its
// own callback; the menu still reads it after the callback returns. Kept alive until the end of
// the frame.
static void keepAlive(CCObject* sender) {
    if (!sender) return;
    sender->retain();
    sender->autorelease();
}

void fixButtonMenu(CCMenu* menu, CCSize size) {
    // Popup centers m_buttonMenu on the screen; we want it to share m_mainLayer's coordinates.
    menu->ignoreAnchorPointForPosition(false);
    menu->setAnchorPoint({ 0, 0 });
    menu->setPosition({ 0, 0 });
    menu->setContentSize(size);
}

// Wide popups (up to 420) fit 16:9, 16:10 and 4:3; on anything narrower (5:4, 400 points) the
// whole window is scaled down to fit.
static void fitToScreen(CCNode* mainLayer, float width) {
    float room = CCDirector::get()->getWinSize().width - 8.f;
    if (width > room) mainLayer->setScale(room / width);
}

static void playSound(char const* file) {
    if (!settingOn("sounds")) return;
    FMODAudioEngine::sharedEngine()->playEffect(file);
}

// ---------------------------------------------------------------- RewardPopup

// "+1 mastery point", "+12 mastery points".
static std::string pointsText(int points) {
    return fmt::format("+{} mastery point{}", formatNumber(points), points == 1 ? "" : "s");
}

RewardPopup* RewardPopup::create(std::string const& title, std::vector<ProgressEvent> events, Theme const& theme) {
    auto ret = new RewardPopup();
    if (ret->init(title, std::move(events), theme)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

static char const* eventIcon(ProgressEvent::Type type) {
    return type == ProgressEvent::Type::QuestReady ? "rankIcon_1_001.png" : "GJ_completesIcon_001.png";
}

bool RewardPopup::init(std::string const& title, std::vector<ProgressEvent> events, Theme const& theme) {
    using T = ProgressEvent::Type;

    // A new mastery tier gets its own banner, not a line.
    std::vector<ProgressEvent> lines;
    ProgressEvent const* rankUp = nullptr;
    for (auto const& e : events) {
        m_targetPoints += e.points;
        if (e.type == T::MasteryUp) rankUp = &e;
        else lines.push_back(e);
    }

    // Too many lines (a big Claim All): show the first ones and fold the rest into "...and N more".
    // 7 lines at most, 5 with the MASTERY UP banner, so the popup always fits the 320-point-tall
    // screen (110 + 22 per line + 22 for "more" + 40 for the banner).
    size_t const MAX_LINES = rankUp ? 5 : 7;
    size_t hidden = 0;
    if (lines.size() > MAX_LINES) {
        std::vector<ProgressEvent> folded;
        for (auto const& e : lines) {
            if (e.type != T::LevelBeaten) folded.push_back(e);
        }
        std::vector<ProgressEvent> levels;
        for (auto const& e : lines) {
            if (e.type == T::LevelBeaten) levels.push_back(e);
        }
        size_t room = MAX_LINES > folded.size() + 1 ? MAX_LINES - folded.size() - 1 : 1;
        std::vector<ProgressEvent> out(levels.begin(), levels.begin() + std::min(room, levels.size()));
        hidden = levels.size() - out.size();
        out.insert(out.end(), folded.begin(), folded.end());
        if (out.size() > MAX_LINES) {
            hidden += out.size() - MAX_LINES;
            out.resize(MAX_LINES);
        }
        lines = std::move(out);
    }

    float lineH = 22.f;
    float extra = (hidden ? lineH : 0.f) + (rankUp ? 40.f : 0.f);
    float width = 340.f;
    float height = 110.f + lineH * lines.size() + extra;
    if (!Popup::init(width, height, ui::PANEL_TEXTURE)) return false;
    this->setID("RewardPopup"_spr);
    fixButtonMenu(m_buttonMenu, { width, height });
    m_closeBtn->setVisible(false);
    m_bgSprite->setColor(theme.panel);

    auto titleLabel = ui::createTitle(title, theme, 26.f, width - 60.f);
    titleLabel->setColor(ui::lerpColor(theme.accent, { 255, 255, 255 }, .2f));
    titleLabel->setPosition({ width / 2, height - 24.f });
    float titleScale = titleLabel->getScale();
    titleLabel->setScale(0.f);
    titleLabel->runAction(CCEaseBackOut::create(CCScaleTo::create(.3f, titleScale)));
    m_mainLayer->addChild(titleLabel);

    float y = height - 54.f;
    float delay = .15f;
    for (auto const& e : lines) {
        auto line = CCNode::create();
        line->setContentSize({ width - 40.f, lineH });
        line->setAnchorPoint({ .5f, .5f });
        line->setPosition({ width / 2, y });

        auto icon = CCSprite::createWithSpriteFrameName(eventIcon(e.type));
        if (icon) {
            icon->setScale(std::min(16.f / icon->getContentHeight(), 1.f));
            icon->setPosition({ 10.f, lineH / 2 });
            line->addChild(icon);
        }

        auto text = CCLabelBMFont::create(e.text.c_str(), "bigFont.fnt");
        text->setAnchorPoint({ 0.f, .5f });
        text->limitLabelWidth(200.f, .4f, .2f);
        text->setPosition({ 26.f, lineH / 2 });
        if (e.type == T::QuestReady) text->setColor({ 130, 230, 255 });
        line->addChild(text);

        // A single line has no points column: center icon + text over the total below it.
        if (lines.size() == 1) {
            text->limitLabelWidth(width - 90.f, .4f, .2f);
            float shift = (line->getContentWidth() - (26.f + text->getScaledContentWidth())) / 2.f;
            if (icon) icon->setPositionX(10.f + shift);
            text->setPositionX(26.f + shift);
        }

        // Per-line points only when there are several lines: with one, the total below says it.
        // Just "+N" here (the total below says "mastery points"), and the text stops short of it.
        if (e.points > 0 && lines.size() > 1) {
            auto xp = CCLabelBMFont::create(fmt::format("+{}", formatNumber(e.points)).c_str(), "goldFont.fnt");
            xp->setAnchorPoint({ 1.f, .5f });
            xp->setScale(.55f);
            xp->setPosition({ line->getContentWidth(), lineH / 2 });
            line->addChild(xp);
            float room = line->getContentWidth() - 26.f - xp->getScaledContentWidth() - 10.f;
            if (text->getScaledContentWidth() > room) text->limitLabelWidth(room, .4f, .15f);
        }

        line->setScale(0.f);
        line->runAction(CCSequence::create(
            CCDelayTime::create(delay),
            CCEaseBackOut::create(CCScaleTo::create(.25f, 1.f)),
            nullptr
        ));
        m_mainLayer->addChild(line);
        delay += .12f;
        y -= lineH;
    }

    if (hidden) {
        auto more = CCLabelBMFont::create(fmt::format("...and {} more", hidden).c_str(), "bigFont.fnt");
        more->setScale(.32f);
        more->setOpacity(170);
        more->setPosition({ width / 2, y });
        m_mainLayer->addChild(more);
        y -= lineH;
    }

    if (rankUp) {
        y -= 8.f;
        auto banner = CCLabelBMFont::create("MASTERY UP!", "bigFont.fnt");
        banner->setColor({ 255, 210, 60 });
        banner->setPosition({ width / 2, y });
        banner->setScale(0.f);
        banner->runAction(CCSequence::create(
            CCDelayTime::create(delay + .1f),
            CCEaseBackOut::create(CCScaleTo::create(.35f, .7f)),
            CCRepeat::create(CCSequence::create(
                CCEaseSineInOut::create(CCScaleTo::create(.6f, .78f)),
                CCEaseSineInOut::create(CCScaleTo::create(.6f, .7f)),
                nullptr
            ), 1000),
            nullptr
        ));
        m_mainLayer->addChild(banner);

        auto rankText = CCLabelBMFont::create(rankUp->text.c_str(), "goldFont.fnt");
        rankText->setScale(.55f);
        rankText->setPosition({ width / 2, y - 20.f });
        rankText->setOpacity(0);
        rankText->runAction(CCSequence::create(CCDelayTime::create(delay + .3f), CCFadeIn::create(.3f), nullptr));
        m_mainLayer->addChild(rankText);
        delay += .4f;
    }

    if (m_targetPoints > 0) {
        m_pointsLabel = CCLabelBMFont::create("+0 mastery points", "bigFont.fnt");
        m_pointsLabel->setScale(.55f);
        m_pointsLabel->setColor(ui::lerpColor(theme.accent, { 255, 255, 255 }, .3f));
        m_pointsLabel->setPosition({ width / 2, 52.f });
        m_mainLayer->addChild(m_pointsLabel);
        this->schedule(schedule_selector(RewardPopup::tickPoints));
    }

    auto ok = ui::createTextButton("Nice!", this, menu_selector(Popup::onClose), "GJ_button_01.png", .8f);
    ok->setPosition({ width / 2, 24.f });
    m_buttonMenu->addChild(ok);

    playSound(rankUp ? "chestOpen01.ogg" : "achievement_01.ogg");
    return true;
}

void RewardPopup::tickPoints(float dt) {
    if (!m_pointsLabel) return;
    // Count up over about a second, whatever the amount.
    m_shownPoints = std::min<float>(m_targetPoints, m_shownPoints + std::max(m_targetPoints * dt * 1.1f, 1.f));
    m_pointsLabel->setString(pointsText(static_cast<int>(m_shownPoints)).c_str());
    if (m_shownPoints >= m_targetPoints) this->unschedule(schedule_selector(RewardPopup::tickPoints));
}

// After a claim: a banner line if the campaign reached a new mastery tier.
static void addMasteryUp(std::vector<ProgressEvent>& events, Campaign const& c, int tierBefore) {
    auto mastery = masteryFor(c);
    if (mastery.tier > tierBefore) events.push_back({ ProgressEvent::Type::MasteryUp, fmt::format("{}: {}", c.name, mastery.name), 0 });
}

// ---------------------------------------------------------------- QuestsPopup

constexpr int QUESTS_PER_PAGE = 5;

QuestsPopup* QuestsPopup::create(size_t campaign, std::function<void()> onChange) {
    auto ret = new QuestsPopup();
    if (ret->init(campaign, std::move(onChange))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool QuestsPopup::init(size_t campaign, std::function<void()> onChange) {
    float width = 410.f;
    float height = 280.f;
    if (!Popup::init(width, height, ui::PANEL_TEXTURE)) return false;
    fitToScreen(m_mainLayer, width);
    m_campaign = campaign;
    m_onChange = std::move(onChange);
    this->setID("QuestsPopup"_spr);
    fixButtonMenu(m_buttonMenu, { width, height });

    auto const& c = getCampaigns()[m_campaign];
    // A darker take on the campaign panel, like the Progress window, so the cards read on it.
    m_bgSprite->setColor(ui::lerpColor(c.theme.panel, { 0, 0, 0 }, .45f));
    auto title = ui::createTitle("Achievements", c.theme, 22.f, width - 80.f);
    title->setColor(ui::lerpColor(c.theme.accent, { 255, 255, 255 }, .2f));
    title->setPosition({ width / 2, height - 20.f });
    m_mainLayer->addChild(title);

    // Page arrows
    auto prev = CCMenuItemSpriteExtra::create(
        CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"), this, menu_selector(QuestsPopup::onPage)
    );
    prev->setTag(-1);
    prev->setScale(.6f);
    prev->m_baseScale = .6f;
    prev->setPosition({ -8.f, height / 2 });
    prev->setID("prev-page"_spr);
    m_buttonMenu->addChild(prev);

    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setFlipX(true);
    auto next = CCMenuItemSpriteExtra::create(nextSpr, this, menu_selector(QuestsPopup::onPage));
    next->setTag(1);
    next->setScale(.6f);
    next->m_baseScale = .6f;
    next->setPosition({ width + 8.f, height / 2 });
    next->setID("next-page"_spr);
    m_buttonMenu->addChild(next);

    this->buildPage();
    return true;
}

void QuestsPopup::buildPage() {
    auto const& c = getCampaigns()[m_campaign];
    auto size = m_mainLayer->getContentSize();
    float width = size.width;
    float height = size.height;

    if (m_pageNode) m_pageNode->removeFromParent();
    for (auto btn : m_pageButtons) btn->removeFromParent();
    m_pageButtons.clear();

    m_pageNode = CCNode::create();
    m_pageNode->setContentSize(size);
    m_mainLayer->addChild(m_pageNode);

    int pages = std::max(1, (static_cast<int>(c.quests.size()) + QUESTS_PER_PAGE - 1) / QUESTS_PER_PAGE);
    m_page = std::clamp(m_page, 0, pages - 1);
    if (auto prev = m_buttonMenu->getChildByID("prev-page"_spr)) prev->setVisible(m_page > 0);
    if (auto next = m_buttonMenu->getChildByID("next-page"_spr)) next->setVisible(m_page < pages - 1);

    // Summary line: quests claimed, and the campaign's mastery they feed.
    auto mastery = masteryFor(c);
    auto summary = CCLabelBMFont::create(
        fmt::format("{} / {} achievements claimed  -  Mastery: {}", claimedQuests(c), c.quests.size(), mastery.name).c_str(),
        "chatFont.fnt"
    );
    summary->limitLabelWidth(width - 120.f, .5f, .25f);
    summary->setColor({ 200, 200, 215 });
    summary->setPosition({ width / 2, height - 43.f });
    m_pageNode->addChild(summary);

    // Definition order (the road's own order): claimed ones stay where they are (moving them to
    // the bottom would shuffle the list), ready ones are found by their Claim pill and the red badge.
    std::vector<int> order(c.quests.size());
    std::vector<QuestState> states;
    for (size_t i = 0; i < c.quests.size(); i++) {
        order[i] = static_cast<int>(i);
        states.push_back(questState(c, c.quests[i]));
    }

    // One card per quest: icon in a dark disc | name and description | reward over its status
    // (progress bar, Claim button or a green "Claimed" pill), right column at a fixed width.
    float rowW = width - 30.f;
    float rowH = 40.f;
    float cardH = rowH - 5.f;
    float left = (width - rowW) / 2;
    float statusW = 92.f;
    float statusX = left + rowW - 10.f - statusW / 2; // center of the right column
    float textX = left + 40.f;
    float textW = statusX - statusW / 2 - 10.f - textX;
    float y = height - 72.f;
    int first = m_page * QUESTS_PER_PAGE;
    for (int k = first; k < std::min<int>(first + QUESTS_PER_PAGE, c.quests.size()); k++) {
        int i = order[k];
        auto const& q = c.quests[i];
        auto const& s = states[i];

        // A translucent 9-slice shows a dark seam across rows; one polygon doesn't.
        auto bg = CCDrawNode::create();
        // One look for every card: the Claim pill, the check and "Claimed" say the state.
        auto tint = ccColor4F { 0.f, 0.f, 0.f, .3f };
        ui::fillRoundedRect(bg, { left, y - cardH / 2, rowW, cardH }, 5.f, tint);
        m_pageNode->addChild(bg);

        auto disc = ui::createDisc(12.f, { 0, 0, 0 }, 90);
        disc->setPosition({ left + 20.f, y });
        m_pageNode->addChild(disc);
        auto icon = CCSprite::createWithSpriteFrameName(
            s.claimed ? "GJ_completesIcon_001.png" : q.type == "collect_coins" ? "GJ_coinsIcon2_001.png" : "rankIcon_1_001.png"
        );
        icon->setScale(14.f / icon->getContentHeight());
        if (!s.done) icon->setColor({ 110, 105, 120 });
        icon->setPosition({ left + 20.f, y });
        m_pageNode->addChild(icon);

        auto name = CCLabelBMFont::create(q.name.c_str(), "bigFont.fnt");
        name->setAnchorPoint({ 0.f, .5f });
        name->limitLabelWidth(textW, .34f, .15f);
        name->setPosition({ textX, y + 6.f });
        if (s.claimed) name->setOpacity(170);
        m_pageNode->addChild(name);

        auto desc = CCLabelBMFont::create(q.description.c_str(), "chatFont.fnt");
        desc->setAnchorPoint({ 0.f, .5f });
        desc->limitLabelWidth(textW, .45f, .2f);
        desc->setPosition({ textX, y - 7.f });
        desc->setColor(s.claimed ? ccColor3B { 160, 170, 160 } : ccColor3B { 205, 205, 215 });
        m_pageNode->addChild(desc);

        auto xp = CCLabelBMFont::create(pointsText(questPoints(q)).c_str(), "goldFont.fnt");
        xp->limitLabelWidth(statusW, .36f, .2f);
        xp->setPosition({ statusX, y + 7.f });
        if (s.claimed) xp->setOpacity(120);
        m_pageNode->addChild(xp);

        float statusY = y - 7.f;
        if (s.claimed) {
            // No pill: a small check and muted "Claimed" text, so it can't be mistaken for the
            // bright green Claim button (two green pills would look alike).
            auto done = CCLabelBMFont::create("Claimed", "bigFont.fnt");
            done->setScale(.24f);
            done->setColor({ 130, 200, 130 });
            done->setOpacity(200);
            auto check = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
            check->setScale(9.f / check->getContentHeight());
            check->setOpacity(200);
            float total = check->getScaledContentWidth() + 3.f + done->getScaledContentWidth();
            check->setPosition({ statusX - total / 2 + check->getScaledContentWidth() / 2, statusY });
            done->setAnchorPoint({ 0.f, .5f });
            done->setPosition({ statusX - total / 2 + check->getScaledContentWidth() + 3.f, statusY + .5f });
            m_pageNode->addChild(check);
            m_pageNode->addChild(done);
        }
        else if (s.done) {
            // A static green pill in the status slot, the same size as the Claimed pill (a taller
            // one would sit too close to the mastery points above it), brighter, with a thin light rim.
            CCSize size { statusW - 16.f, 12.f };
            auto face = CCNode::create();
            face->setContentSize(size);
            face->setAnchorPoint({ .5f, .5f });
            CCPoint mid { size.width / 2, size.height / 2 };
            auto rim = ui::createPill({ size.width + 1.5f, size.height + 1.5f }, { 220, 255, 200 });
            rim->setPosition(mid);
            face->addChild(rim);
            auto fill = ui::createPill(size, { 90, 190, 60 });
            fill->setPosition(mid);
            face->addChild(fill);
            auto label = CCLabelBMFont::create("Claim", "bigFont.fnt");
            label->setScale(.26f);
            label->setPosition({ mid.x, mid.y + .5f });
            face->addChild(label);
            auto btn = CCMenuItemSpriteExtra::create(face, this, menu_selector(QuestsPopup::onClaim));
            btn->setTag(i);
            btn->setPosition({ statusX, statusY });
            m_buttonMenu->addChild(btn);
            m_pageButtons.push_back(btn);
        }
        else {
            auto bar = ui::createProgressBar(statusW - 8.f, float(s.current) / std::max(s.target, 1), c.theme.accent);
            bar->setPosition({ statusX, statusY });
            m_pageNode->addChild(bar);
            auto count = CCLabelBMFont::create(fmt::format("{} / {}", s.current, s.target).c_str(), "bigFont.fnt");
            count->setScale(.24f);
            count->setPosition(bar->getPosition());
            m_pageNode->addChild(count);
        }
        y -= rowH;
    }

    // Page dots (GD's own), like the campaign select screen.
    if (pages > 1) {
        for (int p = 0; p < pages; p++) {
            auto dot = CCSprite::createWithSpriteFrameName(p == m_page ? "gj_navDotBtn_on_001.png" : "gj_navDotBtn_off_001.png");
            dot->setScale(.5f);
            dot->setPosition({ width / 2 + (p - (pages - 1) / 2.f) * 13.f, 16.f });
            m_pageNode->addChild(dot);
        }
    }
}

void QuestsPopup::onPage(CCObject* sender) {
    keepAlive(sender);
    m_page += sender->getTag();
    this->buildPage();
}

void QuestsPopup::onClaim(CCObject* sender) {
    keepAlive(sender);
    auto const& c = getCampaigns()[m_campaign];
    auto index = static_cast<size_t>(sender->getTag());
    if (index >= c.quests.size()) return;
    auto const& q = c.quests[index];
    int tierBefore = masteryFor(c).tier;
    if (!claimQuest(c, q)) return;

    playSound("gold02.ogg");
    this->buildPage();
    if (m_onChange) m_onChange();

    std::vector<ProgressEvent> events {
        { ProgressEvent::Type::QuestReady, fmt::format("Achievement: {}", q.name), questPoints(q) },
    };
    addMasteryUp(events, c, tierBefore);
    if (auto popup = RewardPopup::create("Achievement Unlocked!", events, c.theme)) popup->show();
}

// ---------------------------------------------------------------- ProgressPopup

ProgressPopup* ProgressPopup::create(size_t campaign, std::function<void()> onChange, RewardKind kind) {
    auto ret = new ProgressPopup();
    if (ret->init(campaign, std::move(onChange), kind)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

std::vector<int> ProgressPopup::slots(Level const& level) const {
    if (!coins()) return stepThresholds(level);
    if (!givesXP(getCampaigns()[m_campaign])) return {};
    std::vector<int> out;
    for (int k = 1; k <= level.coins; k++) out.push_back(k);
    return out;
}

StepState ProgressPopup::slotState(Level const& level, int slot) const {
    return coins() ? coinState(level, slot) : stepState(level, slot);
}

int ProgressPopup::slotPoints(Level const&) const {
    return 1; // each step or coin is one mastery point
}

// Claim All: a small green pill, the same in every campaign and like the achievements' Claim
// pill (not in the campaign accent: grey accents would look disabled).
// A claim button's call to action: a quick shake with a small swell, then a pause (ready
// checkpoints and coins).
static void wiggle(CCNode* node) {
    float ms = node->getScale();
    node->runAction(CCRepeatForever::create(CCSequence::create(
        CCSpawn::create(
            CCSequence::create(
                CCRotateTo::create(.07f, 14.f), CCRotateTo::create(.1f, -12.f), CCRotateTo::create(.09f, 9.f),
                CCRotateTo::create(.08f, -5.f), CCRotateTo::create(.07f, 0.f), nullptr
            ),
            CCSequence::create(
                CCEaseSineOut::create(CCScaleTo::create(.15f, ms * 1.15f)),
                CCEaseSineInOut::create(CCScaleTo::create(.26f, ms)), nullptr
            ),
            nullptr
        ),
        CCDelayTime::create(1.1f),
        nullptr
    )));
}

static CCMenuItemSpriteExtra* claimAllButton(Theme const&, CCObject* target, SEL_MenuHandler callback) {
    CCSize size { 60.f, 15.f };
    auto face = CCNode::create();
    face->setContentSize(size);
    face->setAnchorPoint({ .5f, .5f });
    CCPoint mid { size.width / 2, size.height / 2 };
    auto rim = ui::createPill({ size.width + 1.5f, size.height + 1.5f }, { 220, 255, 200 });
    rim->setPosition(mid);
    face->addChild(rim);
    auto fill = ui::createPill(size, { 90, 190, 60 });
    fill->setPosition(mid);
    face->addChild(fill);
    auto label = CCLabelBMFont::create("Claim All", "bigFont.fnt");
    label->setScale(.3f);
    label->setPosition({ mid.x, mid.y + .5f });
    face->addChild(label);
    return CCMenuItemSpriteExtra::create(face, target, callback);
}

bool ProgressPopup::init(size_t campaign, std::function<void()> onChange, RewardKind kind) {
    float width = 420.f;
    float height = 262.f;
    if (!Popup::init(width, height, ui::PANEL_TEXTURE)) return false;
    fitToScreen(m_mainLayer, width);
    m_campaign = campaign;
    m_kind = kind;
    m_onChange = std::move(onChange);
    this->setID(coins() ? "CoinsPopup"_spr : "ProgressPopup"_spr);
    fixButtonMenu(m_buttonMenu, { width, height });

    auto const& c = getCampaigns()[m_campaign];
    // A darker take on the campaign panel, like the quests window, so the cards read on it.
    m_bgSprite->setColor(ui::lerpColor(c.theme.panel, { 0, 0, 0 }, .45f));
    auto title = ui::createTitle(coins() ? "Coin Rewards" : "Progression Rewards", c.theme, 22.f, width - 80.f);
    title->setColor(ui::lerpColor(c.theme.accent, { 255, 255, 255 }, .2f));
    title->setPosition({ width / 2, height - 20.f });
    m_mainLayer->addChild(title);

    // One page per chapter that has steps (coins); open on the chapter you're in.
    size_t current = currentChapter(c);
    for (size_t i = 0; i < c.chapters.size(); i++) {
        bool any = false;
        for (auto const& lv : c.chapters[i].levels) any = any || !slots(lv).empty();
        if (!any) continue;
        if (i <= current) m_page = static_cast<int>(m_chapters.size());
        m_chapters.push_back(i);
    }

    for (int dir = -1; dir <= 1; dir += 2) {
        auto spr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        spr->setFlipX(dir > 0);
        auto arrow = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ProgressPopup::onPage));
        arrow->setTag(dir);
        arrow->setScale(.6f);
        arrow->m_baseScale = .6f;
        arrow->setPosition({ dir < 0 ? -8.f : width + 8.f, height / 2 });
        arrow->setID(dir < 0 ? "prev-page" : "next-page"_spr);
        m_buttonMenu->addChild(arrow);
    }

    this->buildPage();
    return true;
}

void ProgressPopup::buildPage() {
    auto const& c = getCampaigns()[m_campaign];
    auto size = m_mainLayer->getContentSize();
    float width = size.width;
    float height = size.height;

    if (m_pageNode) m_pageNode->removeFromParent();
    for (auto btn : m_pageButtons) btn->removeFromParent();
    m_pageButtons.clear();
    m_claimables.clear();
    m_faceLevels.clear();
    if (auto tip = m_mainLayer->getChildByID("level-tooltip"_spr)) tip->removeFromParent();
    m_pageNode = CCNode::create();
    m_pageNode->setContentSize(size);
    m_mainLayer->addChild(m_pageNode);
    if (coins()) {
        // Coins: one board for the whole campaign, no pages.
        this->buildCoinBoard();
        return;
    }

    int pages = std::max<int>(1, static_cast<int>(m_chapters.size()));
    m_page = std::clamp(m_page, 0, pages - 1);
    if (auto prev = m_buttonMenu->getChildByID("prev-page"_spr)) prev->setVisible(m_page > 0);
    if (auto next = m_buttonMenu->getChildByID("next-page"_spr)) next->setVisible(m_page < pages - 1);

    // Chapter heading: its name, a lock while it's closed, Claim All on the right.
    int total = coins() ? totalCoins(c) : totalSteps(c);
    if ((coins() ? claimableCoins(c) : claimableSteps(c)) > 0) {
        auto all = claimAllButton(c.theme, this, menu_selector(ProgressPopup::onClaimAll));
        all->setPosition({ width - 58.f, height - 47.f });
        m_buttonMenu->addChild(all);
        m_pageButtons.push_back(all);
    }
    if (m_chapters.empty()) {
        auto none = CCLabelBMFont::create(coins() ? "No coins in this campaign" : "No checkpoints in this campaign", "bigFont.fnt");
        none->setScale(.4f);
        none->setOpacity(170);
        none->setPosition({ width / 2, height / 2 });
        m_pageNode->addChild(none);
        return;
    }
    size_t chapterIndex = m_chapters[m_page];
    auto const& ch = c.chapters[chapterIndex];
    bool unlocked = isUnlocked(c, chapterIndex);
    auto heading = CCLabelBMFont::create(ch.name.c_str(), "goldFont.fnt");
    heading->limitLabelWidth(width - 200.f, .5f, .2f);
    heading->setPosition({ width / 2, height - 46.f });
    m_pageNode->addChild(heading);
    if (!unlocked) {
        auto lock = CCSprite::createWithSpriteFrameName("GJ_lock_001.png");
        lock->setScale(.32f);
        lock->setPosition({ width / 2 - heading->getScaledContentWidth() / 2 - 9.f, height - 46.f });
        m_pageNode->addChild(lock);
    }
    // Small summary line under it: steps claimed over the whole campaign.
    auto summary = CCLabelBMFont::create(
        (coins()
            ? fmt::format("{} / {} coins claimed", claimedCoins(c), total)
            : fmt::format("{} / {} checkpoints claimed", claimedSteps(c), total)).c_str(),
        "chatFont.fnt"
    );
    summary->limitLabelWidth(width - 200.f, .5f, .25f);
    summary->setColor({ 200, 200, 215 });
    summary->setPosition({ width / 2, height - 63.f });
    m_pageNode->addChild(summary);

    this->buildStepRows(ch, unlocked);

    // Page dots (GD's own), like the quests window.
    if (pages > 1) {
        for (int p = 0; p < pages; p++) {
            auto dot = CCSprite::createWithSpriteFrameName(p == m_page ? "gj_navDotBtn_on_001.png" : "gj_navDotBtn_off_001.png");
            dot->setScale(.5f);
            dot->setPosition({ width / 2 + (p - (pages - 1) / 2.f) * 13.f, 14.f });
            m_pageNode->addChild(dot);
        }
    }
}

// Steps: one slim line per level: face, name and creator, then GD's progress bar filled to your
// best run, the steps as checkpoint diamonds at their real percent (dark until reached, pulsing
// green to claim, GD's green checkpoint once claimed), and the best % at the end.
void ProgressPopup::buildStepRows(Chapter const& ch, bool unlocked) {
    auto size = m_mainLayer->getContentSize();
    float width = size.width;
    float height = size.height;
    float rowW = width - 30.f;
    float left = (width - rowW) / 2;
    float y = height - 86.f;
    // Up to 34 tall, less when a chapter has many step levels (the last row stays above the dots).
    int rows = 0;
    for (auto const& lv : ch.levels) rows += slots(lv).empty() ? 0 : 1;
    float rowH = std::min(34.f, (y - 22.f) / std::max(rows - .5f, 1.f));

    float textX = left + 36.f;
    float barLeft = left + 168.f;
    float barRight = left + rowW - 46.f;
    float textW = barLeft - 12.f - textX;
    auto barX = [&](float pct) { return barLeft + (barRight - barLeft) * std::clamp(pct, 0.f, 100.f) / 100.f; };
    constexpr ccColor3B READY { 110, 255, 130 }; // the pulse of a step to claim (it turns GD green once claimed)

    for (auto const& lv : ch.levels) {
        auto steps = slots(lv);
        if (steps.empty()) continue;

        std::vector<StepState> states;
        int ready = 0;
        for (int t : steps) {
            states.push_back(slotState(lv, t));
            ready += states.back() == StepState::Ready;
        }
        bool beaten = isBeaten(lv);
        int best = std::max(bestProgress(lv), 0);

        // Line: always faint (the pulsing steps and Claim All show what waits).
        float cardH = rowH - 4.f;
        auto bg = CCDrawNode::create();
        auto tint = ccColor4F { 0.f, 0.f, 0.f, .3f };
        ui::fillRoundedRect(bg, { left, y - cardH / 2, rowW, cardH }, 5.f, tint);
        m_pageNode->addChild(bg);

        auto face = ui::createFace(lv.difficulty);
        face->setScale((cardH - 6.f) / face->getContentHeight());
        face->setPosition({ left + 17.f, y });
        if (!unlocked) face->setColor({ 120, 120, 120 });
        m_pageNode->addChild(face);

        auto name = CCLabelBMFont::create(lv.name.c_str(), "bigFont.fnt");
        name->setAnchorPoint({ 0.f, .5f });
        name->limitLabelWidth(textW, .32f, .15f);
        name->setPosition({ textX, y + 5.f });
        m_pageNode->addChild(name);
        // Under the name: a step to claim, else who made it.
        auto sub = ready
            ? fmt::format("{} reached: claim {}!", ready == 1 ? std::string("Checkpoint") : fmt::format("{} checkpoints", ready), pointsText(ready * slotPoints(lv)))
            : fmt::format("by {}", lv.creator);
        auto subLabel = CCLabelBMFont::create(sub.c_str(), "chatFont.fnt");
        subLabel->setAnchorPoint({ 0.f, .5f });
        subLabel->limitLabelWidth(textW, .42f, .2f);
        subLabel->setColor(ready ? ccColor3B { 255, 215, 90 } : ccColor3B { 170, 170, 185 });
        subLabel->setPosition({ textX, y - 6.f });
        m_pageNode->addChild(subLabel);

        // The bar: GD's own progress bar (like a level page's), filled to the best run.
        float barY = y + 3.f;
        float barW = barRight - barLeft;
        // Muted while the chapter is locked: progress there is real but doesn't count yet.
        ccColor3B barColor = beaten ? ccColor3B { 110, 230, 110 } : ccColor3B { 240, 165, 60 };
        if (!unlocked) barColor = ui::lerpColor(barColor, { 90, 90, 100 }, .6f);
        auto bar = ui::createProgressBar(barW, best / 100.f, barColor);
        bar->setPosition({ (barLeft + barRight) / 2, barY });
        bar->setScaleY(.6f); // slimmer than GD's own
        m_pageNode->addChild(bar);

        // Step markers: GD's practice checkpoint diamond at each step's percent, the percent under it.
        auto* frames = CCSpriteFrameCache::sharedSpriteFrameCache()->m_pSpriteFrames;
        bool diamonds = frames->objectForKey("checkpoint_01_001.png") && frames->objectForKey("checkpoint_01_shine_001.png");
        float markerH = 14.f;
        for (size_t k = 0; k < steps.size(); k++) {
            CCPoint pos { barX(static_cast<float>(steps[k])), barY };
            auto state = states[k];
            auto pct = CCLabelBMFont::create(fmt::format("{}%", steps[k]).c_str(), "chatFont.fnt");
            pct->setScale(.38f);
            pct->setPosition({ pos.x, barY - markerH / 2 - 4.f });
            pct->setColor(state == StepState::Ready ? READY : state == StepState::Claimed ? ccColor3B { 120, 230, 120 } : ccColor3B { 160, 160, 175 });
            m_pageNode->addChild(pct);

            // The diamond: dark until reached (grey while locked), still dark but with a green rim and
            // a wiggle when ready to claim, GD's own green checkpoint once claimed.
            ccColor3B fillColor = state == StepState::Locked ? ccColor3B { 75, 75, 85 } : ccColor3B { 55, 50, 75 };
            auto marker = CCNode::create();
            marker->setAnchorPoint({ .5f, .5f });
            if (diamonds) {
                auto outline = CCSprite::createWithSpriteFrameName("checkpoint_01_001.png");
                float s = markerH / outline->getContentHeight();
                marker->setContentSize(outline->getContentSize() * s);
                CCPoint mid = marker->getContentSize() / 2;
                outline->setScale(s);
                outline->setPosition(mid);
                marker->addChild(outline);
                if (state != StepState::Claimed) {
                    // GD's checkpoint has its green baked in, so the others are rebuilt from tintable
                    // layers: its shape in black (outline), a rim, the dark center.
                    outline->setColor({ 0, 0, 0 });
                    auto rim = CCSprite::createWithSpriteFrameName("checkpoint_01_shine_001.png");
                    rim->setScale(markerH * .86f / rim->getContentHeight());
                    rim->setColor(state == StepState::Ready ? READY : state == StepState::Locked ? ccColor3B { 110, 110, 120 } : ccColor3B { 140, 135, 165 });
                    rim->setPosition(mid);
                    marker->addChild(rim);
                    auto center = CCSprite::createWithSpriteFrameName("checkpoint_01_shine_001.png");
                    center->setScale(markerH * .6f / center->getContentHeight());
                    center->setColor(fillColor);
                    center->setPosition(mid);
                    marker->addChild(center);
                }
            }
            else {
                marker->setContentSize({ 18.f, 18.f });
                auto ring = ui::createDisc(5.5f, { 0, 0, 0 });
                ring->setPosition({ 9.f, 9.f });
                marker->addChild(ring);
                auto inner = ui::createDisc(4.f, state == StepState::Claimed ? ccColor3B { 0, 230, 0 } : state == StepState::Ready ? READY : fillColor);
                inner->setPosition({ 9.f, 9.f });
                marker->addChild(inner);
            }

            if (state == StepState::Ready) {
                // The marker is the claim button: it wiggles now and then (a quick shake with a
                // small swell, then a pause), asking to be tapped.
                wiggle(marker);
                auto btn = CCMenuItemSpriteExtra::create(marker, this, menu_selector(ProgressPopup::onClaim));
                btn->setTag(static_cast<int>(m_claimables.size()));
                m_claimables.push_back({ &lv, steps[k] });
                btn->setPosition(pos);
                m_buttonMenu->addChild(btn);
                m_pageButtons.push_back(btn);
            }
            else {
                marker->setPosition(pos);
                m_pageNode->addChild(marker);
            }
        }

        // At the end: the best run, or Beaten.
        auto bestLabel = CCLabelBMFont::create(beaten ? "Done" : fmt::format("{}%", best).c_str(), "bigFont.fnt");
        bestLabel->setScale(.3f);
        bestLabel->setAnchorPoint({ 1.f, .5f });
        bestLabel->setPosition({ left + rowW - 8.f, barY - 1.f });
        bestLabel->setColor(!unlocked ? ccColor3B { 150, 150, 165 } : beaten ? ccColor3B { 120, 255, 120 } : best > 0 ? ccColor3B { 255, 200, 120 } : ccColor3B { 150, 150, 165 });
        m_pageNode->addChild(bestLabel);
        y -= rowH;
    }

    if (!unlocked && y + rowH / 2 - 10.f > 24.f) {
        auto note = CCLabelBMFont::create("Checkpoints reached here can be claimed once the chapter opens", "chatFont.fnt");
        note->limitLabelWidth(width - 60.f, .5f, .25f);
        note->setOpacity(170);
        note->setPosition({ width / 2, y + rowH / 2 - 10.f });
        m_pageNode->addChild(note);
    }
}

// Coins: the whole campaign on one board, like a collection to fill in. One line per chapter:
// its name, its coins in small groups (one per level, a tiny face first), and a count. Collected
// coins shine; one not claimed yet glows gold and is tapped to claim it.
void ProgressPopup::buildCoinBoard() {
    auto const& c = getCampaigns()[m_campaign];
    auto size = m_mainLayer->getContentSize();
    float width = size.width;
    float height = size.height;
    if (auto prev = m_buttonMenu->getChildByID("prev-page"_spr)) prev->setVisible(false);
    if (auto next = m_buttonMenu->getChildByID("next-page"_spr)) next->setVisible(false);

    // Under the title: coins claimed, Claim All on the right.
    auto summary = CCLabelBMFont::create(
        fmt::format("{} / {} coins claimed", claimedCoins(c), totalCoins(c)).c_str(),
        "chatFont.fnt");
    summary->limitLabelWidth(width - 200.f, .5f, .25f);
    summary->setColor({ 200, 200, 215 });
    summary->setPosition({ width / 2, height - 42.f });
    m_pageNode->addChild(summary);
    if (claimableCoins(c) > 0) {
        auto all = claimAllButton(c.theme, this, menu_selector(ProgressPopup::onClaimAll));
        all->setPosition({ width - 58.f, height - 42.f });
        m_buttonMenu->addChild(all);
        m_pageButtons.push_back(all);
    }

    std::vector<size_t> chapters;
    for (size_t i = 0; i < c.chapters.size(); i++) {
        bool any = false;
        for (auto const& lv : c.chapters[i].levels) any = any || !slots(lv).empty();
        if (any) chapters.push_back(i);
    }
    if (chapters.empty()) return;

    float left = 16.f, right = width - 16.f;
    float top = height - 60.f, bottom = 36.f;
    float rowH = std::min(26.f, (top - bottom) / chapters.size());
    float nameW = 84.f, countW = 34.f;
    float coinsLeft = left + nameW + 6.f, coinsRight = right - countW - 4.f;

    // Groups are packed left to right. One coin size for the whole board, small enough that the
    // busiest line fits without coins overlapping.
    float groupGap = 7.f, coinGap = 1.5f;
    float coinSize = std::min(14.f, rowH - 6.f);
    for (auto i : chapters) {
        float groups = 0.f, coins = 0.f;
        for (auto const& lv : c.chapters[i].levels) {
            auto n = slots(lv).size();
            if (n) { groups += 1.f; coins += n; }
        }
        // groups * (face + 2) + coins * (coin + gap) + gaps, with face = coin - 1
        float fit = (coinsRight - coinsLeft - groupGap * (groups - 1.f) - groups - coinGap * coins) / (groups + coins);
        coinSize = std::min(coinSize, fit);
    }
    float faceSize = coinSize - 1.f;
    float pitch = coinSize + coinGap;

    for (size_t r = 0; r < chapters.size(); r++) {
        auto const& ch = c.chapters[chapters[r]];
        bool unlocked = isUnlocked(c, chapters[r]);
        float y = top - rowH * r - rowH / 2;

        // What the line holds: per level, its coins' states.
        std::vector<std::pair<Level const*, std::vector<StepState>>> groups;
        int got = 0, all = 0;
        for (auto const& lv : ch.levels) {
            auto ks = slots(lv);
            if (ks.empty()) continue;
            std::vector<StepState> states;
            for (int k : ks) {
                states.push_back(slotState(lv, k));
                all++;
                got += states.back() == StepState::Claimed || states.back() == StepState::Ready;
            }
            groups.push_back({ &lv, states });
        }

        // Line background: always the same faint stripe (the glowing coins and the count say the
        // state, like the Progress rows).
        auto bg = CCDrawNode::create();
        auto tint = ccColor4F { 0.f, 0.f, 0.f, r % 2 ? .18f : .3f };
        ui::fillRoundedRect(bg, { left, y - rowH / 2 + 1.f, right - left, rowH - 2.f }, 4.f, tint);
        m_pageNode->addChild(bg);

        auto name = CCLabelBMFont::create(ch.name.c_str(), "goldFont.fnt");
        name->setAnchorPoint({ 0.f, .5f });
        name->limitLabelWidth(nameW - (unlocked ? 0.f : 12.f), .42f, .2f);
        name->setPosition({ left + 6.f + (unlocked ? 0.f : 12.f), y });
        if (!unlocked) name->setColor({ 150, 150, 160 });
        m_pageNode->addChild(name);
        if (!unlocked) {
            auto lock = CCSprite::createWithSpriteFrameName("GJ_lock_001.png");
            lock->setScale(10.f / lock->getContentHeight());
            lock->setPosition({ left + 10.f, y });
            m_pageNode->addChild(lock);
        }

        auto count = CCLabelBMFont::create(fmt::format("{} / {}", got, all).c_str(), "bigFont.fnt");
        count->setScale(.3f);
        count->setAnchorPoint({ 1.f, .5f });
        count->setPosition({ right - 6.f, y });
        if (got == all && unlocked) count->setColor({ 200, 225, 255 });
        m_pageNode->addChild(count);

        // The coins: groups packed left to right.
        float x = coinsLeft;
        for (auto const& [lv, states] : groups) {
            // The face is a button: tap it to see which level it is.
            auto face = ui::createFace(lv->difficulty);
            face->setScale(faceSize / face->getContentHeight());
            if (!unlocked) face->setColor({ 120, 120, 120 });
            auto faceBtn = CCMenuItemSpriteExtra::create(face, this, menu_selector(ProgressPopup::onFace));
            faceBtn->setTag(static_cast<int>(m_faceLevels.size()));
            m_faceLevels.push_back(lv);
            faceBtn->setPosition({ x + faceSize / 2, y });
            m_buttonMenu->addChild(faceBtn);
            m_pageButtons.push_back(faceBtn);
            x += faceSize + 2.f;
            auto ks = slots(*lv);
            for (size_t k = 0; k < states.size(); k++) {
                CCPoint pos { x + coinSize / 2, y };
                auto state = states[k];
                auto coin = CCSprite::createWithSpriteFrameName("GJ_coinsIcon2_001.png");
                coin->setScale(coinSize / coin->getContentHeight());
                if (state == StepState::Open || state == StepState::Locked) {
                    coin->setColor({ 40, 40, 50 });
                    coin->setOpacity(state == StepState::Locked ? 140 : 210);
                }
                if (state == StepState::Ready) {
                    // The coin is the button: it wiggles like a ready checkpoint (the main cue),
                    // over a soft gold halo that breathes.
                    wiggle(coin);
                    auto halo = ui::kit::createSoftGlow(coinSize * 1.15f, { 255, 190, 60 }, 170);
                    halo->setPosition(pos);
                    halo->runAction(CCRepeatForever::create(CCSequence::create(
                        CCEaseSineInOut::create(CCScaleTo::create(.8f, 1.15f)),
                        CCEaseSineInOut::create(CCScaleTo::create(.8f, .8f)), nullptr)));
                    m_pageNode->addChild(halo);
                    auto btn = CCMenuItemSpriteExtra::create(coin, this, menu_selector(ProgressPopup::onClaim));
                    btn->setTag(static_cast<int>(m_claimables.size()));
                    m_claimables.push_back({ lv, ks[k] });
                    btn->setPosition(pos);
                    m_buttonMenu->addChild(btn);
                    m_pageButtons.push_back(btn);
                }
                else {
                    coin->setPosition(pos);
                    m_pageNode->addChild(coin);
                }
                x += pitch;
            }
            x += groupGap - coinGap;
        }
    }

    // Legend along the bottom.
    auto legend = CCLabelBMFont::create("Tap a glowing coin to claim it  -  tap a face to see its level", "chatFont.fnt");
    legend->limitLabelWidth(width - 40.f, .45f, .2f);
    legend->setColor({ 180, 180, 195 });
    legend->setPosition({ width / 2, 18.f });
    m_pageNode->addChild(legend);
}

void ProgressPopup::claim(std::vector<std::pair<Level const*, int>> const& steps, std::string const& title) {
    auto const& c = getCampaigns()[m_campaign];
    int tierBefore = masteryFor(c).tier;
    std::vector<ProgressEvent> events;
    for (auto [lv, percent] : steps) {
        if (!(coins() ? claimCoin(*lv, percent) : claimStep(*lv, percent))) continue;
        // LevelBeaten lines fold into "...and N more" when there are many.
        auto text = coins() ? fmt::format("Coin {} in {}", percent, lv->name) : fmt::format("{}% on {}", percent, lv->name);
        events.push_back({ ProgressEvent::Type::LevelBeaten, text, slotPoints(*lv) });
    }
    if (events.empty()) return;
    playSound("gold02.ogg");
    this->buildPage();
    if (m_onChange) m_onChange();
    addMasteryUp(events, c, tierBefore);
    if (auto popup = RewardPopup::create(title, events, c.theme)) popup->show();
}

void ProgressPopup::onClaim(CCObject* sender) {
    keepAlive(sender);
    auto index = static_cast<size_t>(sender->getTag());
    if (index >= m_claimables.size()) return;
    auto step = m_claimables[index];
    this->claim({ step }, coins() ? "Coin Claimed!" : "Checkpoint Claimed!");
}

void ProgressPopup::onClaimAll(CCObject* sender) {
    keepAlive(sender);
    auto const& c = getCampaigns()[m_campaign];
    std::vector<std::pair<Level const*, int>> ready;
    for (auto const& ch : c.chapters)
        for (auto const& lv : ch.levels)
            for (int t : slots(lv))
                if (slotState(lv, t) == StepState::Ready) ready.push_back({ &lv, t });
    this->claim(ready, coins() ? (ready.size() == 1 ? "Coin Claimed!" : "Coins Claimed!") : (ready.size() == 1 ? "Checkpoint Claimed!" : "Checkpoints Claimed!"));
}

// Coin board: the tapped face's level and creator, in a small dark pill over it, for a moment.
void ProgressPopup::onFace(CCObject* sender) {
    auto index = static_cast<size_t>(sender->getTag());
    if (index >= m_faceLevels.size() || !m_pageNode) return;
    if (auto old = m_mainLayer->getChildByID("level-tooltip"_spr)) old->removeFromParent();
    auto const& lv = *m_faceLevels[index];
    auto tip = CCNode::create();
    tip->setID("level-tooltip"_spr);
    auto name = CCLabelBMFont::create(lv.name.c_str(), "bigFont.fnt");
    name->limitLabelWidth(170.f, .32f, .15f);
    auto by = CCLabelBMFont::create(fmt::format("by {}", lv.creator).c_str(), "goldFont.fnt");
    by->limitLabelWidth(170.f, .32f, .15f);
    float w = std::max(name->getScaledContentWidth(), by->getScaledContentWidth()) + 14.f;
    auto bg = ui::createPill({ w, 26.f }, { 10, 10, 16 });
    tip->addChild(bg);
    name->setPosition({ 0.f, 5.f });
    by->setPosition({ 0.f, -6.f });
    tip->addChild(name);
    tip->addChild(by);
    // Above the face, kept inside the window.
    auto pos = static_cast<CCNode*>(sender)->getPosition();
    float half = w / 2 + 4.f;
    float width = m_mainLayer->getContentSize().width;
    tip->setPosition({ std::clamp(pos.x, half, width - half), pos.y + 20.f });
    m_mainLayer->addChild(tip, 1000); // over the faces and coins (they are buttons, above the page)
    tip->runAction(CCSequence::create(CCDelayTime::create(1.5f), CCRemoveSelf::create(), nullptr)); // the pill doesn't fade with the text
}

void ProgressPopup::onPage(CCObject* sender) {
    keepAlive(sender);
    m_page += sender->getTag();
    this->buildPage();
}


// ---------------------------------------------------------------- MasteryPopup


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
