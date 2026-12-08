#include "Ui.hpp"

using namespace geode::prelude;

namespace ascent::ui {

ccColor3B lerpColor(ccColor3B a, ccColor3B b, float t) {
    auto mix = [t](GLubyte x, GLubyte y) {
        return static_cast<GLubyte>(std::clamp(x + (y - x) * t, 0.f, 255.f));
    };
    return { mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b) };
}

void fillPolygon(CCDrawNode* draw, CCPoint center, float radius, int sides, ccColor4F color) {
    std::vector<CCPoint> verts;
    verts.reserve(sides);
    for (int i = 0; i < sides; i++) {
        float a = 1.5707963f + 6.2831853f * i / sides;
        verts.push_back({ center.x + std::cos(a) * radius, center.y + std::sin(a) * radius });
    }
    draw->drawPolygon(verts.data(), static_cast<unsigned int>(verts.size()), color, 0.f, { 0.f, 0.f, 0.f, 0.f });
}

void fillCircle(CCDrawNode* draw, CCPoint center, float radius, ccColor4F color) {
    int sides = std::clamp(static_cast<int>(radius * 2.5f), 10, 48);
    fillPolygon(draw, center, radius, sides, color);
}

CCSprite* createDisc(float radius, ccColor3B color, GLubyte opacity) {
    // GD's solid circle decoration: a smooth, antialiased disc (CCDrawNode polygons have jagged edges).
    auto disc = CCSprite::createWithSpriteFrameName("d_circle_02_001.png");
    disc->setScale(radius * 2.f / std::max(disc->getContentWidth(), 1.f));
    disc->setColor(color);
    disc->setOpacity(opacity);
    return disc;
}

// Flat white silhouette, made with GD's own rendering only (no custom shader): the node is
// drawn into a render texture, then a white layer keeps only where it drew (blend =
// destination alpha). alphaTest > 0 runs a sprite through cocos' built-in alpha-test shader
// first, for a crisp edge (the soft shadow under GD sprites would make a blurry outline).
static CCSprite* renderSilhouette(CCNode* node, CCSize canvas, float alphaTest, int passes = 1) {
    if (!node) return nullptr;
    auto rt = CCRenderTexture::create(static_cast<int>(canvas.width), static_cast<int>(canvas.height));
    if (!rt) return nullptr;

    auto program = alphaTest > 0 ? CCShaderCache::sharedShaderCache()->programForKey(kCCShader_PositionTextureColorAlphaTest) : nullptr;
    GLint alphaLoc = program ? glGetUniformLocation(program->getProgram(), kCCUniformAlphaTestValue) : -1;
    if (program) {
        program->use();
        program->setUniformLocationWith1f(alphaLoc, alphaTest);
        node->setShaderProgram(program);
    }
    node->setPosition(canvas / 2);

    auto white = CCLayerColor::create({ 255, 255, 255, 255 }, canvas.width, canvas.height);
    white->setBlendFunc({ GL_DST_ALPHA, GL_ZERO });

    rt->beginWithClear(0.f, 0.f, 0.f, 0.f);
    // Extra passes build up faint parts (additive rays), so they still show as a ghost.
    for (int i = 0; i < passes; i++) node->visit();
    white->visit();
    rt->end();
    if (program) {
        // Back to the default, for anything else that uses this shared shader.
        program->use();
        program->setUniformLocationWith1f(alphaLoc, 0.f);
    }

    // The sprite keeps the texture alive after the render texture goes away. The white is
    // premultiplied by its alpha, so setColor tints it to any color.
    auto out = CCSprite::createWithTexture(rt->getSprite()->getTexture());
    out->setFlipY(true);
    out->setBlendFunc({ GL_ONE, GL_ONE_MINUS_SRC_ALPHA });
    return out;
}

static CCSprite* createSilhouette(char const* frameName) {
    auto spr = CCSprite::createWithSpriteFrameName(frameName);
    if (!spr) return nullptr;
    auto size = spr->getContentSize();
    return renderSilhouette(spr, { size.width + 4.f, size.height + 4.f }, .45f);
}

CCSprite* createSilhouette(CCNode* node, CCSize canvas, float threshold) {
    return renderSilhouette(node, canvas, threshold, 4);
}

CCSprite* bakeSmooth(CCNode* node, CCSize canvas, bool additive) {
    // Draw-node shapes have hard, stair-stepped edges on screen. Rendered larger
    // into a texture and shown scaled down with linear filtering, their edges come out smooth.
    // A render texture is also scaled by the content scale factor (4 at High texture quality), so
    // a fixed 2x would give 8 px per point, far more than the screen shows. Aim for about 1.5x the
    // screen's own pixels per point instead (between 1x and 2x the points).
    auto director = CCDirector::get();
    auto view = director->getOpenGLView();
    float density = view ? view->getFrameSize().width / std::max(director->getWinSize().width, 1.f) : CC_CONTENT_SCALE_FACTOR();
    float const SS = std::clamp(1.5f * density / std::max(CC_CONTENT_SCALE_FACTOR(), .5f), 1.f, 2.f);
    if (!node) return nullptr;
    auto rt = CCRenderTexture::create(static_cast<int>(std::ceil(canvas.width * SS)), static_cast<int>(std::ceil(canvas.height * SS)));
    if (!rt) return nullptr;
    node->setAnchorPoint({ .5f, .5f });
    node->setScale(SS);
    node->setPosition({ canvas.width * SS / 2, canvas.height * SS / 2 });
    rt->beginWithClear(0.f, 0.f, 0.f, 0.f);
    node->visit();
    rt->end();
    auto texture = rt->getSprite()->getTexture();
    texture->setAntiAliasTexParameters();
    auto out = CCSprite::createWithTexture(texture);
    out->setFlipY(true);
    out->setScale(1.f / SS);
    // The render is premultiplied by alpha.
    out->setBlendFunc(additive ? ccBlendFunc { GL_ONE, GL_ONE } : ccBlendFunc { GL_ONE, GL_ONE_MINUS_SRC_ALPHA });
    return out;
}

CCNode* createCrown(float width) {
    // GD's crown only has its white border around the top (it's made to sit on a frame).
    // White silhouettes shifted down close the border around the bottom.
    auto node = CCNode::create();
    auto crown = CCSprite::createWithSpriteFrameName("gj_dailyCrown_001.png");
    float scale = width / std::max(crown->getContentWidth(), 1.f);
    crown->setScale(scale);
    float d = width * .03f;
    CCPoint offsets[] = { { 0.f, -d }, { -d * .5f, -d * .85f }, { d * .5f, -d * .85f }, { 0.f, -d * .5f } };
    // One render, shared by every copy.
    auto silhouette = createSilhouette("gj_dailyCrown_001.png");
    for (auto offset : offsets) {
        if (!silhouette) break;
        auto outline = CCSprite::createWithTexture(silhouette->getTexture());
        outline->setFlipY(true);
        outline->setBlendFunc({ GL_ONE, GL_ONE_MINUS_SRC_ALPHA });
        outline->setScale(scale);
        outline->setPosition(offset);
        node->addChild(outline);
    }
    node->addChild(crown);
    return node;
}


CCNode* createPill(CCSize size, ccColor3B color) {
    // Solid colors only: the round ends overlap the middle.
    auto node = CCNode::create();
    node->setContentSize(size);
    node->setAnchorPoint({ .5f, .5f });
    float r = size.height / 2;
    float width = std::max(size.width, size.height);
    auto mid = CCLayerColor::create({ color.r, color.g, color.b, 255 }, width - size.height, size.height);
    mid->setPosition({ r, 0.f });
    node->addChild(mid);
    for (float x : { r, width - r }) {
        auto end = createDisc(r, color);
        end->setPosition({ x, r });
        node->addChild(end);
    }
    return node;
}

void fillRoundedRect(CCDrawNode* draw, CCRect rect, float radius, ccColor4F color) {
    radius = std::min({ radius, rect.size.width / 2, rect.size.height / 2 });
    std::vector<CCPoint> verts;
    CCPoint centers[] = {
        { rect.getMaxX() - radius, rect.getMaxY() - radius }, { rect.getMinX() + radius, rect.getMaxY() - radius },
        { rect.getMinX() + radius, rect.getMinY() + radius }, { rect.getMaxX() - radius, rect.getMinY() + radius },
    };
    for (int corner = 0; corner < 4; corner++) {
        for (int i = 0; i <= 6; i++) {
            float a = 1.5707963f * (corner + i / 6.f);
            verts.push_back({ centers[corner].x + std::cos(a) * radius, centers[corner].y + std::sin(a) * radius });
        }
    }
    draw->drawPolygon(verts.data(), static_cast<unsigned int>(verts.size()), color, 0.f, { 0.f, 0.f, 0.f, 0.f });
}

CCNode* createCountBadge(int count) {
    auto node = CCNode::create();
    auto text = count > 9 ? std::string("9+") : std::to_string(count);
    float r = 6.5f;
    node->addChild(createDisc(r + 1.2f, { 0, 0, 0 }, 115));
    node->addChild(createDisc(r, { 220, 50, 50 }));
    auto shine = createDisc(r * .62f, { 255, 115, 115 }, 90);
    shine->setPosition({ 0.f, r * .25f });
    node->addChild(shine);
    auto num = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
    num->limitLabelWidth(r * 1.5f, .3f, .15f);
    num->setPosition({ 0.f, .5f });
    node->addChild(num);
    return node;
}

CCNode* createBackground(Theme const& theme) {
    auto win = CCDirector::get()->getWinSize();
    auto node = CCNode::create();
    node->setContentSize(win);
    node->setID("background"_spr);

    auto name = fmt::format("game_bg_{:02}_001.png", theme.backgroundID);
    CCSprite* bg = CCSprite::create(name.c_str());
    if (!bg) bg = CCSprite::create("GJ_gradientBG.png");
    if (bg) {
        float scale = std::max(win.width / bg->getContentWidth(), win.height / bg->getContentHeight());
        bg->setScale(scale);
        bg->setPosition(win / 2);
        bg->setColor(theme.background);
        node->addChild(bg);
    }

    // Darker at the top, lighter towards the glow at the bottom.
    auto shade = CCLayerGradient::create({ 0, 0, 0, 200 }, { 0, 0, 0, 70 });
    shade->setContentSize(win);
    node->addChild(shade);

    auto p = theme.primary;
    // Glow where the journey ends: below for a descent, above for an ascent.
    CCLayerGradient* glow;
    if (theme.ascending) {
        glow = CCLayerGradient::create({ p.r, p.g, p.b, 70 }, { p.r, p.g, p.b, 0 });
        glow->setPosition({ 0.f, win.height * .55f });
    }
    else {
        glow = CCLayerGradient::create({ p.r, p.g, p.b, 0 }, { p.r, p.g, p.b, 80 });
    }
    glow->setContentSize({ win.width, win.height * .45f });
    node->addChild(glow);

    // Side vignettes.
    auto left = CCLayerGradient::create({ 0, 0, 0, 150 }, { 0, 0, 0, 0 }, { 1, 0 });
    left->setContentSize({ 90.f, win.height });
    node->addChild(left);
    auto right = CCLayerGradient::create({ 0, 0, 0, 0 }, { 0, 0, 0, 150 }, { 1, 0 });
    right->setContentSize({ 90.f, win.height });
    right->setPosition({ win.width - 90.f, 0.f });
    node->addChild(right);

    return node;
}

CCNode* createProgressBar(float width, float pct, ccColor3B color) {
    pct = std::clamp(pct, 0.f, 1.f);
    auto node = CCNode::create();
    node->setAnchorPoint({ .5f, .5f });

    auto bg = CCSprite::create("GJ_progressBar_001.png");
    if (!bg) return node;
    auto texSize = bg->getContentSize();
    float scale = width / texSize.width;
    node->setContentSize({ width, texSize.height * scale });

    // A faint light rim so the empty bar still reads on dark panels.
    auto rim = CCSprite::create("GJ_progressBar_001.png");
    rim->setScaleX((width + 2.f) / texSize.width);
    rim->setScaleY(scale + 2.f / texSize.height);
    rim->setOpacity(45);
    rim->setPosition(node->getContentSize() / 2);
    node->addChild(rim);

    bg->setScale(scale);
    bg->setColor({ 0, 0, 0 });
    bg->setOpacity(125);
    bg->setPosition(node->getContentSize() / 2);
    node->addChild(bg);

    // Same trick GD uses: a slightly smaller copy, cut with setTextureRect.
    auto fill = CCSprite::create("GJ_progressBar_001.png");
    fill->setScaleX(scale * .992f);
    fill->setScaleY(scale * .86f);
    fill->setTextureRect({ 0, 0, texSize.width * pct, texSize.height });
    fill->setAnchorPoint({ 0.f, .5f });
    fill->setColor(color);
    fill->setPosition({ (width - texSize.width * scale * .992f) / 2, node->getContentHeight() / 2 });
    node->addChild(fill);
    return node;
}

char const* campaignStarFrame() {
    static constexpr auto name = "campaign-star.png"_spr;
    auto cache = CCSpriteFrameCache::get();
    // Re-added whenever the cache lost it (texture quality changes reload the sheets).
    if (!cache->m_pSpriteFrames->objectForKey(name)) {
        if (auto tex = CCTextureCache::get()->addImage(name, false)) {
            cache->addSpriteFrame(CCSpriteFrame::createWithTexture(tex, { { 0.f, 0.f }, tex->getContentSize() }), name);
        }
        else return "GJ_bigStar_001.png";
    }
    return name;
}

CCSprite* createFace(std::string const& difficulty, bool longName) {
    if (longName) return GJDifficultySprite::create(difficultyFace(difficulty), GJDifficultyName::Long);
    // The plain face, without the "DEMON" text GJDifficultySprite adds under it.
    return CCSprite::createWithSpriteFrameName(fmt::format("diffIcon_{:02}_btn_001.png", difficultyFace(difficulty)).c_str());
}

CCMenuItemSpriteExtra* createTextButton(
    char const* text, CCObject* target, SEL_MenuHandler callback, char const* bg, float scale
) {
    auto spr = ButtonSprite::create(text, "goldFont.fnt", bg, scale);
    return CCMenuItemSpriteExtra::create(spr, target, callback);
}

}
