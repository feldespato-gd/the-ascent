#pragma once

#include "Campaign.hpp"

// Medals: milestones across all campaigns, each with a rarity and an XP reward.
// Like XP, they're derived from completions, stars and claimed quests, never stored.
// Only "seen" is saved, to mark new medals.
namespace ascent {

enum class Rarity { Common, Rare, Epic, Legendary };

struct Medal {
    std::string id;          // stable: saved in seen-medals
    std::string name;
    std::string description;
    Rarity rarity = Rarity::Common;
    char const* icon = "GJ_completesIcon_001.png";
    int current = 0;
    int target = 1;
    bool earned = false;
};

std::vector<Medal> computeMedals();
int medalXP(Rarity rarity);
// XP from every earned medal (part of totalXP).
int medalsXP();
// Earned medals the player hasn't looked at in the medal case yet.
int unseenMedals();
bool isMedalSeen(std::string const& id);
void markMedalsSeen();

char const* rarityName(Rarity rarity);
cocos2d::ccColor3B rarityColor(Rarity rarity);

}
