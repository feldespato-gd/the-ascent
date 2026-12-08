#include "PopupKit.hpp"

using namespace geode::prelude;

namespace ascent {

void fixButtonMenu(CCMenu* menu, CCSize size) {
    // Popup centers m_buttonMenu on the screen; we want it to share m_mainLayer's coordinates.
    menu->ignoreAnchorPointForPosition(false);
    menu->setAnchorPoint({ 0, 0 });
    menu->setPosition({ 0, 0 });
    menu->setContentSize(size);
}

namespace popups {

void keepAlive(CCObject* sender) {
    if (!sender) return;
    sender->retain();
    sender->autorelease();
}

void fitToScreen(CCNode* mainLayer, float width) {
    float room = CCDirector::get()->getWinSize().width - 8.f;
    if (width > room) mainLayer->setScale(room / width);
}

void playSound(char const* file) {
    if (!settingOn("sounds")) return;
    FMODAudioEngine::sharedEngine()->playEffect(file);
}

std::string pointsText(int points) {
    return fmt::format("+{} mastery point{}", formatNumber(points), points == 1 ? "" : "s");
}

void addMasteryUp(std::vector<ProgressEvent>& events, Campaign const& c, int tierBefore) {
    auto mastery = masteryFor(c);
    if (mastery.tier > tierBefore) events.push_back({ ProgressEvent::Type::MasteryUp, fmt::format("{}: {}", c.name, mastery.name), 0 });
}

}

}
