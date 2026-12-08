#pragma once

#include "Campaign.hpp"
#include "MapLayout.hpp"
#include "Progress.hpp"
#include "Medals.hpp"

#include <functional>
#include <set>

namespace ascent {

// Opens GD's level browser with the given level IDs (same as a map pack).
void openLevels(std::string const& ids);

// A bool from the mod's settings (mod.json "settings").
inline bool settingOn(std::string_view key) {
    return geode::Mod::get()->getSettingValue<bool>(key);
}

// Campaign state around one level, taken right before GD records its completion.
struct ProgressSnapshot {
    struct Campaign {
        bool contains = false;
        bool completed = false;
        bool starred = false;
        bool chapterCleared = false;
        bool campaignDone = false;
        int steps = 0; // steps reached on the level
    };
    bool any = false; // the level is in some campaign
    std::vector<Campaign> campaigns; // same order as getCampaigns()
    int xp = 0;
    int rank = 1;
};
ProgressSnapshot snapshotProgress(int levelID);
// Checkpoints reached on the level in each campaign (same order as getCampaigns(), -1 where the
// level isn't in it). Cheap: a death only changes these, so the death hook keeps just them from
// before GD saves the new best and builds the full (costly) snapshot only after a real death.
std::vector<int> stepsSnapshot(int levelID);
// Shows the "level beaten" card (XP, star, chapter progress, rank up) a moment later, diffed
// against the snapshot. Nothing shows if nothing changed. beat: also give the campaign star
// then (again, if GD saved the completion only after levelComplete returned).
void queueBeatToast(int levelID, ProgressSnapshot before, bool beat = false);

// Explains campaign stars (the "?" next to star counters).
void showStarsInfo();
// A small "?" button that calls showStarsInfo.
CCMenuItemSpriteExtra* createStarsInfoButton();

// First screen: rank badge and one card per campaign.
class CampaignSelectLayer : public cocos2d::CCLayer {
public:
    static CampaignSelectLayer* create();
    static cocos2d::CCScene* scene();
    // Pushes the select screen on top of the current scene.
    static void open();

protected:
    bool init() override;
    void onEnter() override;
    void onEnterTransitionDidFinish() override;
    void keyBackClicked() override;

    void build();
    cocos2d::CCNode* createRankBadge();
    cocos2d::CCNode* createCard(size_t index);
    cocos2d::CCNode* createComingSoonCard();
    // The Long Climb's card: a gold frame around its whole sky and a ladder of its pages.
    cocos2d::CCNode* createClimbCard(size_t index);
    cocos2d::CCNode* createBanner(Theme const& theme, cocos2d::CCSize size, cocos2d::CCPoint pos);

    void onBack(cocos2d::CCObject*);
    void onInfo(cocos2d::CCObject*);
    void onRank(cocos2d::CCObject*);
    void onPage(cocos2d::CCObject* sender);
    void onCampaign(cocos2d::CCObject* sender);
    void onComingSoon(cocos2d::CCObject*);

    cocos2d::CCNode* m_content = nullptr;
    int m_page = 0;
};

// Profile: rank emblem, title ladder, stats and the medal case. Opened from the rank badge.
class ProfileLayer : public cocos2d::CCLayer {
public:
    static ProfileLayer* create();
    static void open();

protected:
    bool init() override;
    void keyBackClicked() override;

    void build();
    cocos2d::CCNode* createMedalCell(Medal const& medal, bool isNew);

    void onBack(cocos2d::CCObject*);
    void onStats(cocos2d::CCObject*);
    void onMedal(cocos2d::CCObject* sender);
    void onPage(cocos2d::CCObject* sender);

    cocos2d::CCNode* m_content = nullptr;
    std::vector<Medal> m_medals;
    int m_page = 0;
};

// The map of one campaign: chapters along a winding path.
class CampaignMapLayer : public cocos2d::CCLayer {
public:
    static CampaignMapLayer* create(size_t campaign);
    static cocos2d::CCScene* scene(size_t campaign);
    void build();

protected:
    using cocos2d::CCLayer::init;
    bool init(size_t campaign);
    void onEnter() override;
    void onEnterTransitionDidFinish() override;
    void keyBackClicked() override;

    // Chapters unlocked since the map was last shown: their lock shakes and breaks.
    void playUnlocks();
    void animateUnlock(size_t chapter, float delay);

    void drawRoad(cocos2d::CCDrawNode* draw, MapLayout const& layout);

    // Paged campaigns: the world holds every page stacked upward; showing a page slides it.
    void buildWorld();
    void showPage(int page, bool animate);
    void buildPageNav();

    void onBack(cocos2d::CCObject*);
    void onInfo(cocos2d::CCObject*);
    void onChapter(cocos2d::CCObject* sender);
    void onQuests(cocos2d::CCObject*);
    void onProgress(cocos2d::CCObject*);
    void onCoins(cocos2d::CCObject*);
    void onMastery(cocos2d::CCObject*);
    void onPageUp(cocos2d::CCObject*);
    void onPageDown(cocos2d::CCObject*);
    void onPageDot(cocos2d::CCObject* sender);

    size_t m_campaign = 0;
    cocos2d::CCNode* m_content = nullptr;  // header and buttons (fixed on screen)
    cocos2d::CCNode* m_nodes = nullptr;    // road and chapter nodes (in m_world when paged)
    cocos2d::CCNode* m_world = nullptr;    // paged campaigns: every page, stacked
    cocos2d::CCNode* m_pageNav = nullptr;  // paged campaigns: page name, arrows and dots
    int m_page = 0;
    // Where each chapter's lock sits (screen position, sprite scale), for the unlock animation.
    std::vector<std::pair<cocos2d::CCPoint, float>> m_lockSpots;
};

// Full screen for one chapter: its levels, their status, buttons to play them,
// Back returns to the map.
class ChapterLayer : public cocos2d::CCLayer {
public:
    static ChapterLayer* create(size_t campaign, size_t chapter);
    static cocos2d::CCScene* scene(size_t campaign, size_t chapter);

protected:
    using cocos2d::CCLayer::init;
    bool init(size_t campaign, size_t chapter);
    void onEnter() override;
    void keyBackClicked() override;

    void build();
    void buildFinale(cocos2d::CCMenu* buttons);
    // hearts: The Long Climb rows, with a favorite heart instead of XP.
    cocos2d::CCNode* createRow(Level const& level, bool unlocked, float width, float height, bool hearts);

    void onBack(cocos2d::CCObject*);
    void onPlayAll(cocos2d::CCObject*);
    void onLevel(cocos2d::CCObject* sender);
    void onFavorite(cocos2d::CCObject* sender);
    void onListPage(cocos2d::CCObject* sender);

    // Levels per list page (a chapter with more is paged).
    static constexpr size_t LIST_PAGE = 6;
    size_t m_campaign = 0;
    size_t m_chapter = 0;
    int m_listPage = 0;
    cocos2d::CCNode* m_content = nullptr;
};

// Quest log of a campaign, 5 per page, with Claim buttons.
class QuestsPopup : public geode::Popup {
public:
    static QuestsPopup* create(size_t campaign, std::function<void()> onChange);

protected:
    bool init(size_t campaign, std::function<void()> onChange);
    void buildPage();

    void onClaim(cocos2d::CCObject* sender);
    void onPage(cocos2d::CCObject* sender);

    size_t m_campaign = 0;
    int m_page = 0;
    std::function<void()> m_onChange;
    cocos2d::CCNode* m_pageNode = nullptr;
    std::vector<cocos2d::CCNode*> m_pageButtons;
};

// The Progress window (steps, one page per chapter: a bar per level with its steps as checkpoints)
// and the Coins window (the whole campaign on one board). Reached steps and collected coins are claimed for XP.
enum class RewardKind { Steps, Coins };
class ProgressPopup : public geode::Popup {
public:
    static ProgressPopup* create(size_t campaign, std::function<void()> onChange, RewardKind kind = RewardKind::Steps);

protected:
    bool init(size_t campaign, std::function<void()> onChange, RewardKind kind);
    // What a level offers: its step percents, or its coin numbers 1-3.
    std::vector<int> slots(Level const& level) const;
    StepState slotState(Level const& level, int slot) const;
    int slotPoints(Level const& level) const;
    bool coins() const { return m_kind == RewardKind::Coins; }
    void buildPage();
    void buildStepRows(Chapter const& chapter, bool unlocked);
    void buildCoinBoard();
    void claim(std::vector<std::pair<Level const*, int>> const& steps, std::string const& title);

    void onClaim(cocos2d::CCObject* sender);
    void onClaimAll(cocos2d::CCObject* sender);
    void onFace(cocos2d::CCObject* sender);
    void onPage(cocos2d::CCObject* sender);

    size_t m_campaign = 0;
    RewardKind m_kind = RewardKind::Steps;
    int m_page = 0;
    std::vector<size_t> m_chapters; // chapter indices that have steps, one page each
    std::vector<std::pair<Level const*, int>> m_claimables; // claim button tag -> (level, step percent or coin)
    std::vector<Level const*> m_faceLevels; // coin board: face button tag -> level
    std::function<void()> m_onChange;
    cocos2d::CCNode* m_pageNode = nullptr;
    std::vector<cocos2d::CCNode*> m_pageButtons;
};

// "Achievement Unlocked!" / "Step Claimed!" screen after a claim: what you claimed, the mastery it gave
// counting up, and a banner when the campaign reaches a new mastery tier.
class RewardPopup : public geode::Popup {
public:
    static RewardPopup* create(std::string const& title, std::vector<ProgressEvent> events, Theme const& theme);

protected:
    bool init(std::string const& title, std::vector<ProgressEvent> events, Theme const& theme);
    void tickPoints(float dt);

    cocos2d::CCLabelBMFont* m_pointsLabel = nullptr;
    float m_shownPoints = 0.f;
    int m_targetPoints = 0;
};

// A campaign's mastery: its current tier, the seven tiers as a ladder of trophies with the points
// each needs, and where points come from. Opened from the mastery in the map header.
class MasteryPopup : public geode::Popup {
public:
    static MasteryPopup* create(size_t campaign);

protected:
    bool init(size_t campaign);
};

// Re-anchors a v6 Popup's button menu so its children use m_mainLayer coordinates.
void fixButtonMenu(cocos2d::CCMenu* menu, cocos2d::CCSize size);

}
