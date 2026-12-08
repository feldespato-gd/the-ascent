#include "PopupKit.hpp"
#include "../Ui.hpp"
#include "../styles/StyleKit.hpp"

using namespace geode::prelude;

namespace ascent {

using namespace popups;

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

}
