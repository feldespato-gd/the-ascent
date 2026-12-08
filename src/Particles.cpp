#include "Ui.hpp"
#include "styles/StyleKit.hpp"

#include <cmath>

using namespace geode::prelude;
using ascent::ui::kit::rnd;

// Ambient particles behind the menus (EmberField, declared in Ui.hpp). One spawn function per
// mode; Theme::particles picks the mode.
namespace ascent::ui {

namespace {

// Starting height: anywhere on screen while prewarming, else just above the top edge.
float topY(CCSize win, float startY, bool prewarm) {
    return prewarm ? startY + win.height * .2f : win.height + 4.f;
}

// Embers rising from the bottom and fading out.
void spawnEmber(CCNode* field, ccColor3B base, CCSize win, float startY, bool prewarm) {
    float size = 1.5f + rnd() * 2.5f;
    auto color = lerpColor(base, { 255, 220, 120 }, rnd() * .6f);
    auto ember = CCLayerColor::create({ color.r, color.g, color.b, 255 }, size, size);
    ember->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
    ember->setPosition({ rnd() * win.width, startY });
    ember->setOpacity(0);

    float dur = 4.f + rnd() * 3.f;
    if (prewarm) dur *= .6f;
    float rise = win.height * (.5f + rnd() * .5f);
    float drift = (rnd() - .5f) * 90.f;
    GLubyte peak = static_cast<GLubyte>(120 + rnd() * 135);
    ember->runAction(CCSequence::create(
        CCSpawn::create(
            CCEaseSineOut::create(CCMoveBy::create(dur, { drift, rise })),
            CCSequence::create(CCFadeTo::create(dur * .2f, peak), CCDelayTime::create(dur * .4f), CCFadeOut::create(dur * .4f), nullptr),
            nullptr
        ),
        CCRemoveSelf::create(),
        nullptr
    ));
    field->addChild(ember);
}

// Flakes drifting down and swaying in the wind.
void spawnSnow(CCNode* field, ccColor3B base, CCSize win, float startY, bool prewarm) {
    float size = 1.2f + rnd() * 2.2f;
    auto flake = CCLayerColor::create({ base.r, base.g, base.b, 255 }, size, size);
    float y = topY(win, startY, prewarm);
    flake->setPosition({ rnd() * (win.width + 60.f) - 30.f, y });
    flake->setOpacity(0);
    float speed = 10.f + rnd() * 16.f * (size / 2.f + .4f);
    float dur = (y + 10.f) / speed;
    float sway = 8.f + rnd() * 14.f;
    float period = 1.4f + rnd() * 1.6f;
    flake->runAction(CCSequence::create(CCMoveBy::create(dur, { -dur * 4.f, -(y + 10.f) }), CCRemoveSelf::create(), nullptr));
    flake->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineInOut::create(CCMoveBy::create(period, { sway, 0.f })),
        CCEaseSineInOut::create(CCMoveBy::create(period, { -sway, 0.f })),
        nullptr
    )));
    flake->runAction(CCFadeTo::create(.8f, static_cast<GLubyte>(90 + rnd() * 140)));
    field->addChild(flake);
}

// Ash: small soft grey flakes falling slowly, drifting sideways and tumbling, lighter and darker.
void spawnAsh(CCNode* field, ccColor3B base, CCSize win, float startY, bool prewarm) {
    auto flake = createDisc(.5f + rnd() * .9f, lerpColor(lerpColor(base, { 0, 0, 0 }, .5f), base, rnd()));
    float y = topY(win, startY, prewarm);
    flake->setPosition({ rnd() * (win.width + 80.f) - 40.f, y });
    flake->setOpacity(0);
    flake->setScaleX(flake->getScaleX() * (1.f + rnd() * .8f)); // flecks, not dots
    float speed = 7.f + rnd() * 9.f;
    float dur = (y + 10.f) / speed;
    float sway = 6.f + rnd() * 10.f;
    float period = 1.8f + rnd() * 1.8f;
    flake->runAction(CCSequence::create(CCMoveBy::create(dur, { dur * 3.f, -(y + 10.f) }), CCRemoveSelf::create(), nullptr));
    flake->runAction(CCRepeatForever::create(CCSequence::create(
        CCEaseSineInOut::create(CCMoveBy::create(period, { sway, 0.f })),
        CCEaseSineInOut::create(CCMoveBy::create(period, { -sway, 0.f })),
        nullptr
    )));
    flake->runAction(CCRepeatForever::create(CCRotateBy::create(2.f + rnd() * 3.f, rnd() < .5f ? 180.f : -180.f)));
    flake->runAction(CCFadeTo::create(1.2f, static_cast<GLubyte>(70 + rnd() * 120)));
    field->addChild(flake);
}

// Blood rain: smooth drops (stretched discs) falling fast and a little slanted, dark to bright red.
void spawnBlood(CCNode* field, ccColor3B base, CCSize win, float startY, bool prewarm) {
    float width = .9f + rnd() * .9f;
    auto drop = createDisc(width / 2.f, lerpColor(lerpColor(base, { 0, 0, 0 }, .45f), base, rnd()));
    drop->setScaleY(drop->getScaleX() * (4.f + rnd() * 6.f));
    float slant = .15f;
    drop->setRotation(std::atan(slant) * 180.f / kit::PI);
    float y = topY(win, startY, prewarm);
    drop->setPosition({ rnd() * (win.width + 60.f), y });
    drop->setOpacity(static_cast<GLubyte>(110 + rnd() * 130));
    float speed = 180.f + rnd() * 200.f;
    float fall = y + 20.f;
    drop->runAction(CCSequence::create(CCMoveBy::create(fall / speed, { -fall * slant, -fall }), CCRemoveSelf::create(), nullptr));
    field->addChild(drop);
}

// Sound pings: small rings popping up here and there and spreading out as they fade.
void spawnPing(CCNode* field, ccColor3B base, CCSize win, float, bool prewarm) {
    auto color = lerpColor(base, { 255, 255, 255 }, rnd() * .5f);
    auto ring = static_cast<CCNodeRGBA*>(kit::createArcRing(5.f + rnd() * 8.f, kit::c4(color, 1.f)));
    ring->setPosition({ rnd() * win.width, rnd() * win.height });
    ring->setScale(.2f);
    ring->setOpacity(0);
    float dur = 1.2f + rnd() * .9f;
    auto peak = static_cast<GLubyte>(70 + rnd() * 110);
    ring->runAction(CCSequence::create(
        CCDelayTime::create(prewarm ? rnd() * 2.f : 0.f),
        CCSpawn::create(
            CCEaseSineOut::create(CCScaleTo::create(dur, 1.f)),
            CCSequence::create(CCFadeTo::create(dur * .15f, peak), CCFadeOut::create(dur * .85f), nullptr),
            nullptr
        ),
        CCRemoveSelf::create(),
        nullptr
    ));
    field->addChild(ring);
}

}

EmberField* EmberField::create(ccColor3B color, float rate) {
    return create(color, rate, Mode::Embers);
}

EmberField* EmberField::create(Theme const& theme, float density) {
    if (theme.particles == "none") return create(theme.primary, 0.f, Mode::Embers); // stays empty
    if (theme.particles == "snow") return create({ 230, 240, 255 }, .1f / density, Mode::Snow);
    if (theme.particles == "pings") return create(theme.primary, .6f / density, Mode::Pings);
    if (theme.particles == "blood") return create(theme.primary, .05f / density, Mode::Blood);
    if (theme.particles == "ash") return create(theme.primary, .14f / density, Mode::Ash);
    return create(theme.primary, .09f / density, Mode::Embers);
}

EmberField* EmberField::create(ccColor3B color, float rate, Mode mode) {
    auto ret = new EmberField();
    if (ret->init(color, rate, mode)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool EmberField::init(ccColor3B color, float rate, Mode mode) {
    if (!CCNode::init()) return false;
    m_mode = mode;
    m_color = color;
    m_rate = rate;
    auto win = CCDirector::get()->getWinSize();
    this->setContentSize(win);
    if (rate <= 0.f || !Mod::get()->getSettingValue<bool>("particles")) return true; // none, or turned off: an empty node
    // Prewarm so the screen isn't empty when it opens.
    int prewarm = mode == Mode::Embers ? 25 : mode == Mode::Pings ? 3 : 60;
    for (int i = 0; i < prewarm; i++) this->spawn(rnd() * win.height * .8f, true);
    this->scheduleUpdate();
    return true;
}

void EmberField::update(float dt) {
    // Capped, so one long frame (a stall, dragging the window) doesn't spawn a burst.
    m_timer = std::min(m_timer + dt, m_rate * 3.f);
    while (m_timer > m_rate) {
        m_timer -= m_rate;
        this->spawn(-6.f, false);
    }
}

void EmberField::spawn(float startY, bool prewarm) {
    auto win = this->getContentSize();
    switch (m_mode) {
        case Mode::Embers: spawnEmber(this, m_color, win, startY, prewarm); break;
        case Mode::Snow: spawnSnow(this, m_color, win, startY, prewarm); break;
        case Mode::Pings: spawnPing(this, m_color, win, startY, prewarm); break;
        case Mode::Blood: spawnBlood(this, m_color, win, startY, prewarm); break;
        case Mode::Ash: spawnAsh(this, m_color, win, startY, prewarm); break;
    }
}

}
