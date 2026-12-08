#pragma once

#include "../Layers.hpp"

#include <string>
#include <vector>

// Helpers shared by the popups in this folder.
namespace ascent::popups {

// Page and claim buttons rebuild the page they sit on, which removes the tapped button inside its
// own callback; the menu still reads it after the callback returns. Kept alive until the end of
// the frame.
void keepAlive(cocos2d::CCObject* sender);

// Wide popups (up to 420) fit 16:9, 16:10 and 4:3; on anything narrower (5:4, 400 points) the
// whole window is scaled down to fit.
void fitToScreen(cocos2d::CCNode* mainLayer, float width);

// Plays a sound effect unless sounds are off in the mod's settings.
void playSound(char const* file);

// "+1 mastery point", "+12 mastery points".
std::string pointsText(int points);

// After a claim: a banner line if the campaign reached a new mastery tier.
void addMasteryUp(std::vector<ProgressEvent>& events, Campaign const& campaign, int tierBefore);

}
