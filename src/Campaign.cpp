#include "Campaign.hpp"
#include "Progress.hpp"

#include <array>
#include <set>

using namespace geode::prelude;

namespace ascent {

// Add new campaign files here (and to "resources" in mod.json). Order = display order.
static constexpr std::array CAMPAIGN_FILES = {
    "inferno.json", "breakpoint.json", "sanctum.json", "altitude.json", "red-tide.json",
    // journey.json (The Long Climb) is shelved for the first release: its definition is in
    // tools/campaigns/shelved/ and its code stays in place. To bring it back, list it here, last.
};

static std::string readStr(matjson::Value const& v, std::string_view key) {
    return v[key].asString().unwrapOr(std::string());
}

static ccColor3B readColor(matjson::Value const& v, ccColor3B fallback) {
    auto arr = v.asArray();
    if (arr.isErr() || arr.unwrap().size() < 3) return fallback;
    auto& a = arr.unwrap();
    auto c = [&](size_t i) {
        return static_cast<GLubyte>(std::clamp<std::intmax_t>(a[i].asInt().unwrapOr(0), 0, 255));
    };
    return { c(0), c(1), c(2) };
}

// A theme object on top of `base`: only the keys present change.
static Theme readTheme(matjson::Value const& theme, Theme base) {
    Theme t = base;
    if (!theme.isObject()) return t;
    t.primary = readColor(theme["primary"], t.primary);
    t.secondary = readColor(theme["secondary"], t.secondary);
    t.background = readColor(theme["backgroundColor"], t.background);
    t.backgroundID = static_cast<int>(theme["background"].asInt().unwrapOr(t.backgroundID));
    if (auto dir = readStr(theme, "direction"); !dir.empty()) t.ascending = dir == "up";
    if (auto particles = readStr(theme, "particles"); !particles.empty()) t.particles = particles;
    if (auto style = readStr(theme, "style"); !style.empty()) t.style = style;
    if (auto layout = readStr(theme, "layout"); !layout.empty()) t.layout = layout;
    if (auto font = readStr(theme, "font"); !font.empty()) t.font = font;
    t.accent = readColor(theme["accent"], t.accent);
    // The panel defaults to the secondary color (campaign level only: pages keep the campaign's).
    t.panel = readColor(theme["panel"], theme.contains("panel") ? t.panel : theme.contains("secondary") ? t.secondary : t.panel);
    return t;
}

static Campaign parseCampaign(matjson::Value const& json) {
    Campaign c;
    c.id = readStr(json, "id");
    c.name = readStr(json, "name");
    c.subtitle = readStr(json, "subtitle");
    c.description = readStr(json, "description");
    auto readMedal = [&](char const* key, std::string name, std::string description) {
        auto const& m = json["medals"][key];
        auto n = readStr(m, "name");
        auto d = readStr(m, "description");
        return CampaignMedal { n.empty() ? std::move(name) : n, d.empty() ? std::move(description) : d };
    };
    c.completeMedal = readMedal("complete", c.name + " Conquered", "Complete " + c.name);
    c.perfectMedal = readMedal("perfect", "Perfect " + c.name, "Earn every campaign star in " + c.name);
    if (auto names = json["mastery"].asArray(); names.isOk()) {
        for (auto const& n : names.unwrap()) {
            if (auto s = n.asString(); s.isOk()) c.masteryNames.push_back(s.unwrap());
        }
    }

    c.theme = readTheme(json["theme"], c.theme);
    if (auto pages = json["pages"].asArray(); pages.isOk()) {
        for (auto const& p : pages.unwrap()) {
            Page page;
            page.name = readStr(p, "name");
            page.subtitle = readStr(p, "subtitle");
            page.theme = readTheme(p["theme"], c.theme);
            c.pages.push_back(std::move(page));
        }
    }

    if (auto chapters = json["chapters"].asArray(); chapters.isOk()) {
        for (auto const& ch : chapters.unwrap()) {
            Chapter chapter;
            chapter.name = readStr(ch, "name");
            chapter.subtitle = readStr(ch, "subtitle");
            chapter.description = readStr(ch, "description");
            chapter.finale = ch["finale"].asBool().unwrapOr(false);
            chapter.goal = static_cast<int>(std::max<std::intmax_t>(ch["goal"].asInt().unwrapOr(0), 0));
            if (!c.pages.empty()) {
                chapter.page = std::min<size_t>(static_cast<size_t>(std::max<std::intmax_t>(ch["page"].asInt().unwrapOr(0), 0)), c.pages.size() - 1);
            }
            if (auto trains = ch["trains"].asArray(); trains.isOk()) {
                for (auto const& t : trains.unwrap()) {
                    if (auto s = t.asString(); s.isOk()) chapter.trains.push_back(s.unwrap());
                }
            }
            if (auto levels = ch["levels"].asArray(); levels.isOk()) {
                for (auto const& lv : levels.unwrap()) {
                    Level level;
                    level.id = static_cast<int>(lv["id"].asInt().unwrapOr(0));
                    level.name = readStr(lv, "name");
                    level.creator = readStr(lv, "creator");
                    level.difficulty = readStr(lv, "difficulty");
                    level.tier = lv["tier"].asDouble().unwrapOr(0.0);
                    level.coins = static_cast<int>(lv["coins"].asInt().unwrapOr(0));
                    if (level.id > 0) chapter.levels.push_back(std::move(level));
                }
            }
            if (!chapter.levels.empty()) c.chapters.push_back(std::move(chapter));
        }
    }

    if (auto quests = json["quests"].asArray(); quests.isOk()) {
        for (auto const& q : quests.unwrap()) {
            Quest quest;
            quest.id = readStr(q, "id");
            quest.name = readStr(q, "name");
            quest.description = readStr(q, "description");
            quest.type = readStr(q, "type");
            quest.count = static_cast<int>(q["count"].asInt().unwrapOr(1));
            quest.difficulty = readStr(q, "difficulty");
            quest.chapter = static_cast<int>(q["chapter"].asInt().unwrapOr(0));
            quest.tier = q["tier"].asDouble().unwrapOr(0.0);
            quest.xp = static_cast<int>(q["xp"].asInt().unwrapOr(100));
            if (auto ids = q["ids"].asArray(); ids.isOk()) {
                for (auto const& id : ids.unwrap()) quest.ids.push_back(static_cast<int>(id.asInt().unwrapOr(0)));
            }
            if (!quest.id.empty()) c.quests.push_back(std::move(quest));
        }
    }
    return c;
}

std::vector<Campaign> const& getCampaigns() {
    static std::vector<Campaign> campaigns = [] {
        std::vector<Campaign> out;
        for (auto file : CAMPAIGN_FILES) {
            auto path = Mod::get()->getResourcesDir() / file;
            auto res = utils::file::readJson(path);
            if (res.isErr()) {
                log::error("Failed to load campaign {}: {}", file, res.unwrapErr());
                continue;
            }
            auto campaign = parseCampaign(res.unwrap());
            bool emptyChapter = std::any_of(campaign.chapters.begin(), campaign.chapters.end(),
                [](Chapter const& ch) { return ch.levels.empty(); });
            if (campaign.chapters.empty() || emptyChapter) {
                // Screens assume every chapter has a level (goal, faces, cards).
                log::error("Campaign {} has no chapters or an empty chapter", file);
                continue;
            }
            for (size_t j = 0; j < campaign.chapters.size(); j++) {
                for (auto& lv : campaign.chapters[j].levels) {
                    lv.campaign = out.size();
                    lv.chapter = j;
                }
            }
            log::info("Loaded campaign {} ({} chapters)", campaign.name, campaign.chapters.size());
            out.push_back(std::move(campaign));
        }
        return out;
    }();
    return campaigns;
}

bool isBeaten(Level const& level) {
    return GameStatsManager::sharedState()->hasCompletedOnlineLevel(level.id);
}

bool isCompleted(Level const& level) {
    auto const& campaigns = getCampaigns();
    if (level.campaign >= campaigns.size()) return false;
    return isBeaten(level) && isUnlocked(campaigns[level.campaign], level.chapter);
}

// ---- campaign stars (saved as "stars-<campaign>": comma-separated level IDs)

static std::string starsKey(size_t campaign) {
    auto const& campaigns = getCampaigns();
    return "stars-" + (campaign < campaigns.size() ? campaigns[campaign].id : std::string("?"));
}

static std::set<int> loadStars(size_t campaign) {
    std::set<int> out;
    auto str = Mod::get()->getSavedValue<std::string>(starsKey(campaign), "");
    for (auto part : utils::string::split(str, ",")) {
        if (auto n = utils::numFromString<int>(part)) out.insert(n.unwrap());
    }
    return out;
}

bool isStarred(Level const& level) {
    return loadStars(level.campaign).contains(level.id);
}

void addStar(Level const& level) {
    auto stars = loadStars(level.campaign);
    if (!stars.insert(level.id).second) return;
    std::string out;
    for (auto id : stars) {
        if (!out.empty()) out += ",";
        out += std::to_string(id);
    }
    Mod::get()->setSavedValue<std::string>(starsKey(level.campaign), out);
    saveNow();
}

int countStars(Chapter const& chapter) {
    if (chapter.levels.empty()) return 0;
    auto stars = loadStars(chapter.levels.front().campaign);
    int n = 0;
    for (auto const& lv : chapter.levels) n += stars.contains(lv.id) ? 1 : 0;
    return n;
}

int countStars(Campaign const& campaign) {
    int n = 0;
    for (auto const& ch : campaign.chapters) n += countStars(ch);
    return n;
}

Level const* findLevel(Campaign const& campaign, int levelID) {
    for (auto const& ch : campaign.chapters)
        for (auto const& lv : ch.levels)
            if (lv.id == levelID) return &lv;
    return nullptr;
}

int recordCampaignBeat(int levelID) {
    int added = 0;
    for (auto const& c : getCampaigns()) {
        auto lv = findLevel(c, levelID);
        // Only once GD has saved the completion: a run a safe-mode or noclip mod kept GD from
        // counting gets no star either.
        if (!lv || !isBeaten(*lv) || !isUnlocked(c, lv->chapter) || isStarred(*lv)) continue;
        addStar(*lv);
        added++;
        log::info("Campaign star: {} in {}", lv->name, c.name);
    }
    return added;
}

int countCompleted(Chapter const& chapter) {
    // Same as counting isCompleted, with the unlock checked once (per level it is slow on big pools).
    if (chapter.levels.empty()) return 0;
    auto const& first = chapter.levels.front();
    auto const& campaigns = getCampaigns();
    if (first.campaign >= campaigns.size() || !isUnlocked(campaigns[first.campaign], first.chapter)) return 0;
    int n = 0;
    for (auto const& lv : chapter.levels) n += isBeaten(lv) ? 1 : 0;
    return n;
}

int chapterGoal(Chapter const& chapter) {
    int size = static_cast<int>(chapter.levels.size());
    return chapter.goal > 0 ? std::min(chapter.goal, size) : size;
}

int countProgress(Chapter const& chapter) {
    return std::min(countCompleted(chapter), chapterGoal(chapter));
}

bool isCleared(Chapter const& chapter) {
    return countCompleted(chapter) >= chapterGoal(chapter);
}

bool isUnlocked(Campaign const& campaign, size_t chapter) {
    if (chapter == 0) return true;
    if (chapter >= campaign.chapters.size()) return false;
    for (size_t i = 0; i < chapter; i++) {
        // Raw GD completions here: isCleared depends on isUnlocked.
        auto const& ch = campaign.chapters[i];
        int beaten = 0;
        for (auto const& lv : ch.levels) beaten += isBeaten(lv) ? 1 : 0;
        if (beaten < chapterGoal(ch)) return false;
    }
    return true;
}

int countProgress(Campaign const& campaign) {
    int n = 0;
    for (auto const& ch : campaign.chapters) n += countProgress(ch);
    return n;
}

int countGoal(Campaign const& campaign) {
    int n = 0;
    for (auto const& ch : campaign.chapters) n += chapterGoal(ch);
    return n;
}

bool isPaged(Campaign const& campaign) {
    return !campaign.pages.empty();
}

Theme const& themeFor(Campaign const& campaign, size_t chapter) {
    if (campaign.pages.empty() || chapter >= campaign.chapters.size()) return campaign.theme;
    return campaign.pages[std::min(campaign.chapters[chapter].page, campaign.pages.size() - 1)].theme;
}

int countCompleted(Campaign const& campaign) {
    int n = 0;
    for (auto const& ch : campaign.chapters) n += countCompleted(ch);
    return n;
}

int countLevels(Campaign const& campaign) {
    int n = 0;
    for (auto const& ch : campaign.chapters) n += static_cast<int>(ch.levels.size());
    return n;
}

size_t currentChapter(Campaign const& campaign) {
    for (size_t i = 0; i < campaign.chapters.size(); i++) {
        if (!isCleared(campaign.chapters[i])) return i;
    }
    return campaign.chapters.size();
}

int difficultyFace(std::string const& d) {
    if (d == "easy") return 7;
    if (d == "medium") return 8;
    if (d == "hard") return 6;
    if (d == "insane") return 9;
    if (d == "extreme") return 10;
    return 6;
}

int bestPercent(int levelID) {
    auto level = GameLevelManager::sharedState()->getSavedLevel(levelID);
    if (!level) return -1;
    return level->m_normalPercent.value();
}

bool hasCoin(int levelID, int coin) {
    auto level = GameLevelManager::sharedState()->getSavedLevel(levelID);
    if (!level || coin < 1 || coin > std::min(level->m_coins, 3)) return false;
    return GameStatsManager::sharedState()->hasUserCoin(level->getCoinKey(coin));
}

int coinsCollected(int levelID) {
    auto level = GameLevelManager::sharedState()->getSavedLevel(levelID);
    if (!level) return 0;
    auto stats = GameStatsManager::sharedState();
    int n = 0;
    for (int i = 1; i <= std::min(level->m_coins, 3); i++) n += stats->hasUserCoin(level->getCoinKey(i)) ? 1 : 0;
    return n;
}

std::string formatNumber(int n) {
    auto s = std::to_string(n);
    for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(i, ",");
    return s;
}

int difficultyRank(std::string const& d) {
    if (d == "easy") return 0;
    if (d == "medium") return 1;
    if (d == "hard") return 2;
    if (d == "insane") return 3;
    if (d == "extreme") return 4;
    return 2;
}

std::string hardestDifficulty(Chapter const& chapter) {
    std::string best = "easy";
    for (auto const& lv : chapter.levels) {
        if (difficultyRank(lv.difficulty) > difficultyRank(best)) best = lv.difficulty;
    }
    return best;
}

std::string commonDifficulty(Chapter const& chapter) {
    std::array<int, 5> count {};
    for (auto const& lv : chapter.levels) count[difficultyRank(lv.difficulty)]++;
    static constexpr std::array<char const*, 5> names = { "easy", "medium", "hard", "insane", "extreme" };
    size_t best = 0;
    for (size_t i = 0; i < count.size(); i++) if (count[i] >= count[best]) best = i;
    return names[best];
}

std::string toRoman(int n) {
    static constexpr std::array<std::pair<int, char const*>, 9> table = { {
        { 10, "X" }, { 9, "IX" }, { 5, "V" }, { 4, "IV" }, { 1, "I" },
        { 0, "" }, { 0, "" }, { 0, "" }, { 0, "" },
    } };
    std::string out;
    for (auto [value, str] : table) {
        if (value == 0) break;
        while (n >= value) { out += str; n -= value; }
    }
    return out;
}

std::string idList(std::vector<Level> const& levels) {
    std::string out;
    for (auto const& lv : levels) {
        if (!out.empty()) out += ",";
        out += std::to_string(lv.id);
    }
    return out;
}

}

namespace ascent {

std::string journeyText(Campaign const& campaign) {
    int cleared = 0;
    for (auto const& ch : campaign.chapters) cleared += isCleared(ch) ? 1 : 0;
    return fmt::format("{} / {} chapters", cleared, campaign.chapters.size());
}

Level const& goalLevel(Campaign const& campaign) {
    // Every chapter has at least one level (checked on load).
    auto const& last = campaign.chapters.back();
    if (last.finale) {
        Level const* hardest = &last.levels.front();
        for (auto const& lv : last.levels) if (lv.tier > hardest->tier) hardest = &lv;
        return *hardest;
    }
    return last.levels.back();
}

}

namespace ascent {

static std::set<int> loadFavorites() {
    std::set<int> out;
    for (auto part : utils::string::split(Mod::get()->getSavedValue<std::string>("favorites", ""), ",")) {
        if (auto n = utils::numFromString<int>(part)) out.insert(n.unwrap());
    }
    return out;
}

bool isFavorite(int levelID) {
    return loadFavorites().contains(levelID);
}

void toggleFavorite(int levelID) {
    auto favs = loadFavorites();
    if (!favs.erase(levelID)) favs.insert(levelID);
    std::string out;
    for (auto id : favs) {
        if (!out.empty()) out += ",";
        out += std::to_string(id);
    }
    Mod::get()->setSavedValue<std::string>("favorites", out);
    saveNow();
}

}

namespace ascent {

int chapterMaxCoins(Chapter const& chapter) {
    int n = 0;
    for (auto const& lv : chapter.levels) n += lv.coins;
    return n;
}

int chapterCoins(Chapter const& chapter) {
    if (chapter.levels.empty()) return 0;
    auto const& lv0 = chapter.levels.front();
    if (!isUnlocked(getCampaigns()[lv0.campaign], lv0.chapter)) return 0;
    int n = 0;
    for (auto const& lv : chapter.levels) if (lv.coins > 0) n += std::min(coinsCollected(lv.id), lv.coins);
    return n;
}

}
