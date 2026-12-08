#pragma once

#include <Geode/Geode.hpp>
#include <string>
#include <vector>

// Campaign data: loaded once from resources/<campaign>.json.
namespace ascent {

struct Level {
    int id = 0;
    std::string name;
    std::string creator;
    std::string difficulty; // easy, medium, hard, insane, extreme
    double tier = 0;        // GDDL tier
    int coins = 0;          // verified (silver) user coins
    // Where the level sits (set on load).
    size_t campaign = 0;
    size_t chapter = 0;
};

struct Chapter {
    std::string name;
    std::string subtitle;
    std::string description;
    std::vector<Level> levels;
    // The campaign's goal: drawn apart at the end of the map (the summit), with its own look.
    bool finale = false;
    // Top GDDL tags of its levels ("Timings", "Wave"...): what the chapter trains.
    std::vector<std::string> trains;
    // Pool chapters: beat `goal` of the levels to clear it (0 = all of them).
    int goal = 0;
    // Map page (paged campaigns only).
    size_t page = 0;
};

// Quest types:
//   beat_count       beat `count` levels of the campaign
//   beat_difficulty  beat `count` levels of `difficulty`
//   clear_chapter    clear chapter `chapter` (1-based)
//   beat_levels      beat every level in `ids`
//   beat_tier        beat `count` levels of tier >= `tier`
//   clear_campaign   clear every chapter
//   collect_coins    collect `count` silver coins in the levels of `ids` (summed)
struct Quest {
    std::string id;
    std::string name;
    std::string description;
    std::string type;
    int count = 1;
    std::string difficulty;
    int chapter = 0;
    double tier = 0;
    std::vector<int> ids;
    int xp = 100;
};

struct Theme {
    cocos2d::ccColor3B primary { 255, 255, 255 };
    cocos2d::ccColor3B secondary { 40, 40, 40 };
    cocos2d::ccColor3B background { 60, 60, 60 };
    int backgroundID = 1;
    bool ascending = false;     // map path goes up instead of down
    std::string particles = "embers"; // ambient particles (see EmberField)
    // Shape of the map: "rows" (snaking rows), "funnel", "switchback", "soundwave", "flow" or "steps" (MapLayout.cpp).
    std::string layout = "rows";
    // Visual style: decorations, path and node look ("inferno", "summit", "sonic", "blood", "temple" or "default").
    // Each is a file in src/styles/.
    std::string style = "default";
    std::string font = "bigFont.fnt";    // titles (any GD .fnt, e.g. gjFont26.fnt)
    cocos2d::ccColor3B accent { 255, 220, 90 };  // highlights, cleared nodes
    cocos2d::ccColor3B panel { 40, 40, 60 };     // popup and card background tint
};

// A campaign's own medal (definition "medals": { "complete": {...}, "perfect": {...} }).
struct CampaignMedal {
    std::string name;
    std::string description;
};

// One page of a paged campaign's map (The Long Climb: one per difficulty), stacked vertically.
struct Page {
    std::string name;     // "Easy Demons"
    std::string subtitle; // "Tiers 1-5"
    Theme theme;          // the page's own look (the campaign theme with the page's overrides)
};

struct Campaign {
    std::string id;
    std::string name;
    std::string subtitle;
    std::string description;
    Theme theme;
    CampaignMedal completeMedal; // finishing the campaign
    CampaignMedal perfectMedal;  // every campaign star in it
    // Its own names for the 7 mastery tiers (definition "mastery": [...]); empty = the generic ones.
    std::vector<std::string> masteryNames;
    std::vector<Chapter> chapters;
    std::vector<Quest> quests;
    // Paged campaigns: chapters spread over several map pages (Chapter::page). Empty = one map.
    std::vector<Page> pages;
};

bool isPaged(Campaign const& campaign);
// The look of a chapter: its page's theme in a paged campaign, else the campaign's.
Theme const& themeFor(Campaign const& campaign, size_t chapter);
// Levels to beat to clear the chapter: its goal, or every level.
int chapterGoal(Chapter const& chapter);
// Levels beaten toward the goal (completed, capped at the goal).
int countProgress(Chapter const& chapter);
int countProgress(Campaign const& campaign);
int countGoal(Campaign const& campaign);

// Where you are on the road: chapters cleared out of all of them ("3 / 8 chapters").
std::string journeyText(Campaign const& campaign);

std::vector<Campaign> const& getCampaigns();

// Beaten in normal mode in GD, wherever it was played.
bool isBeaten(Level const& level);
// Counts for the campaign: beaten, and its chapter is unlocked. Levels beaten in a locked
// chapter start counting as soon as the chapter unlocks.
bool isCompleted(Level const& level);
// Campaign star: beaten (normal mode, no start pos) while its chapter was unlocked.
bool isStarred(Level const& level);
void addStar(Level const& level);
int countStars(Chapter const& chapter);
int countStars(Campaign const& campaign);
// Called when a level is completed: stars it in every campaign where its chapter is open.
// Returns the number of new stars.
int recordCampaignBeat(int levelID);
Level const* findLevel(Campaign const& campaign, int levelID);
int countCompleted(Chapter const& chapter);
bool isCleared(Chapter const& chapter);
// Chapter 0 is always unlocked. Chapter i unlocks when every earlier chapter is beaten (up to its goal).
bool isUnlocked(Campaign const& campaign, size_t chapter);
int countCompleted(Campaign const& campaign);
int countLevels(Campaign const& campaign);
// First chapter that isn't cleared, or chapters.size() if everything is done.
size_t currentChapter(Campaign const& campaign);
// Best normal-mode percent from the saved level, or -1 if the level isn't downloaded.
int bestPercent(int levelID);
// Silver coins collected in a level (0 if it isn't downloaded).
int coinsCollected(int levelID);
// Whether silver coin 1-3 of a level is collected (false if the level isn't downloaded).
bool hasCoin(int levelID, int coin);
// Silver coins in a chapter: collected (counted once the chapter is open) and verified total.
int chapterCoins(Chapter const& chapter);
int chapterMaxCoins(Chapter const& chapter);
// Levels marked as favorites (a heart on their row; saved as "favorites": comma-separated IDs).
bool isFavorite(int levelID);
void toggleFavorite(int levelID);

// The campaign's goal level: the last level of a finale chapter, or of the last chapter.
Level const& goalLevel(Campaign const& campaign);

// GJDifficultySprite value for a demon difficulty name.
int difficultyFace(std::string const& difficulty);
int difficultyRank(std::string const& difficulty);
std::string hardestDifficulty(Chapter const& chapter);
// The difficulty most of the chapter's levels have (ties: the harder one).
std::string commonDifficulty(Chapter const& chapter);
std::string toRoman(int n);
std::string idList(std::vector<Level> const& levels);
std::string formatNumber(int n);

}
