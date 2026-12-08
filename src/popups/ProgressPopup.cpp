#include "PopupKit.hpp"
#include "../Ui.hpp"
#include "../styles/StyleKit.hpp"

using namespace geode::prelude;

namespace ascent {

using namespace popups;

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

// Claim All: a small green pill, the same in every campaign and like the achievements' Claim
// pill (not in the campaign accent: grey accents would look disabled).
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
        arrow->setID(dir < 0 ? "prev-page"_spr : "next-page"_spr);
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

}
