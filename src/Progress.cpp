#include "Progress.hpp"
#include "Medals.hpp"

#include <array>
#include <cmath>
#include <set>
#include <sstream>

using namespace geode::prelude;

namespace ascent {

static int roundTo(double v, int step) {
    return static_cast<int>(std::lround(v / step)) * step;
}

// Harder demons are worth a lot more: tier 2 ~80 XP, tier 10 ~370, tier 20 ~940.
int levelXP(Level const& level) {
    return roundTo(50.0 + 10.0 * std::pow(std::max(level.tier, 1.0), 1.5), 5);
}

int chapterBonusXP(Chapter const& chapter) {
    int sum = 0;
    for (auto const& lv : chapter.levels) sum += levelXP(lv);
    return std::max(100, roundTo(sum * .25, 10));
}

int campaignBonusXP(Campaign const&) { // the same for every campaign
    return 2500;
}

// ---- steps ----

std::vector<int> stepThresholds(Level const& level) {
    // No steps where a campaign gives no XP (The Long Climb, for now).
    auto const& campaigns = getCampaigns();
    if (level.campaign < campaigns.size() && !givesXP(campaigns[level.campaign])) return {};
    // One more step per difficulty, evenly spread.
    if (level.difficulty == "extreme") return { 20, 40, 60, 80 };
    if (level.difficulty == "insane") return { 25, 50, 75 };
    if (level.difficulty == "hard") return { 30, 60 };
    // Easy and medium: one step, halfway.
    return { 50 };
}

static std::string bestKey(int levelID) { return fmt::format("best-{}", levelID); }

int bestProgress(Level const& level) {
    if (isBeaten(level)) return 100;
    int saved = static_cast<int>(Mod::get()->getSavedValue<int64_t>(bestKey(level.id), 0));
    return std::clamp(std::max(saved, bestPercent(level.id)), 0, 100);
}

int stepsReached(Level const& level) {
    int best = bestProgress(level);
    int n = 0;
    for (int t : stepThresholds(level)) n += best >= t ? 1 : 0;
    return n;
}


int nextStep(Level const& level) {
    int best = bestProgress(level);
    for (int t : stepThresholds(level)) {
        if (best < t) return t;
    }
    return 0;
}

int nextStepAnywhere(int levelID) {
    for (auto const& c : getCampaigns()) {
        if (auto lv = findLevel(c, levelID)) return nextStep(*lv);
    }
    return 0;
}

void recordPercent(int levelID, int percent) {
    percent = std::clamp(percent, 0, 100);
    auto key = bestKey(levelID);
    if (percent > Mod::get()->getSavedValue<int64_t>(key, 0)) Mod::get()->setSavedValue<int64_t>(key, percent);
}

void syncBestPercents() {
    for (auto const& c : getCampaigns())
        for (auto const& ch : c.chapters)
            for (auto const& lv : ch.levels)
                if (!stepThresholds(lv).empty() && !isBeaten(lv)) recordPercent(lv.id, bestPercent(lv.id));
}

// ---- saved state helpers ----

static std::set<std::string> loadSet(std::string const& key) {
    std::set<std::string> out;
    std::stringstream ss(Mod::get()->getSavedValue<std::string>(key, ""));
    std::string item;
    while (std::getline(ss, item, ',')) {
        if (!item.empty()) out.insert(item);
    }
    return out;
}

void saveNow() {
    if (auto res = Mod::get()->saveData(); res.isErr()) log::warn("Could not save progress: {}", res.unwrapErr());
}

static void saveSet(std::string const& key, std::set<std::string> const& set) {
    std::string out;
    for (auto const& s : set) {
        if (!out.empty()) out += ",";
        out += s;
    }
    Mod::get()->setSavedValue<std::string>(key, out);
    saveNow();
}

static std::string claimedKey(Campaign const& c) { return "claimed-" + c.id; }

// ---- quests ----

QuestState questState(Campaign const& c, Quest const& q) {
    QuestState s;
    auto countIf = [&](auto pred) {
        int n = 0;
        for (auto const& ch : c.chapters)
            for (auto const& lv : ch.levels)
                if (pred(lv) && isCompleted(lv)) n++;
        return n;
    };

    if (q.type == "beat_count") {
        s.target = q.count;
        s.current = countCompleted(c);
    }
    else if (q.type == "beat_difficulty") {
        s.target = q.count;
        s.current = countIf([&](Level const& lv) { return lv.difficulty == q.difficulty; });
    }
    else if (q.type == "clear_chapter") {
        auto idx = static_cast<size_t>(std::max(q.chapter, 1) - 1);
        if (idx < c.chapters.size()) {
            s.target = chapterGoal(c.chapters[idx]);
            s.current = countCompleted(c.chapters[idx]);
        }
    }
    else if (q.type == "beat_levels") {
        s.target = static_cast<int>(q.ids.size());
        s.current = 0;
        for (auto id : q.ids) {
            auto lv = findLevel(c, id);
            if (lv ? isCompleted(*lv) : GameStatsManager::sharedState()->hasCompletedOnlineLevel(id)) s.current++;
        }
    }
    else if (q.type == "beat_tier") {
        s.target = q.count;
        s.current = countIf([&](Level const& lv) { return lv.tier >= q.tier; });
    }
    else if (q.type == "collect_coins") {
        // Silver coins in the quest's levels, summed. Like levels, they count once their chapter is open.
        s.target = q.count;
        s.current = 0;
        for (auto id : q.ids) {
            auto lv = findLevel(c, id);
            if (lv && isUnlocked(c, lv->chapter)) s.current += coinsCollected(id);
        }
    }
    else if (q.type == "clear_campaign") {
        s.target = static_cast<int>(c.chapters.size());
        s.current = 0;
        for (auto const& ch : c.chapters) s.current += isCleared(ch) ? 1 : 0;
    }

    s.target = std::max(s.target, 1);
    s.current = std::min(s.current, s.target);
    s.done = s.current >= s.target;
    // A saved claim counts only while the quest is still done (rules or levels may change in an
    // update, or a level may be deleted): it is never erased, so it comes back when done again.
    s.claimed = s.done && loadSet(claimedKey(c)).contains(q.id);
    return s;
}

bool claimQuest(Campaign const& c, Quest const& q) {
    auto s = questState(c, q);
    if (!s.done || s.claimed) return false;
    auto set = loadSet(claimedKey(c));
    set.insert(q.id);
    saveSet(claimedKey(c), set);
    return true;
}

int claimableQuests(Campaign const& c) {
    int n = 0;
    for (auto const& q : c.quests) {
        auto s = questState(c, q);
        if (s.done && !s.claimed) n++;
    }
    return n;
}

int claimedQuests(Campaign const& c) {
    auto set = loadSet(claimedKey(c));
    int n = 0;
    for (auto const& q : c.quests) n += set.contains(q.id) && questState(c, q).done ? 1 : 0;
    return n;
}

// ---- step claims ----

static std::string stepsKey(Campaign const& c) { return "steps-" + c.id; }
static std::string stepsKey(Level const& level) {
    auto const& campaigns = getCampaigns();
    return level.campaign < campaigns.size() ? stepsKey(campaigns[level.campaign]) : std::string("steps-?");
}

static std::string stepEntry(Level const& level, int percent) { return fmt::format("{}-{}", level.id, percent); }

StepState stepState(Level const& level, int percent) {
    auto const& campaigns = getCampaigns();
    if (level.campaign >= campaigns.size() || !isUnlocked(campaigns[level.campaign], level.chapter)) return StepState::Locked;
    if (bestProgress(level) < percent) return StepState::Open;
    // Claimed only while still valid (reached, chapter open); the saved claim is never erased.
    return loadSet(stepsKey(level)).contains(stepEntry(level, percent)) ? StepState::Claimed : StepState::Ready;
}

bool claimStep(Level const& level, int percent) {
    if (stepState(level, percent) != StepState::Ready) return false;
    auto set = loadSet(stepsKey(level));
    set.insert(stepEntry(level, percent));
    saveSet(stepsKey(level), set);
    return true;
}

// Calls fn(level, percent, claimed) for every step of the campaign.
template <class F>
static void forEachStep(Campaign const& c, F&& fn) {
    auto claimed = loadSet(stepsKey(c));
    for (auto const& ch : c.chapters)
        for (auto const& lv : ch.levels)
            for (int t : stepThresholds(lv))
                fn(lv, t, claimed.contains(stepEntry(lv, t)) && isUnlocked(c, lv.chapter) && bestProgress(lv) >= t);
}

int claimableSteps(Campaign const& c) {
    int n = 0;
    forEachStep(c, [&](Level const& lv, int t, bool claimed) {
        if (!claimed && stepState(lv, t) == StepState::Ready) n++;
    });
    return n;
}

// ---- coin claims ----

static std::string coinsKey(Campaign const& c) { return "coins-" + c.id; }
static std::string coinEntry(Level const& level, int coin) { return fmt::format("{}-{}", level.id, coin); }

StepState coinState(Level const& level, int coin) {
    auto const& campaigns = getCampaigns();
    if (level.campaign >= campaigns.size()) return StepState::Locked;
    auto const& c = campaigns[level.campaign];
    if (!isUnlocked(c, level.chapter)) return StepState::Locked;
    if (!hasCoin(level.id, coin)) return StepState::Open;
    // Claimed only while still valid; the saved claim is never erased.
    return loadSet(coinsKey(c)).contains(coinEntry(level, coin)) ? StepState::Claimed : StepState::Ready;
}

bool claimCoin(Level const& level, int coin) {
    if (coinState(level, coin) != StepState::Ready) return false;
    auto key = coinsKey(getCampaigns()[level.campaign]);
    auto set = loadSet(key);
    set.insert(coinEntry(level, coin));
    saveSet(key, set);
    return true;
}

// Calls fn(level, coin, claimed) for every claimable coin of the campaign (none without XP).
template <class F>
static void forEachCoin(Campaign const& c, F&& fn) {
    if (!givesXP(c)) return;
    auto claimed = loadSet(coinsKey(c));
    for (auto const& ch : c.chapters)
        for (auto const& lv : ch.levels)
            for (int k = 1; k <= lv.coins; k++)
                fn(lv, k, claimed.contains(coinEntry(lv, k)) && isUnlocked(c, lv.chapter) && hasCoin(lv.id, k));
}

int claimableCoins(Campaign const& c) {
    int n = 0;
    forEachCoin(c, [&](Level const& lv, int k, bool claimed) {
        if (!claimed && coinState(lv, k) == StepState::Ready) n++;
    });
    return n;
}

int claimedCoins(Campaign const& c) {
    int n = 0;
    forEachCoin(c, [&](Level const&, int, bool claimed) { n += claimed ? 1 : 0; });
    return n;
}

int totalCoins(Campaign const& c) {
    int n = 0;
    forEachCoin(c, [&](Level const&, int, bool) { n++; });
    return n;
}

int claimedSteps(Campaign const& c) {
    int n = 0;
    forEachStep(c, [&](Level const&, int, bool claimed) { n += claimed ? 1 : 0; });
    return n;
}

int totalSteps(Campaign const& c) {
    int n = 0;
    forEachStep(c, [&](Level const&, int, bool) { n++; });
    return n;
}

// ---- XP: the main rank, for the big things ----

// The Long Climb (paged) gives no XP or mastery yet: how it should reward is still to be decided,
// and its big pools would flood the rank ladder.
bool givesXP(Campaign const& c) {
    return !isPaged(c);
}

// Beaten levels, cleared chapters and the finished campaign. Quests, stars, steps and coins go to
// the campaign's mastery instead.
int campaignXP(Campaign const& c) {
    if (!givesXP(c)) return 0;
    int xp = 0;
    bool all = true;
    for (auto const& ch : c.chapters) {
        for (auto const& lv : ch.levels) {
            if (isCompleted(lv)) xp += levelXP(lv);
        }
        if (isCleared(ch)) xp += chapterBonusXP(ch);
        else all = false;
    }
    if (all) xp += campaignBonusXP(c);
    return xp;
}

int campaignMaxXP(Campaign const& c) {
    if (!givesXP(c)) return 0;
    int xp = campaignBonusXP(c);
    for (auto const& ch : c.chapters) {
        for (auto const& lv : ch.levels) xp += levelXP(lv);
        xp += chapterBonusXP(ch);
    }
    return xp;
}

int totalXP() {
    int xp = 0;
    for (auto const& c : getCampaigns()) xp += campaignXP(c);
    xp += medalsXP();
    return xp;
}

// ---- ranks: 12 titles, 3 divisions each ----

static constexpr std::array<char const*, 12> TITLES = {
    "Initiate", "Wanderer", "Climber", "Challenger", "Veteran", "Elite",
    "Master", "Grandmaster", "Legend", "Mythic", "Ascended", "Transcendent",
};
static constexpr int DIVISIONS = 3;
static constexpr int MAX_RANK = static_cast<int>(TITLES.size()) * DIVISIONS;

// XP to go from rank n to n+1, rounded to 50: each one a little bigger than the last (about 200
// at the start, 12k around Legend, 21k at the very top). Everything the five campaigns give
// (levels, clears and medals, ~118k) ends around Legend II on purpose: Mythic and above wait for
// the campaigns still to come (Transcendent I ~272k).
static int xpForRank(int rank) {
    double k = rank;
    return roundTo(150.0 + 45.0 * k + 16.0 * k * k, 50);
}

int titleCount() { return static_cast<int>(TITLES.size()); }
int titleIndex(int rank) { return std::clamp((rank - 1) / DIVISIONS, 0, titleCount() - 1); }
int titleMinRank(int index) { return std::clamp(index, 0, titleCount() - 1) * DIVISIONS + 1; }
std::string titleName(int index) { return TITLES[std::clamp(index, 0, titleCount() - 1)]; }
int maxRank() { return MAX_RANK; }

int rankDivision(int rank) {
    return DIVISIONS - (std::clamp(rank, 1, MAX_RANK) - 1) % DIVISIONS;
}

std::string rankTitle(int rank) {
    static constexpr char const* ROMAN[] = { "", "I", "II", "III" };
    return fmt::format("{} {}", titleName(titleIndex(rank)), ROMAN[rankDivision(rank)]);
}

int nextTitleRank(int rank) {
    int next = titleMinRank(titleIndex(rank) + 1);
    return next > rank ? next : 0;
}

RankInfo rankFor(int xp) {
    RankInfo info;
    info.totalXP = xp;
    int rank = 1;
    int left = xp;
    while (rank < MAX_RANK && left >= xpForRank(rank)) {
        left -= xpForRank(rank);
        rank++;
    }
    info.rank = rank;
    info.maxed = rank == MAX_RANK;
    info.xpIntoRank = info.maxed ? 1 : left;
    info.xpForNext = info.maxed ? 1 : xpForRank(rank);
    info.title = rankTitle(rank);
    return info;
}

// ---- campaign mastery: the small goals ----

// Stars are worth 2 (a campaign beat), each claimed step and coin 1, a claimed quest about one
// point per 250 XP its definition lists (1-12).
static constexpr int STAR_POINTS = 2;

int questPoints(Quest const& q) {
    return std::max(1, static_cast<int>(std::lround(q.xp / 250.0)));
}

int masteryPoints(Campaign const& c) {
    if (!givesXP(c)) return 0;
    int points = countStars(c) * STAR_POINTS + claimedSteps(c) + claimedCoins(c);
    auto claimed = loadSet(claimedKey(c));
    for (auto const& q : c.quests) {
        // A saved claim counts only while the achievement still holds (see questState).
        if (claimed.contains(q.id) && questState(c, q).done) points += questPoints(q);
    }
    return points;
}

int maxMasteryPoints(Campaign const& c) {
    if (!givesXP(c)) return 0;
    int points = countLevels(c) * STAR_POINTS + totalSteps(c) + totalCoins(c);
    for (auto const& q : c.quests) points += questPoints(q);
    return points;
}

// Seven tiers, each further apart; the last one is everything.
static constexpr std::array<std::pair<double, char const*>, 7> MASTERY_TIERS = { {
    { .05, "Novice" },
    { .15, "Apprentice" },
    { .30, "Adept" },
    { .45, "Expert" },
    { .62, "Master" },
    { .80, "Champion" },
    { 1.0, "Paragon" },
} };

int masteryTierCount() { return static_cast<int>(MASTERY_TIERS.size()); }

std::string masteryTierName(Campaign const& c, int tier) {
    if (tier <= 0) return "Unranked";
    int i = std::min(tier, masteryTierCount()) - 1;
    // The campaign's own names when it has all seven.
    if (c.masteryNames.size() == MASTERY_TIERS.size()) return c.masteryNames[i];
    return MASTERY_TIERS[i].second;
}

int masteryTierStart(int tier, int max) {
    if (tier <= 0) return 0;
    return std::max(1, static_cast<int>(std::ceil(MASTERY_TIERS[tier - 1].first * max)));
}

MasteryInfo masteryFor(Campaign const& c) {
    MasteryInfo info;
    info.points = masteryPoints(c);
    info.max = maxMasteryPoints(c);
    if (info.max <= 0) return info;    while (info.tier < masteryTierCount() && info.points >= masteryTierStart(info.tier + 1, info.max)) info.tier++;
    info.tierMin = masteryTierStart(info.tier, info.max);
    info.nextMin = info.tier < masteryTierCount() ? masteryTierStart(info.tier + 1, info.max) : info.max;
    info.name = masteryTierName(c, info.tier);
    return info;
}

}
