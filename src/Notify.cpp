#include "Layers.hpp"
#include "Ui.hpp"

using namespace geode::prelude;

// The card that slides in when you beat a campaign level, kept short to the main info: XP
// gained, campaign star, one progress line (chapter x / y, chapter cleared or campaign
// complete) and rank up. Unlocks, mastery, medals and claims show elsewhere (the
// unlock animation, the red badges). Built by diffing a snapshot taken right before GD records
// the completion.
namespace ascent {

static bool isCampaignDone(Campaign const& c) {
    for (auto const& ch : c.chapters) if (!isCleared(ch)) return false;
    return true;
}

ProgressSnapshot snapshotProgress(int levelID) {
    ProgressSnapshot s;
    for (auto const& c : getCampaigns()) {
        ProgressSnapshot::Campaign snap;
        if (auto lv = findLevel(c, levelID)) {
            snap.contains = true;
            snap.completed = isCompleted(*lv);
            snap.starred = isStarred(*lv);
            snap.chapterCleared = isCleared(c.chapters[lv->chapter]);
            snap.campaignDone = isCampaignDone(c);
            snap.steps = stepsReached(*lv);
            s.any = true;
        }
        s.campaigns.push_back(snap);
    }
    if (!s.any) return s;
    s.xp = totalXP();
    s.rank = rankFor(s.xp).rank;
    return s;
}

std::vector<int> stepsSnapshot(int levelID) {
    std::vector<int> steps;
    for (auto const& c : getCampaigns()) {
        auto lv = findLevel(c, levelID);
        steps.push_back(lv ? stepsReached(*lv) : -1);
    }
    return steps;
}

namespace {

struct Line {
    std::string text;
    ccColor3B color { 255, 255, 255 };
};

void showToast(std::string const& header, Theme const& theme, int xp, std::vector<Line> const& lines) {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) return;
    auto win = CCDirector::get()->getWinSize();

    float w = 190.f;
    float lineH = 12.f;
    float h = 26.f + lines.size() * lineH + 6.f;

    auto toast = CCNode::create();
    toast->setContentSize({ w, h });
    toast->setAnchorPoint({ .5f, .5f });
    toast->setID("beat-toast"_spr);

    // Near-opaque dark card (a translucent one lets the level show through too much),
    // one rounded shape baked smooth.
    auto shape = CCDrawNode::create();
    ui::fillRoundedRect(shape, { -w / 2, -h / 2, w, h }, 6.f, { .05f, .05f, .07f, .96f });
    if (auto bg = ui::bakeSmooth(shape, { w, h })) {
        bg->setPosition({ w / 2, h / 2 });
        toast->addChild(bg);
    }

    // Campaign color strip on the left edge.
    auto strip = CCLayerColor::create({ theme.primary.r, theme.primary.g, theme.primary.b, 255 }, 3.f, h - 10.f);
    strip->setPosition({ 6.f, 5.f });
    toast->addChild(strip);

    auto title = CCLabelBMFont::create(header.c_str(), "goldFont.fnt");
    title->setAnchorPoint({ 0.f, .5f });
    title->limitLabelWidth(xp > 0 ? w - 80.f : w - 24.f, .5f, .2f);
    title->setPosition({ 14.f, h - 13.f });
    toast->addChild(title);

    if (xp > 0) {
        auto xpLabel = CCLabelBMFont::create(fmt::format("+{} XP", formatNumber(xp)).c_str(), "bigFont.fnt");
        xpLabel->setAnchorPoint({ 1.f, .5f });
        xpLabel->limitLabelWidth(64.f, .4f, .2f);
        xpLabel->setColor({ 255, 220, 80 });
        xpLabel->setPosition({ w - 9.f, h - 13.f });
        toast->addChild(xpLabel);
    }

    float y = h - 30.f;
    for (auto const& line : lines) {
        auto label = CCLabelBMFont::create(line.text.c_str(), "chatFont.fnt");
        label->setAnchorPoint({ 0.f, .5f });
        label->limitLabelWidth(w - 24.f, .6f, .3f);
        label->setColor(line.color);
        label->setPosition({ 14.f, y });
        toast->addChild(label);
        y -= lineH;
    }

    // Slide in from the right edge, wait, slide back out.
    CCPoint shown { win.width - w / 2 - 6.f, win.height - h / 2 - 6.f };
    CCPoint hidden { win.width + w / 2 + 4.f, shown.y };
    toast->setPosition(hidden);
    toast->runAction(CCSequence::create(
        CCEaseBackOut::create(CCMoveTo::create(.35f, shown)),
        CCDelayTime::create(4.5f),
        CCEaseIn::create(CCMoveTo::create(.3f, hidden), 2.f),
        CCRemoveSelf::create(),
        nullptr
    ));
    scene->addChild(toast, 10000);
}

void buildToast(int levelID, ProgressSnapshot const& before) {
    auto const& campaigns = getCampaigns();
    std::vector<Line> lines;
    Campaign const* first = nullptr;

    for (size_t i = 0; i < campaigns.size() && i < before.campaigns.size(); i++) {
        auto const& c = campaigns[i];
        auto const& was = before.campaigns[i];
        auto lv = findLevel(c, levelID);
        if (!was.contains || !lv) continue;
        if (!first) first = &c;
        auto const& ch = c.chapters[lv->chapter];

        if (!isUnlocked(c, lv->chapter)) {
            lines.push_back({ fmt::format("Counts once {} opens", ch.name), { 170, 170, 180 } });
            continue;
        }
        // A new step on a level that isn't beaten yet (beating it reaches every step at once).
        if (int steps = stepsReached(*lv); steps > was.steps && !isBeaten(*lv)) {
            auto thresholds = stepThresholds(*lv);
            lines.push_back({ fmt::format("Checkpoint {} / {}: {}%", steps, thresholds.size(), thresholds[steps - 1]), { 255, 200, 120 } });
        }
        if (isStarred(*lv) && !was.starred) lines.push_back({ "Campaign star earned!", { 200, 150, 255 } });
        // One progress line: the biggest thing that happened.
        if (isCampaignDone(c) && !was.campaignDone) lines.push_back({ fmt::format("{} complete!", c.name), { 255, 200, 60 } });
        else if (isCleared(ch) && !was.chapterCleared) lines.push_back({ fmt::format("{} cleared!", ch.name), { 120, 255, 120 } });
        else if (isCompleted(*lv) && !was.completed) lines.push_back({ fmt::format("{}: {} / {}", ch.name, countProgress(ch), chapterGoal(ch)), { 255, 255, 255 } });
    }
    if (!first) return;

    int xpNow = totalXP();
    auto rank = rankFor(xpNow);
    if (rank.rank > before.rank) {
        lines.push_back({ fmt::format("Rank up! {}", rank.title), ui::titleColor(titleIndex(rank.rank)) });
    }
    int xp = xpNow - before.xp;
    if (lines.empty() && xp <= 0) return; // a replay that changed nothing
    showToast(first->name, first->theme, xp, lines);
}

}

void queueBeatToast(int levelID, ProgressSnapshot before, bool beat) {
    if (!before.any) return; // not a campaign level
    bool toast = settingOn("beat-toast");
    if (!toast && !beat) return;
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene) return;
    // A short wait so GD has saved the completion, then build the card from the new state.
    auto holder = CCNode::create();
    scene->addChild(holder);
    holder->runAction(CCSequence::create(
        CCDelayTime::create(.6f),
        CallFuncExt::create([levelID, toast, beat, before = std::move(before)] {
            if (beat) recordCampaignBeat(levelID);
            if (toast) buildToast(levelID, before);
        }),
        CCRemoveSelf::create(),
        nullptr
    ));
}

}
