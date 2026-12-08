#include "Ui.hpp"
#include "styles/StyleKit.hpp"

#include <unordered_map>

using namespace geode::prelude;
using namespace ascent::ui::kit;

// Per-campaign looks: the public entry points (declared in Ui.hpp) pick the campaign's style
// (Theme::style) and delegate to it. Each style lives in src/styles/<Name>.cpp.
namespace ascent::ui {

static Style const& styleFor(Theme const& theme) {
    static auto const styles = [] {
        std::unordered_map<std::string, std::unique_ptr<Style>> map;
        map["default"] = makeDefaultStyle();
        map["inferno"] = makeInfernoStyle();
        map["summit"] = makeSummitStyle();
        map["sonic"] = makeSonicStyle();
        map["blood"] = makeBloodStyle();
        map["temple"] = makeTempleStyle();
        return map;
    }();
    auto it = styles.find(theme.style);
    if (it == styles.end()) {
        log::warn("Unknown campaign style '{}', using default", theme.style);
        return *styles.at("default");
    }
    return *it->second;
}

CCLabelBMFont* createTitle(std::string const& text, Theme const& theme, float height, float maxWidth) {
    auto label = CCLabelBMFont::create(text.c_str(), theme.font.c_str());
    if (!label) label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
    float h = std::max(label->getContentSize().height, 1.f);
    float scale = height / h;
    if (maxWidth > 0.f && label->getContentSize().width * scale > maxWidth) {
        scale = maxWidth / std::max(label->getContentSize().width, 1.f);
    }
    label->setScale(scale);
    return label;
}

CCNode* createMapDecor(Theme const& theme, CCPoint goal) {
    auto node = CCNode::create();
    node->setID("decor"_spr);
    styleFor(theme).addMapDecor(node, theme, goal);
    return node;
}

CCNode* createGoalCrown(float width) {
    auto crown = ui::createCrown(width);
    crown->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineInOut::create(CCMoveBy::create(1.2f, { 0.f, 2.f })),
        CCEaseSineInOut::create(CCMoveBy::create(1.2f, { 0.f, -2.f })),
        nullptr
    )));
    auto node = CCNode::create();
    node->addChild(crown);
    return node;
}

CCNode* createFinaleMarker(Theme const& theme, float radius) {
    // Static, no glow: a thin, smooth double ring in the accent color.
    auto node = CCNode::create();
    node->addChild(createArcRing(radius + 3.f, c4(theme.accent, .9f)));
    node->addChild(createArcRing(radius + 7.f, c4(theme.accent, .5f)));
    return node;
}

CCNode* createClearedRing(Theme const& theme, float radius, bool perfect) {
    auto node = CCNode::create();
    if (perfect) {
        node->addChild(createArcRing(radius + 2.f, c4(PERFECT_COLOR, .95f)));
        node->addChild(createArcRing(radius + 5.f, c4(PERFECT_COLOR, .45f)));
    }
    else {
        node->addChild(createArcRing(radius + 2.f, c4(lerpColor(theme.accent, { 255, 255, 255 }, .5f), .6f)));
    }
    return node;
}

void drawPath(CCDrawNode* draw, std::vector<CCPoint> const& line, bool traveled, Theme const& theme) {
    if (line.size() < 2) return;
    styleFor(theme).drawPath(draw, line, traveled, theme);
}

CCSprite* createNodeBase(CCNode* top, NodeState state, Theme const& theme) {
    return styleFor(theme).createNodeBase(top, state, theme);
}

CCNode* createCurrentMarker(Theme const& theme) {
    return styleFor(theme).createCurrentMarker(theme);
}

CCNode* createCardDecor(Theme const& theme, CCSize size) {
    auto node = CCNode::create();
    node->setContentSize(size);
    styleFor(theme).addCardDecor(node, theme, size);
    return node;
}

CCNode* createScreenDecor(Theme const& theme, CCPoint goal) {
    auto node = CCNode::create();
    node->setID("screen-decor"_spr);
    styleFor(theme).addScreenDecor(node, theme, goal);
    return node;
}

}
