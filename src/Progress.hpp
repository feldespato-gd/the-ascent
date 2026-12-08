#pragma once

#include "Campaign.hpp"

// XP, ranks, quests and "what's new since you last looked".
// XP (the main rank) comes from beaten levels, cleared chapters and campaigns, and medals; quests,
// stars, steps and coins raise each campaign's mastery. Both are always derived, never stored.
namespace ascent {

int levelXP(Level const& level);
int chapterBonusXP(Chapter const& chapter);
int campaignBonusXP(Campaign const& campaign);

// ---- Steps: % milestones on the way to beating a big demon ----
// Easy and medium demons: 50%. Hard: 30, 60. Insane: 25, 50, 75. Extreme: 20, 40, 60, 80.
std::vector<int> stepThresholds(Level const& level);
// Best normal-mode % seen for the level: GD's saved best or the one we remembered
// (kept even if the level is deleted). 100 once beaten.
int bestProgress(Level const& level);
// Steps reached (all of them once the level is beaten).
int stepsReached(Level const& level);
// The next step to reach, or 0 when all are reached (or the level has none).
int nextStep(Level const& level);
// nextStep for a level ID, wherever it sits in the campaigns (0 if it's in none).
int nextStepAnywhere(int levelID);
// Remembers a new best % for a level (called from PlayLayer on a new best).
void recordPercent(int levelID, int percent);
// Copies GD's saved best % of every campaign level into our own record.
void syncBestPercents();
// Writes the saved data to disk now (claims, stars, favorites), so a crash or a force-quit
// later in the session cannot lose them. Geode would otherwise save only when the game closes.
void saveNow();

// Step claims, like quests: a step counts toward mastery once it's claimed in the Progress window.
// Saved as "steps-<campaign>" ("levelID-percent" entries).
enum class StepState {
    Locked,  // the level's chapter is locked (the step can be reached, but not claimed yet)
    Open,    // not reached yet
    Ready,   // reached, can be claimed
    Claimed,
};
StepState stepState(Level const& level, int percent);
// Marks the step as claimed. Returns false if it isn't ready.
bool claimStep(Level const& level, int percent);
int claimableSteps(Campaign const& campaign);
int claimedSteps(Campaign const& campaign);
int totalSteps(Campaign const& campaign);

// Coin claims, like steps: each verified silver coin you collect counts once claimed in the
// Coins window. Saved as "coins-<campaign>" ("levelID-coin" entries, coin 1-3). Campaigns
// without XP (The Long Climb) have none to claim.
StepState coinState(Level const& level, int coin);
bool claimCoin(Level const& level, int coin);
int claimableCoins(Campaign const& campaign);
int claimedCoins(Campaign const& campaign);
int totalCoins(Campaign const& campaign);

struct QuestState {
    int current = 0;
    int target = 1;
    bool done = false;
    bool claimed = false;
};
QuestState questState(Campaign const& campaign, Quest const& quest);
// Marks the quest as claimed. Returns false if it isn't done or was already claimed.
bool claimQuest(Campaign const& campaign, Quest const& quest);
int claimableQuests(Campaign const& campaign);
int claimedQuests(Campaign const& campaign);

// False for The Long Climb (paged) for now: no XP, mastery, steps, medals or profile stats from it.
bool givesXP(Campaign const& campaign);
int campaignXP(Campaign const& campaign);
int campaignMaxXP(Campaign const& campaign);
int totalXP();

// Ranks: 12 titles of 3 divisions each (Legend III, II, I), rank 1 to 36.
struct RankInfo {
    int rank = 1;
    std::string title; // "Legend II"
    int xpIntoRank = 0;
    int xpForNext = 1;
    int totalXP = 0;
    bool maxed = false; // Transcendent I
};
RankInfo rankFor(int xp);
std::string rankTitle(int rank);
int maxRank();
// 3, 2 or 1 (III, II, I): the division within the rank's title.
int rankDivision(int rank);
// The 12 titles as a ladder: index 0 (Initiate) to 11 (Transcendent).
int titleCount();
int titleIndex(int rank);
int titleMinRank(int index);
std::string titleName(int index);
// Next rank that gives a new title, or 0 if none.
int nextTitleRank(int rank);

// Campaign mastery: stars, claimed steps, coins and quests as points, in 7 tiers (Novice to
// Paragon; Paragon = everything). Tier 0 = unranked.
int questPoints(Quest const& quest);
int masteryPoints(Campaign const& campaign);
int maxMasteryPoints(Campaign const& campaign);
int masteryTierCount();
std::string masteryTierName(Campaign const& campaign, int tier);
struct MasteryInfo {
    int tier = 0;
    std::string name = "Unranked";
    int points = 0;
    int max = 0;
    int tierMin = 0; // points where the current tier starts
    int nextMin = 0; // points for the next tier (max at the top)
};
MasteryInfo masteryFor(Campaign const& campaign);
// Points where a tier starts, for a campaign with max points in all.
int masteryTierStart(int tier, int max);

// A line of the claim popup (quests, steps, coins): what was claimed and the mastery it gave.
struct ProgressEvent {
    enum class Type { LevelBeaten, QuestReady, MasteryUp };
    Type type;
    std::string text;
    int points = 0;
};

}
