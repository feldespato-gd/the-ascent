#pragma once

#include "Campaign.hpp"

#include <Geode/Geode.hpp>

#include <utility>
#include <vector>

// Where a campaign's chapters sit on its map and where the road between them runs
// (Theme::layout picks the shape). Used by CampaignMapLayer.
namespace ascent {

struct MapLayout {
    // One position per chapter, in order.
    std::vector<cocos2d::CCPoint> nodes;
    // Points the road passes through, nodes included, each tagged with the chapter whose stretch
    // it is on (the stretch from chapter i to i + 1 belongs to i). The map draws a smooth curve
    // through them.
    std::vector<std::pair<cocos2d::CCPoint, size_t>> road;
};

MapLayout layoutMap(Campaign const& campaign, cocos2d::CCSize win);

// Paged campaigns: every page is one screen, stacked upward (page p spans y = p * win.height to
// (p + 1) * win.height). Each page's chapters snake up in rows; a finale page holds its goal
// alone in the middle. The road climbs out of the top of each page into the next one.
MapLayout layoutPagedMap(Campaign const& campaign, cocos2d::CCSize win);

}
