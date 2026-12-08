#include "Medals.hpp"
#include "Progress.hpp"
#include "Ui.hpp"

#include <set>

using namespace geode::prelude;

namespace ascent {

namespace {

// Everything the medals look at, gathered in one pass.
struct Totals {
    int demons = 0;
    std::array<int, 5> byDifficulty {};
    double maxTier = 0;
    int stars = 0;
    int chapters = 0;
    int perfectChapters = 0;
    int campaigns = 0;
    int perfectCampaigns = 0;
    int quests = 0;
    int coins = 0;       // silver coins collected in open chapters
    int checkpoints = 0; // claimed checkpoints (steps)
};

Totals gatherTotals() {
    Totals t;
    std::set<int> counted; // a level in two campaigns counts once
    for (auto const& c : getCampaigns()) {
        if (!givesXP(c)) continue; // The Long Climb: no rewards yet
        bool campaignDone = true;
        bool campaignPerfect = true;
        for (auto const& ch : c.chapters) {
            for (auto const& lv : ch.levels) {
                if (!isCompleted(lv) || !counted.insert(lv.id).second) continue;
                t.demons++;
                t.byDifficulty[difficultyRank(lv.difficulty)]++;
                t.maxTier = std::max(t.maxTier, lv.tier);
            }
            for (auto const& lv : ch.levels) {
                for (int i = 1; i <= lv.coins; i++) {
                    auto s = coinState(lv, i);
                    if (s == StepState::Ready || s == StepState::Claimed) t.coins++;
                }
            }
            int stars = countStars(ch);
            t.stars += stars;
            if (isCleared(ch)) t.chapters++;
            else campaignDone = false;
            if (stars == static_cast<int>(ch.levels.size())) t.perfectChapters++;
            else campaignPerfect = false;
        }
        if (campaignDone) t.campaigns++;
        if (campaignPerfect) t.perfectCampaigns++;
        t.quests += claimedQuests(c);
        t.checkpoints += claimedSteps(c);
    }
    return t;
}

}

std::vector<Medal> computeMedals() {
    auto t = gatherTotals();
    int campaignCount = 0;
    for (auto const& c : getCampaigns()) campaignCount += givesXP(c) ? 1 : 0;
    using R = Rarity;
    std::vector<Medal> out;
    auto add = [&](char const* id, char const* name, std::string desc, R rarity, char const* icon, int current, int target) {
        Medal m { id, name, std::move(desc), rarity, icon, std::min(current, target), target, current >= target };
        out.push_back(std::move(m));
    };
    auto const DEMON = "GJ_demonIcon_001.png";
    auto const CHECK = "GJ_completesIcon_001.png";
    auto const STAR = ui::campaignStarFrame();
    auto const TROPHY = "GJ_trophyIcon_001.png";
    auto const QUEST = "rankIcon_1_001.png";
    auto const COIN = "GJ_coinsIcon2_001.png";
    auto const FLAG = "checkpoint_01_001.png";

    // Rarity follows difficulty: Common = first steps, Rare = a hard-goal road or steady progress,
    // Epic = an extreme road or big milestones, Legendary = only the extreme roads perfected and
    // the biggest totals.

    add("first-demon", "First Steps", "Beat a demon in any campaign", R::Common, DEMON, t.demons, 1);
    add("first-chapter", "New Ground", "Clear a chapter", R::Common, CHECK, t.chapters, 1);
    add("first-star", "Starstruck", "Earn a campaign star", R::Common, STAR, t.stars, 1);
    add("first-quest", "On a Mission", "Claim an achievement", R::Common, QUEST, t.quests, 1);
    add("demons-5", "High Five", "Beat 5 demons", R::Common, DEMON, t.demons, 5);
    add("demons-10", "Ten Down", "Beat 10 demons", R::Common, DEMON, t.demons, 10);
    add("first-hard", "Hard Knocks", "Beat a hard demon", R::Common, DEMON, t.byDifficulty[2], 1);
    add("stars-10", "Stargazer", "Earn 10 campaign stars", R::Common, STAR, t.stars, 10);
    add("first-coin", "Silver Lining", "Collect a silver coin in a campaign", R::Common, COIN, t.coins, 1);
    add("first-checkpoint", "Toehold", "Claim a checkpoint in Progress", R::Common, FLAG, t.checkpoints, 1);

    add("demons-25", "Quarter Century", "Beat 25 demons", R::Rare, DEMON, t.demons, 25);
    add("mediums-10", "Medium Rare", "Beat 10 medium demons", R::Rare, DEMON, t.byDifficulty[1], 10);
    add("stars-25", "Star Collector", "Earn 25 campaign stars", R::Rare, STAR, t.stars, 25);
    add("chapters-5", "Well Traveled", "Clear 5 chapters", R::Rare, CHECK, t.chapters, 5);
    add("perfect-chapter", "Flawless", "Earn every campaign star in a chapter", R::Rare, STAR, t.perfectChapters, 1);
    add("quests-10", "Taskmaster", "Claim 10 achievements", R::Rare, QUEST, t.quests, 10);
    add("hards-10", "Hardened", "Beat 10 hard demons", R::Rare, DEMON, t.byDifficulty[2], 10);
    add("first-insane", "Off the Deep End", "Beat an insane demon", R::Rare, DEMON, t.byDifficulty[3], 1);
    add("coins-10", "Treasure Hunter", "Collect 10 silver coins in campaigns", R::Rare, COIN, t.coins, 10);
    add("first-campaign", "Conqueror", "Complete a campaign", R::Rare, TROPHY, t.campaigns, 1);
    add("perfect-campaign", "Completionist", "Earn all of a campaign's stars", R::Rare, STAR, t.perfectCampaigns, 1);

    add("demons-50", "Half Century", "Beat 50 demons", R::Epic, DEMON, t.demons, 50);
    add("insanes-5", "Unhinged", "Beat 5 insane demons", R::Epic, DEMON, t.byDifficulty[3], 5);
    add("tier-15", "Rarefied Air", "Beat a demon of GDDL tier 15 or higher", R::Epic, TROPHY, t.maxTier >= 15 ? 1 : 0, 1);
    add("stars-75", "Constellation", "Earn 75 campaign stars", R::Epic, STAR, t.stars, 75);
    add("first-extreme", "Into the Extreme", "Beat an extreme demon", R::Epic, DEMON, t.byDifficulty[4], 1);
    add("extremes-3", "Extreme Hunter", "Beat 3 extreme demons", R::Epic, DEMON, t.byDifficulty[4], 3);

    add("demons-100", "Centurion", "Beat 100 demons", R::Legendary, DEMON, t.demons, 100);
    add("stars-150", "Galaxy", "Earn 150 campaign stars", R::Legendary, STAR, t.stars, 150);
    add("all-campaigns", "The Ascent", "Complete every campaign", R::Legendary, TROPHY, t.campaigns, std::max(campaignCount, 1));

    // Each campaign's own pair: finishing it and every star in it, rated by its goal: Rare and
    // Epic for a hard or insane goal, Epic and Legendary for an extreme. IDs use the campaign id,
    // so they stay stable.
    for (auto const& c : getCampaigns()) {
        if (!givesXP(c)) continue;
        int cleared = 0;
        for (auto const& ch : c.chapters) cleared += isCleared(ch) ? 1 : 0;
        int chapters = static_cast<int>(c.chapters.size());
        bool extreme = difficultyRank(goalLevel(c).difficulty) >= 4;
        add(("complete-" + c.id).c_str(), c.completeMedal.name.c_str(), c.completeMedal.description, extreme ? R::Epic : R::Rare, TROPHY, cleared, std::max(chapters, 1));
        add(("perfect-" + c.id).c_str(), c.perfectMedal.name.c_str(), c.perfectMedal.description, extreme ? R::Legendary : R::Epic, STAR, countStars(c), std::max(countLevels(c), 1));
    }
    return out;
}

int medalXP(Rarity rarity) {
    switch (rarity) {
        case Rarity::Common: return 100;
        case Rarity::Rare: return 300;
        case Rarity::Epic: return 750;
        case Rarity::Legendary: return 2000;
    }
    return 0;
}

int medalsXP() {
    int xp = 0;
    for (auto const& m : computeMedals()) if (m.earned) xp += medalXP(m.rarity);
    return xp;
}

static std::set<std::string> loadSeen() {
    std::set<std::string> out;
    for (auto part : utils::string::split(Mod::get()->getSavedValue<std::string>("seen-medals", ""), ",")) {
        if (!part.empty()) out.insert(part);
    }
    return out;
}

bool isMedalSeen(std::string const& id) {
    return loadSeen().contains(id);
}

int unseenMedals() {
    auto seen = loadSeen();
    int n = 0;
    for (auto const& m : computeMedals()) if (m.earned && !seen.contains(m.id)) n++;
    return n;
}

void markMedalsSeen() {
    auto seen = loadSeen();
    for (auto const& m : computeMedals()) if (m.earned) seen.insert(m.id);
    std::string out;
    for (auto const& id : seen) {
        if (!out.empty()) out += ",";
        out += id;
    }
    Mod::get()->setSavedValue<std::string>("seen-medals", out);
}

char const* rarityName(Rarity rarity) {
    switch (rarity) {
        case Rarity::Common: return "Common";
        case Rarity::Rare: return "Rare";
        case Rarity::Epic: return "Epic";
        case Rarity::Legendary: return "Legendary";
    }
    return "";
}

ccColor3B rarityColor(Rarity rarity) {
    switch (rarity) {
        case Rarity::Common: return { 190, 200, 210 };
        case Rarity::Rare: return { 80, 160, 255 };
        case Rarity::Epic: return { 190, 90, 255 };
        case Rarity::Legendary: return { 255, 190, 50 };
    }
    return { 255, 255, 255 };
}

}
