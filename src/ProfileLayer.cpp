#include "Layers.hpp"
#include "Ui.hpp"
#include "styles/StyleKit.hpp"

#include <random>

using namespace geode::prelude;

// Profile: your rank emblem, the ladder of titles, and the medal case.
namespace ascent {

static Theme const PROFILE_THEME {
    .primary = { 170, 110, 255 },
    .secondary = { 30, 20, 50 },
    .background = { 45, 30, 80 },
    .backgroundID = 1,
};

static constexpr int MEDALS_PER_PAGE = 12; // 4 x 3
static constexpr CCSize CELL_SIZE { 70.f, 54.f };

// The backdrop: a night sky from deep navy to violet with faint twinkling stars, and two dark
// mountain ranges along the bottom, behind the title ladder (the climb, like the logo).
static CCNode* createBackdrop(CCSize win) {
    auto node = CCNode::create();
    auto sky = CCLayerGradient::create({ 8, 6, 22, 255 }, { 46, 22, 78, 255 }); // top first
    sky->setContentSize(win);
    node->addChild(sky);

    std::mt19937 rng(7);
    auto rnd = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); };
    for (int i = 0; i < 46; i++) {
        auto star = ui::createDisc(rnd(.4f, 1.1f), { 225, 215, 255 }, 0);
        star->setPosition({ rnd(0.f, win.width), rnd(win.height * .3f, win.height) });
        GLubyte peak = static_cast<GLubyte>(rnd(90.f, 210.f));
        float period = rnd(1.6f, 3.4f);
        star->setOpacity(static_cast<GLubyte>(peak * rnd(.2f, 1.f)));
        ui::kit::runLoopAfter(star, rnd(0.f, 3.f), CCSequence::create(
            CCFadeTo::create(period, peak), CCFadeTo::create(period, static_cast<GLubyte>(peak * .25f)), nullptr));
        node->addChild(star);
    }

    // Glow on the horizon, then the far and the near range (baked: smooth ridges).
    auto glow = CCLayerGradient::create({ 120, 60, 170, 0 }, { 120, 60, 170, 70 });
    glow->setContentSize({ win.width, 110.f });
    node->addChild(glow);
    auto range = [&](float base, float height, int peaks, ccColor3B color, unsigned seed) {
        std::mt19937 r(seed);
        auto rr = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(r); };
        auto canvas = CCNode::create();
        canvas->setContentSize({ win.width, base + height + 4.f });
        auto draw = CCDrawNode::create();
        std::vector<CCPoint> ridge;
        float step = win.width / peaks;
        for (int i = 0; i <= peaks * 2; i++) {
            float x = i * step / 2 + rr(-step * .12f, step * .12f);
            // Peaks and saddles in turn, rising a little toward the right (the climb).
            float lift = height * (.75f + .25f * x / win.width);
            float y = base + (i % 2 ? lift * rr(.7f, 1.f) : lift * rr(.25f, .5f));
            ridge.push_back({ std::clamp(x, 0.f, win.width), y });
        }
        auto fill = ccColor4F { color.r / 255.f, color.g / 255.f, color.b / 255.f, 1.f };
        for (size_t i = 0; i + 1 < ridge.size(); i++) {
            // Quads down to the bottom, each a touch wider so no seam shows.
            float x1 = ridge[i + 1].x + (i + 2 < ridge.size() ? .5f : 0.f);
            CCPoint q[] = { { ridge[i].x, 0.f }, ridge[i], { x1, ridge[i + 1].y }, { x1, 0.f } };
            draw->drawPolygon(q, 4, fill, 0.f, { 0, 0, 0, 0 });
        }
        canvas->addChild(draw);
        auto sprite = ui::bakeSmooth(canvas, canvas->getContentSize());
        if (sprite) {
            sprite->setAnchorPoint({ .5f, 0.f });
            sprite->setPosition({ win.width / 2, 0.f });
            node->addChild(sprite);
        }
    };
    range(0.f, 92.f, 7, { 30, 18, 52 }, 3);
    range(0.f, 62.f, 9, { 14, 9, 28 }, 11);
    return node;
}

// A 1 pt line fading out at both ends, centered on a point.
static void addDivider(CCNode* parent, CCPoint center, float width, ccColor3B color, GLubyte alpha) {
    for (int side = -1; side <= 1; side += 2) {
        auto line = CCLayerGradient::create({ color.r, color.g, color.b, 0 }, { color.r, color.g, color.b, alpha }, { side * 1.f, 0.f });
        line->setContentSize({ width / 2, 1.f });
        line->setPosition({ side < 0 ? center.x - width / 2 : center.x, center.y - .5f });
        parent->addChild(line);
    }
}

// A dark rounded panel with a thin rim, baked smooth.
static CCNode* createPanel(CCSize size, ccColor3B rim, GLubyte rimAlpha = 255) {
    auto canvas = CCNode::create();
    canvas->setContentSize({ size.width + 4.f, size.height + 4.f });
    auto draw = CCDrawNode::create();
    draw->setPosition({ 2.f, 2.f });
    float a = rimAlpha / 255.f;
    ui::fillRoundedRect(draw, { -1.f, -1.f, size.width + 2.f, size.height + 2.f }, 9.f, { rim.r / 255.f * a, rim.g / 255.f * a, rim.b / 255.f * a, a });
    ui::fillRoundedRect(draw, { 0.f, 0.f, size.width, size.height }, 8.f, { .03f, .025f, .07f, .86f });
    canvas->addChild(draw);
    auto sprite = ui::bakeSmooth(canvas, canvas->getContentSize());
    return sprite ? static_cast<CCNode*>(sprite) : static_cast<CCNode*>(canvas);
}

ProfileLayer* ProfileLayer::create() {
    auto ret = new ProfileLayer();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

void ProfileLayer::open() {
    auto scene = CCScene::create();
    scene->addChild(ProfileLayer::create());
    CCDirector::get()->pushScene(CCTransitionFade::create(.5f, scene));
}

bool ProfileLayer::init() {
    if (!CCLayer::init()) return false;
    this->setID("ProfileLayer"_spr);
    auto win = CCDirector::get()->getWinSize();

    this->addChild(createBackdrop(win), -2);
    this->addChild(ui::EmberField::create(PROFILE_THEME.primary, .2f), -1);

    auto title = CCLabelBMFont::create("Your Ascent", "goldFont.fnt");
    title->setPosition({ win.width / 2, win.height - 22.f });
    title->setScale(.9f);
    this->addChild(title);
    // A thin ornament under the title: two fading lines and a diamond.
    float ornY = win.height - 36.f;
    for (int side = -1; side <= 1; side += 2) {
        auto line = CCLayerGradient::create({ 255, 210, 110, 0 }, { 255, 210, 110, 170 }, { 1.f, 0.f });
        line->setContentSize({ 70.f, 1.f });
        if (side < 0) line->setPosition({ win.width / 2 - 78.f, ornY - .5f });
        else {
            line->setVector({ -1.f, 0.f });
            line->setPosition({ win.width / 2 + 8.f, ornY - .5f });
        }
        this->addChild(line);
    }
    auto diamond = CCSprite::createWithSpriteFrameName("checkpoint_01_shine_001.png");
    diamond->setScale(5.f / diamond->getContentHeight());
    diamond->setColor({ 255, 215, 120 });
    diamond->setPosition({ win.width / 2, ornY });
    this->addChild(diamond);

    auto menu = CCMenu::create();
    menu->setPosition({ 0, 0 });
    this->addChild(menu, 5);
    auto back = CCMenuItemSpriteExtra::create(
        CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"), this, menu_selector(ProfileLayer::onBack)
    );
    back->setPosition({ 25.f, win.height - 25.f });
    menu->addChild(back);

    m_medals = computeMedals();
    this->setKeypadEnabled(true);
    this->build();
    return true;
}

void ProfileLayer::build() {
    if (m_content) m_content->removeFromParent();
    // Laid out for a 16:9 screen (569 points wide); on narrower ones (16:10, 4:3) the panels
    // and the ladder are built at that width and scaled down to fit, centered vertically.
    auto real = CCDirector::get()->getWinSize();
    CCSize win { std::max(real.width, 569.f), real.height };
    float fit = real.width / win.width;
    auto rank = rankFor(totalXP());
    int tier = titleIndex(rank.rank);
    auto tierColor = ui::titleColor(tier);

    m_content = CCMenu::create();
    m_content->ignoreAnchorPointForPosition(false);
    m_content->setAnchorPoint({ 0.f, 0.f });
    m_content->setContentSize(win);
    m_content->setScale(fit);
    m_content->setPosition({ 0.f, real.height * (1.f - fit) / 2 });
    this->addChild(m_content, 2);

    auto panel = [&](CCPoint center, CCSize size, ccColor3B rim, GLubyte rimAlpha) {
        auto bg = createPanel(size, rim, rimAlpha);
        bg->setPosition(center);
        m_content->addChild(bg, -1);
    };

    // ---- Left: emblem, title, XP
    float lx = 112.f;
    float top = win.height - 56.f; // panel tops clear of the back arrow
    panel({ lx, top - 93.f }, { 178.f, 194.f }, ui::lerpColor(tierColor, { 255, 255, 255 }, .15f), 200);

    // Behind the emblem: a soft glow in the league color and slow-turning light rays.
    CCPoint emblemPos { lx, top - 48.f };
    auto light = ui::lerpColor(tierColor, { 255, 255, 255 }, .3f);
    auto rays = CCSprite::createWithSpriteFrameName("shineBurst_001.png");
    rays->setScale(112.f / rays->getContentWidth());
    rays->setColor(light);
    rays->setOpacity(55);
    rays->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
    rays->setPosition(emblemPos);
    rays->runAction(CCRepeatForever::create(CCRotateBy::create(40.f, 360.f)));
    m_content->addChild(rays);
    auto glow = ui::kit::createSoftGlow(54.f, light, 75);
    glow->setPosition(emblemPos);
    m_content->addChild(glow);

    auto emblem = ui::createRankEmblem(rank.rank, 34.f);
    emblem->setPosition(emblemPos);
    m_content->addChild(emblem);

    auto titleLabel = CCLabelBMFont::create(rank.title.c_str(), "goldFont.fnt");
    titleLabel->limitLabelWidth(170.f, .8f, .3f);
    // Lifted toward white: goldFont's gold gradient muddies dark league colors (iron read olive).
    titleLabel->setColor(ui::lerpColor(tierColor, { 255, 255, 255 }, .5f));
    titleLabel->setPosition({ lx, top - 104.f });
    m_content->addChild(titleLabel);

    auto rankLabel = CCLabelBMFont::create(fmt::format("Rank {} / {}", rank.rank, maxRank()).c_str(), "bigFont.fnt");
    rankLabel->setScale(.35f);
    rankLabel->setOpacity(200);
    rankLabel->setPosition({ lx, top - 122.f });
    m_content->addChild(rankLabel);

    auto bar = ui::createProgressBar(160.f, float(rank.xpIntoRank) / rank.xpForNext, tierColor);
    bar->setPosition({ lx, top - 140.f });
    m_content->addChild(bar);
    auto xp = CCLabelBMFont::create(
        (rank.maxed ? std::string("Top rank") : fmt::format("{} / {} XP", formatNumber(rank.xpIntoRank), formatNumber(rank.xpForNext))).c_str(), "bigFont.fnt"
    );
    xp->setScale(.25f);
    xp->setPosition(bar->getPosition());
    m_content->addChild(xp);

    addDivider(m_content, { lx, top - 149.f }, 150.f, light, 110);
    int nextTitle = nextTitleRank(rank.rank);
    auto next = CCLabelBMFont::create(
        // The next title's name stays a surprise until you reach it.
        nextTitle ? fmt::format("New title at rank {}", nextTitle).c_str() : "Highest title reached!",
        "chatFont.fnt"
    );
    next->limitLabelWidth(166.f, .6f, .3f);
    next->setOpacity(210);
    next->setPosition({ lx, top - 158.f });
    m_content->addChild(next);

    auto total = CCLabelBMFont::create(fmt::format("Total: {} XP", formatNumber(rank.totalXP)).c_str(), "goldFont.fnt");
    total->setScale(.42f);
    total->setPosition({ lx, top - 174.f });
    m_content->addChild(total);

    auto statsSpr = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
    statsSpr->setScale(.6f);
    auto stats = CCMenuItemSpriteExtra::create(statsSpr, this, menu_selector(ProfileLayer::onStats));
    stats->setPosition({ lx + 80.f, top - 10.f });
    m_content->addChild(stats);

    // ---- Right: medal case
    float gx = 210.f, gw = win.width - gx - 18.f;
    float gcx = gx + gw / 2;
    panel({ gcx, top - 93.f }, { gw, 194.f }, { 120, 90, 190 }, 150);

    int earned = 0;
    for (auto const& m : m_medals) if (m.earned) earned++;
    auto medalsTitle = CCLabelBMFont::create(fmt::format("Medals {}/{}", earned, m_medals.size()).c_str(), "goldFont.fnt");
    medalsTitle->setScale(.5f);
    medalsTitle->setPosition({ gcx, top - 10.f });
    m_content->addChild(medalsTitle);
    addDivider(m_content, { gcx, top - 21.f }, gw - 40.f, { 170, 140, 230 }, 120);

    int pages = std::max(1, static_cast<int>((m_medals.size() + MEDALS_PER_PAGE - 1) / MEDALS_PER_PAGE));
    m_page = std::clamp(m_page, 0, pages - 1);
    for (int i = 0; i < MEDALS_PER_PAGE; i++) {
        size_t index = static_cast<size_t>(m_page * MEDALS_PER_PAGE + i);
        if (index >= m_medals.size()) break;
        auto const& medal = m_medals[index];
        auto cell = CCMenuItemSpriteExtra::create(
            this->createMedalCell(medal, medal.earned && !isMedalSeen(medal.id)), this, menu_selector(ProfileLayer::onMedal)
        );
        cell->setTag(static_cast<int>(index));
        cell->m_scaleMultiplier = 1.08f;
        int col = i % 4, row = i / 4;
        cell->setPosition({ gcx + (col - 1.5f) * (CELL_SIZE.width + 6.f), top - 50.f - row * CELL_SIZE.height });
        m_content->addChild(cell);
    }
    if (pages > 1) {
        for (int dir = -1; dir <= 1; dir += 2) {
            int target = m_page + dir;
            if (target < 0 || target >= pages) continue;
            auto spr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
            spr->setScale(.45f);
            spr->setFlipX(dir > 0);
            auto arrow = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ProfileLayer::onPage));
            arrow->setTag(target);
            arrow->setPosition({ dir < 0 ? gx + 10.f : gx + gw - 10.f, top - 104.f });
            m_content->addChild(arrow);
        }
        auto pageLabel = CCLabelBMFont::create(fmt::format("{}/{}", m_page + 1, pages).c_str(), "bigFont.fnt");
        pageLabel->setScale(.28f);
        pageLabel->setOpacity(170);
        pageLabel->setAnchorPoint({ 1.f, .5f });
        pageLabel->setPosition({ gx + gw - 10.f, top - 10.f });
        m_content->addChild(pageLabel);
    }

    // ---- Bottom: the title ladder, one emblem per title. Titles not reached yet are dark
    // silhouettes with a "?": what comes next is a surprise until you get there.
    float ly = 36.f;
    float ey = ly + 3.f; // emblems sit a bit above the row's middle, clear of the names
    int count = titleCount();
    float spacing = std::min(46.f, (win.width - 40.f) / count);
    // Your title stands in a glow of its color.
    {
        float x = win.width / 2 + (tier - (count - 1) / 2.f) * spacing;
        auto glow = ui::kit::createSoftGlow(24.f, ui::lerpColor(tierColor, { 255, 255, 255 }, .3f), 110);
        glow->setPosition({ x, ey });
        m_content->addChild(glow);
    }
    for (int i = 0; i < count; i++) {
        float x = win.width / 2 + (i - (count - 1) / 2.f) * spacing;
        bool reached = i <= tier;
        if (reached) {
            // Passed titles show their last division (I), the current one your division.
            auto e = ui::createRankEmblem(i == tier ? rank.rank : titleMinRank(i) + 2, 12.f);
            e->setPosition({ x, ey });
            m_content->addChild(e);
        }
        else {
            // Unreached: the emblem's pre-drawn dark shape with a rim in a muted hint of its
            // league color, so each title still looks grander than the last (wings, crown,
            // rays...), but its name and colors stay a surprise.
            auto e = ui::createRankEmblem(titleMinRank(i), 12.f, true);
            e->setPosition({ x, ey });
            m_content->addChild(e);
            auto mystery = CCLabelBMFont::create("?", "bigFont.fnt");
            mystery->setScale(.4f);
            mystery->setColor({ 120, 110, 150 });
            mystery->setPosition({ x, ey + 1.f });
            m_content->addChild(mystery);
        }
        if (i == tier) {
            auto mark = CCDrawNode::create();
            CCPoint tri[] = { { x - 4.f, ey + 23.f }, { x + 4.f, ey + 23.f }, { x, ey + 18.f } };
            mark->drawPolygon(tri, 3, { 1.f, 1.f, 1.f, .95f }, 0.f, { 0, 0, 0, 0 });
            m_content->addChild(mark);
        }
        auto name = CCLabelBMFont::create(reached ? titleName(i).c_str() : "???", "bigFont.fnt");
        name->limitLabelWidth(spacing - 4.f, .2f, .1f);
        name->setPosition({ x, ly - 25.f });
        name->setColor(reached ? ui::lerpColor(ui::titleColor(i), { 255, 255, 255 }, .3f) : ccColor3B { 130, 130, 140 });
        m_content->addChild(name);
    }
}

CCNode* ProfileLayer::createMedalCell(Medal const& medal, bool isNew) {
    // One plate per medal. Its rarity shows even while locked: the rim is steel (Common), blue
    // (Rare), purple with corner gems (Epic) or a double gold rim that shines (Legendary), muted
    // until earned. Earned: the plate lights up in that color with a glow behind the medal.
    // Locked: the medal is a dark silhouette of itself, a ring around it fills with progress.
    auto node = CCNode::create();
    node->setContentSize(CELL_SIZE);
    node->setAnchorPoint({ .5f, .5f });
    auto color = rarityColor(medal.rarity);
    bool earned = medal.earned;
    auto rimColor = earned ? color : ui::lerpColor(color, { 60, 55, 80 }, .55f);
    auto pm = [](ccColor3B c, float a) { return ccColor4F { c.r / 255.f * a, c.g / 255.f * a, c.b / 255.f * a, a }; };
    auto clear = ccColor4F { 0.f, 0.f, 0.f, 0.f };

    CCSize size { CELL_SIZE.width - 6.f, CELL_SIZE.height - 6.f }; // gaps between cells
    auto bakePlate = [&](bool rimOnly) -> CCSprite* {
        auto canvas = CCNode::create();
        canvas->setContentSize({ size.width + 4.f, size.height + 4.f });
        auto draw = CCDrawNode::create();
        draw->setPosition({ 2.f, 2.f });
        auto body = earned ? ui::lerpColor({ 14, 10, 28 }, color, .16f) : ccColor3B { 12, 9, 24 };
        float rimA = earned ? .9f : .7f;
        if (rimOnly) {
            // Only the gold lines, as outlines (for the Legendary shine).
            auto outline = [&](CCRect r, float radius, float width) {
                std::vector<CCPoint> pts;
                CCPoint centers[] = {
                    { r.getMaxX() - radius, r.getMaxY() - radius }, { r.getMinX() + radius, r.getMaxY() - radius },
                    { r.getMinX() + radius, r.getMinY() + radius }, { r.getMaxX() - radius, r.getMinY() + radius },
                };
                for (int q = 0; q < 4; q++) {
                    for (int i = 0; i <= 6; i++) {
                        float a = 1.5707963f * (q + i / 6.f);
                        pts.push_back(centers[q] + CCPoint { std::cos(a), std::sin(a) } * radius);
                    }
                }
                for (size_t i = 0; i < pts.size(); i++) draw->drawSegment(pts[i], pts[(i + 1) % pts.size()], width, pm(rimColor, 1.f));
            };
            outline({ -.4f, -.4f, size.width + .8f, size.height + .8f }, 6.4f, .45f);
            outline({ 1.65f, 1.65f, size.width - 3.3f, size.height - 3.3f }, 4.9f, .3f);
        }
        else {
            ui::fillRoundedRect(draw, { -.8f, -.8f, size.width + 1.6f, size.height + 1.6f }, 6.8f, pm(rimColor, rimA));
            ui::fillRoundedRect(draw, { 0.f, 0.f, size.width, size.height }, 6.f, pm(body, 1.f));
            if (medal.rarity == Rarity::Legendary) {
                // The second gold line, thin and close to the rim (further in it would crowd the text).
                ui::fillRoundedRect(draw, { 1.4f, 1.4f, size.width - 2.8f, size.height - 2.8f }, 5.f, pm(rimColor, rimA));
                ui::fillRoundedRect(draw, { 1.9f, 1.9f, size.width - 3.8f, size.height - 3.8f }, 4.5f, pm(body, 1.f));
            }
            if (medal.rarity == Rarity::Epic) {
                // A small gem in each corner.
                for (float gx : { 5.f, size.width - 5.f }) {
                    for (float gy : { 5.f, size.height - 5.f }) {
                        CCPoint gem[] = { { gx, gy + 2.2f }, { gx + 2.2f, gy }, { gx, gy - 2.2f }, { gx - 2.2f, gy } };
                        draw->drawPolygon(gem, 4, pm(rimColor, rimA), 0.f, clear);
                    }
                }
            }
        }
        canvas->addChild(draw);
        return ui::bakeSmooth(canvas, canvas->getContentSize());
    };
    if (auto plate = bakePlate(false)) {
        plate->setPosition({ CELL_SIZE.width / 2, CELL_SIZE.height / 2 });
        node->addChild(plate);
    }
    if (earned && medal.rarity == Rarity::Legendary) {
        // The shine: an additive copy of the gold lines breathing slowly.
        if (auto shine = bakePlate(true)) {
            shine->setPosition({ CELL_SIZE.width / 2, CELL_SIZE.height / 2 });
            shine->setBlendFunc({ GL_ONE, GL_ONE });
            shine->setOpacityModifyRGB(true);
            shine->setOpacity(0);
            shine->runAction(CCRepeatForever::create(CCSequence::create(
                CCEaseSineInOut::create(CCFadeTo::create(1.6f, 170)), CCEaseSineInOut::create(CCFadeTo::create(1.6f, 0)), nullptr)));
            node->addChild(shine);
        }
    }

    // The medal: its disc centered at `disc`; the icon node sits .2 r lower (the ribbon hangs).
    float const R = 10.5f;
    CCPoint disc { CELL_SIZE.width / 2, CELL_SIZE.height - 20.f };
    CCPoint iconPos { disc.x, disc.y - R * .2f };
    if (earned) {
        auto glow = ui::kit::createSoftGlow(21.f, color, 80);
        glow->setPosition(disc);
        node->addChild(glow);
        auto icon = ui::createMedalIcon(medal, R);
        icon->setPosition(iconPos);
        node->addChild(icon);
    }
    else {
        // Progress: a ring around the medal, filled clockwise from the top.
        float k = medal.target > 0 ? std::clamp(float(medal.current) / medal.target, 0.f, 1.f) : 0.f;
        float ringR = 13.f;
        auto canvas = CCNode::create();
        canvas->setContentSize({ ringR * 2.f + 4.f, ringR * 2.f + 4.f });
        auto draw = CCDrawNode::create();
        CCPoint c { ringR + 2.f, ringR + 2.f };
        constexpr int SEGS = 48;
        auto at = [&](float t) {
            float a = 3.14159265f / 2.f - t * 2.f * 3.14159265f;
            return c + CCPoint { std::cos(a), std::sin(a) } * ringR;
        };
        for (int i = 0; i < SEGS; i++) {
            draw->drawSegment(at(float(i) / SEGS), at(float(i + 1) / SEGS), .9f, pm({ 34, 28, 52 }, 1.f));
        }
        auto fillColor = ui::lerpColor(color, { 255, 255, 255 }, .2f);
        int filled = static_cast<int>(std::round(k * SEGS));
        for (int i = 0; i < filled; i++) {
            draw->drawSegment(at(float(i) / SEGS), at(float(i + 1) / SEGS), .9f, pm(fillColor, 1.f));
        }
        canvas->addChild(draw);
        if (auto ring = ui::bakeSmooth(canvas, canvas->getContentSize())) {
            ring->setPosition(disc);
            node->addChild(ring);
        }
        // The medal as a dark silhouette of itself with a thin rim in a muted hint of its rarity
        // color, drawn directly (smooth; an alpha-tested silhouette has jagged edges).
        auto icon = ui::createMedalIcon(medal, R, true);
        icon->setPosition(iconPos);
        node->addChild(icon);
    }

    // Name: white once earned, grey while locked. Under it the rarity in its color (muted while
    // locked) and the count while it is in progress.
    auto name = CCLabelBMFont::create(medal.name.c_str(), "bigFont.fnt");
    name->limitLabelWidth(CELL_SIZE.width - 18.f, .27f, .12f);
    name->setPosition({ CELL_SIZE.width / 2, 15.5f });
    name->setColor(earned ? ccColor3B { 255, 255, 255 } : ccColor3B { 150, 150, 165 });
    node->addChild(name);

    auto rarity = CCLabelBMFont::create(rarityName(medal.rarity), "bigFont.fnt");
    rarity->setScale(.17f);
    rarity->setColor(earned ? color : ui::lerpColor(color, { 120, 115, 140 }, .45f));
    CCLabelBMFont* count = nullptr;
    if (!earned && medal.target > 1) {
        count = CCLabelBMFont::create(fmt::format("{}/{}", medal.current, medal.target).c_str(), "bigFont.fnt");
        count->setScale(.17f);
        count->setColor({ 175, 175, 190 });
    }
    float gap = 4.f;
    float total = rarity->getScaledContentWidth() + (count ? gap + count->getScaledContentWidth() : 0.f);
    float x0 = CELL_SIZE.width / 2 - total / 2;
    rarity->setAnchorPoint({ 0.f, .5f });
    rarity->setPosition({ x0, 8.f });
    node->addChild(rarity);
    if (count) {
        count->setAnchorPoint({ 0.f, .5f });
        count->setPosition({ x0 + rarity->getScaledContentWidth() + gap, 8.f });
        node->addChild(count);
    }

    if (isNew) {
        auto tag = CCLabelBMFont::create("NEW", "bigFont.fnt");
        tag->setScale(.25f);
        tag->setColor({ 255, 230, 90 });
        tag->setRotation(-15.f);
        tag->setPosition({ CELL_SIZE.width / 2 + 20.f, CELL_SIZE.height - 11.f });
        node->addChild(tag, 3);
    }
    return node;
}

void ProfileLayer::keyBackClicked() {
    this->onBack(nullptr);
}

void ProfileLayer::onBack(CCObject*) {
    // NEW tags were shown; they go away next time.
    markMedalsSeen();
    CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade);
}

void ProfileLayer::onPage(CCObject* sender) {
    m_page = sender->getTag();
    this->build();
}

namespace {

// One medal up close: the medal glowing in its rarity color, name, rarity and XP, what it asks,
// then a progress bar or "Earned".
class MedalPopup : public geode::Popup {
public:
    static MedalPopup* create(Medal const& medal) {
        auto ret = new MedalPopup();
        if (ret->init(medal)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

protected:
    bool init(Medal const& m) {
        float w = 250.f, h = 200.f;
        if (!Popup::init(w, h, ui::PANEL_TEXTURE)) return false;
        fixButtonMenu(m_buttonMenu, { w, h });
        auto color = rarityColor(m.rarity);
        m_bgSprite->setColor(ui::lerpColor({ 30, 22, 52 }, color, .12f));

        // Medal in a glow (dim while not earned), slow rays behind earned ones.
        CCPoint iconPos { w / 2, h - 52.f };
        if (m.earned) {
            auto rays = CCSprite::createWithSpriteFrameName("shineBurst_001.png");
            rays->setScale(96.f / rays->getContentWidth());
            rays->setColor(color);
            rays->setOpacity(70);
            rays->setBlendFunc({ GL_SRC_ALPHA, GL_ONE });
            rays->setPosition(iconPos);
            rays->runAction(CCRepeatForever::create(CCRotateBy::create(30.f, 360.f)));
            m_mainLayer->addChild(rays);
        }
        auto glow = ui::kit::createSoftGlow(46.f, color, m.earned ? 110 : 35);
        glow->setPosition(iconPos);
        m_mainLayer->addChild(glow);
        auto icon = ui::createMedalIcon(m, 22.f);
        icon->setPosition(iconPos);
        m_mainLayer->addChild(icon);

        auto name = CCLabelBMFont::create(m.name.c_str(), "goldFont.fnt");
        name->limitLabelWidth(w - 50.f, .75f, .3f);
        name->setPosition({ w / 2, h - 98.f });
        if (!m.earned) name->setColor({ 190, 190, 200 });
        m_mainLayer->addChild(name);

        // "COMMON MEDAL  +100 XP": rarity in its color, XP in gold.
        auto rarity = CCLabelBMFont::create(fmt::format("{} medal", rarityName(m.rarity)).c_str(), "bigFont.fnt");
        rarity->setScale(.3f);
        rarity->setColor(color);
        auto xp = CCLabelBMFont::create(fmt::format("+{} XP", medalXP(m.rarity)).c_str(), "bigFont.fnt");
        xp->setScale(.3f);
        xp->setColor({ 255, 215, 90 });
        float gap = 10.f;
        float rowW = rarity->getScaledContentWidth() + gap + xp->getScaledContentWidth();
        rarity->setAnchorPoint({ 0.f, .5f });
        rarity->setPosition({ w / 2 - rowW / 2, h - 118.f });
        xp->setAnchorPoint({ 0.f, .5f });
        xp->setPosition({ rarity->getPositionX() + rarity->getScaledContentWidth() + gap, h - 118.f });
        m_mainLayer->addChild(rarity);
        m_mainLayer->addChild(xp);

        addDivider(m_mainLayer, { w / 2, h - 130.f }, w - 70.f, color, 140);

        auto desc = CCLabelBMFont::create(m.description.c_str(), "chatFont.fnt");
        desc->limitLabelWidth(w - 40.f, .7f, .35f);
        desc->setPosition({ w / 2, h - 145.f });
        m_mainLayer->addChild(desc);

        float y = 28.f;
        if (m.earned) {
            auto check = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
            check->setScale(14.f / check->getContentHeight());
            auto earned = CCLabelBMFont::create("Earned", "goldFont.fnt");
            earned->setScale(.55f);
            earned->setColor(ui::CLEARED_COLOR);
            float total = 14.f + 6.f + earned->getScaledContentWidth();
            check->setPosition({ w / 2 - total / 2 + 7.f, y });
            earned->setAnchorPoint({ 0.f, .5f });
            earned->setPosition({ w / 2 - total / 2 + 20.f, y });
            m_mainLayer->addChild(check);
            m_mainLayer->addChild(earned);
        }
        else {
            float k = m.target > 0 ? std::clamp(float(m.current) / m.target, 0.f, 1.f) : 0.f;
            float barW = 150.f;
            auto track = ui::createPill({ barW, 8.f }, { 20, 16, 34 });
            track->setPosition({ w / 2, y });
            m_mainLayer->addChild(track);
            if (k > 0.f) {
                float fw = std::max(barW * k, 8.f);
                auto fill = ui::createPill({ fw, 8.f }, ui::lerpColor(color, { 255, 255, 255 }, .2f));
                fill->setPosition({ w / 2 - barW / 2 + fw / 2, y });
                m_mainLayer->addChild(fill);
            }
            auto count = CCLabelBMFont::create(fmt::format("{} / {}", m.current, m.target).c_str(), "bigFont.fnt");
            count->setScale(.3f);
            count->setPosition({ w / 2, y + 13.f });
            m_mainLayer->addChild(count);
        }
        return true;
    }
};

}

void ProfileLayer::onMedal(CCObject* sender) {
    auto index = static_cast<size_t>(sender->getTag());
    if (index >= m_medals.size()) return;
    if (auto popup = MedalPopup::create(m_medals[index])) popup->show();
}

// The stats window: total XP, demons beaten (a difficulty face per count) and a few totals.
struct Stats {
    int xp = 0;
    std::array<int, 5> beaten {};
    int all = 0, total = 0, stars = 0, quests = 0, questsTotal = 0;
    int medals = 0, medalsTotal = 0, campaignsDone = 0, campaigns = 0;
};

class StatsPopup : public geode::Popup {
public:
    static StatsPopup* create(Stats const& s) {
        auto ret = new StatsPopup();
        if (ret->init(s)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

protected:
    bool init(Stats const& s) {
        float w = 300.f, h = 236.f;
        if (!Popup::init(w, h, ui::PANEL_TEXTURE)) return false;
        fixButtonMenu(m_buttonMenu, { w, h });
        m_bgSprite->setColor({ 30, 22, 52 });
        auto gold = ccColor3B { 255, 215, 90 };

        auto title = CCLabelBMFont::create("Stats", "goldFont.fnt");
        title->setScale(.8f);
        title->setPosition({ w / 2, h - 22.f });
        m_mainLayer->addChild(title);

        // Total XP, big.
        auto xpLabel = CCLabelBMFont::create("Total XP", "bigFont.fnt");
        xpLabel->setScale(.3f);
        xpLabel->setColor({ 190, 180, 215 });
        xpLabel->setPosition({ w / 2, h - 44.f });
        m_mainLayer->addChild(xpLabel);
        auto xp = CCLabelBMFont::create(formatNumber(s.xp).c_str(), "goldFont.fnt");
        xp->setScale(.7f);
        xp->setPosition({ w / 2, h - 60.f });
        m_mainLayer->addChild(xp);
        addDivider(m_mainLayer, { w / 2, h - 76.f }, w - 70.f, { 170, 140, 230 }, 120);

        // Demons beaten: one face per difficulty with its count under it.
        auto demons = CCLabelBMFont::create(fmt::format("Demons beaten  {} / {}", s.all, s.total).c_str(), "bigFont.fnt");
        demons->setScale(.32f);
        demons->setPosition({ w / 2, h - 90.f });
        m_mainLayer->addChild(demons);
        char const* names[] = { "easy", "medium", "hard", "insane", "extreme" };
        float gap = 46.f;
        for (int i = 0; i < 5; i++) {
            float x = w / 2 + (i - 2) * gap;
            auto face = ui::createFace(names[i]);
            face->setScale(26.f / face->getContentHeight());
            face->setPosition({ x, h - 114.f });
            if (s.beaten[i] == 0) face->setOpacity(110);
            m_mainLayer->addChild(face);
            auto count = CCLabelBMFont::create(std::to_string(s.beaten[i]).c_str(), "bigFont.fnt");
            count->setScale(.32f);
            if (s.beaten[i] == 0) count->setColor({ 150, 150, 165 });
            count->setPosition({ x, h - 136.f });
            m_mainLayer->addChild(count);
        }
        addDivider(m_mainLayer, { w / 2, h - 150.f }, w - 70.f, { 170, 140, 230 }, 120);

        // The totals: label on the left, value on the right.
        struct Row { char const* label; std::string value; ccColor3B color; };
        Row rows[] = {
            { "Campaign stars", fmt::format("{} / {}", s.stars, s.total), gold },
            { "Achievements", fmt::format("{} / {}", s.quests, s.questsTotal), { 120, 220, 255 } },
            { "Medals", fmt::format("{} / {}", s.medals, s.medalsTotal), { 220, 150, 255 } },
            { "Campaigns complete", fmt::format("{} / {}", s.campaignsDone, s.campaigns), { 255, 170, 90 } },
        };
        float left = 50.f, right = w - 50.f, y = h - 166.f;
        for (auto const& r : rows) {
            auto label = CCLabelBMFont::create(r.label, "bigFont.fnt");
            label->setScale(.3f);
            label->setAnchorPoint({ 0.f, .5f });
            label->setPosition({ left, y });
            m_mainLayer->addChild(label);
            auto value = CCLabelBMFont::create(r.value.c_str(), "bigFont.fnt");
            value->setScale(.3f);
            value->setColor(r.color);
            value->setAnchorPoint({ 1.f, .5f });
            value->setPosition({ right, y });
            m_mainLayer->addChild(value);
            y -= 15.f;
        }
        return true;
    }
};

void ProfileLayer::onStats(CCObject*) {
    // Demons beaten across all campaigns, by difficulty.
    std::array<int, 5> beaten {};
    int all = 0, total = 0, campaigns = 0, campaignsDone = 0, quests = 0, questsTotal = 0, stars = 0;
    for (auto const& c : getCampaigns()) {
        if (!givesXP(c)) continue; // The Long Climb: not in the stats yet
        for (auto const& ch : c.chapters) {
            for (auto const& lv : ch.levels) {
                total++;
                if (isCompleted(lv)) {
                    all++;
                    beaten[difficultyRank(lv.difficulty)]++;
                }
            }
        }
        campaigns++;
        if (currentChapter(c) >= c.chapters.size()) campaignsDone++;
        quests += claimedQuests(c);
        stars += countStars(c);
        questsTotal += static_cast<int>(c.quests.size());
    }
    int medalsEarned = 0;
    for (auto const& m : m_medals) if (m.earned) medalsEarned++;

    Stats s;
    s.xp = rankFor(totalXP()).totalXP;
    s.beaten = beaten;
    s.all = all;
    s.total = total;
    s.stars = stars;
    s.quests = quests;
    s.questsTotal = questsTotal;
    s.medals = medalsEarned;
    s.medalsTotal = static_cast<int>(m_medals.size());
    s.campaignsDone = campaignsDone;
    s.campaigns = campaigns;
    if (auto popup = StatsPopup::create(s)) popup->show();
}

}
