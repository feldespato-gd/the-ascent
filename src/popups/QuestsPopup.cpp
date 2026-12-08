#include "PopupKit.hpp"
#include "../Ui.hpp"
#include "../styles/StyleKit.hpp"

using namespace geode::prelude;

namespace ascent {

using namespace popups;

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

}
