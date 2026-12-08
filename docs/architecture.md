# Architecture

A short tour of the code: how it is organized and how data moves through it. For what the mod
touches in the game, saves and testing, see [stability.md](stability.md).

## Overview
The Ascent adds its own screens to Geometry Dash and reads the player's progress from GD
itself. It stores very little: everything shown (XP, rank, mastery, medals) is computed from
GD's completions plus a few claims the mod saves.

```mermaid
flowchart TD
    def["tools/campaigns/*.def.json<br/>campaign definitions, written by hand"]
    res["resources/*.json<br/>generated campaign data, packed with the mod"]
    model["Campaign / Chapter / Level<br/>in-memory model, read-only after loading"]
    gd[("GD's own save<br/>beaten levels, best %, coins")]
    own[("The mod's save<br/>stars and claims")]
    calc["Progress.cpp / Medals.cpp<br/>XP, ranks, mastery, medals, computed on demand"]
    ui["Screens and popups<br/>rebuilt in onEnter"]

    def -->|"tools/build-campaign.ps1<br/>names, creators and difficulty from the GD servers, tiers from GDDL"| res
    res -->|"getCampaigns() in Campaign.cpp"| model
    model --> calc
    gd -.->|read only| calc
    own --> calc
    calc --> ui
```

## Where to start
A suggested reading order, from the entry points inward:

1. **`src/main.cpp`** (about 150 lines): everything the mod hooks in the game. The Create menu
   button and the two `PlayLayer` hooks that record campaign stars and checkpoints.
2. **`src/Campaign.hpp` / `Campaign.cpp`**: the data model and how campaigns load, plus the
   unlock rules.
3. **`src/Progress.hpp` / `Progress.cpp`**: the rules of the game: XP, ranks, mastery,
   achievements, checkpoints and coins, and how claims are saved.
4. **`src/Notify.cpp`**: the card shown after beating a level, a small example of how progress
   is compared before and after.
5. **`src/CampaignMapLayer.cpp`**: a full screen, built from the pieces above.
6. **`src/styles/StyleKit.hpp`**, then one style such as `Inferno.cpp`: how each campaign gets
   its own look.

## Source layout

| Path | What it does |
| --- | --- |
| `src/main.cpp` | Hooks: the Create menu button (`CreatorLayer`), and `PlayLayer::levelComplete` / `destroyPlayer` for campaign stars and checkpoints. Save version on load. |
| `src/Campaign.{hpp,cpp}` | Data model and JSON loading (`CAMPAIGN_FILES`), unlock rules, completion helpers that wrap GD's own state. |
| `src/Progress.{hpp,cpp}` | XP formulas, ranks and titles, achievements (quests in code), checkpoints, coins, campaign mastery, claiming and saving claims. |
| `src/Medals.{hpp,cpp}` | Medal list and progress, derived from completions, stars and claims. |
| `src/Notify.cpp` | The "level beaten" card: snapshots progress before GD records a completion, then shows what changed. |
| `src/Layers.hpp` | Declarations of every screen and popup. |
| `src/CampaignSelectLayer.cpp` | First screen: rank badge and one card per campaign. |
| `src/CampaignMapLayer.cpp` | A campaign's map: chapter nodes along a road, header, buttons, unlock animation. |
| `src/MapLayout.{hpp,cpp}` | Pure layout math: where nodes and road points go for each map shape. |
| `src/ChapterLayer.cpp` | A chapter's level list, or the finale screen for the goal level. |
| `src/ProfileLayer.cpp` | Rank emblem, title ladder, stats and the medal case. |
| `src/popups/` | One file per popup (`RewardPopup`, `QuestsPopup`, `ProgressPopup` for checkpoints and coins, `MasteryPopup`), and `PopupKit` with the helpers they share. |
| `src/Ui.{hpp,cpp}`, `src/Emblems.cpp`, `src/Particles.cpp` | Shared drawing helpers, rank and mastery emblems, medals, ambient particles. |
| `src/Style.cpp`, `src/styles/` | Per-campaign looks. `StyleKit.hpp` defines a `Style` base class with virtual hooks (map decor, road, nodes, cards, chapter screen); each campaign style overrides only what it draws differently. |
| `src/ClimbSky.cpp` | The sky used by the "Coming Soon" card, and by paged campaigns (see below). |

## Screens
Creator menu -> `CampaignSelectLayer` -> `CampaignMapLayer` -> `ChapterLayer`, each pushed as
its own scene; Back pops it. Popups open over the map. Levels are played through GD's own
map-pack search (`openLevels`), so the game's level browser and its mods work unchanged.

Each screen builds its content in `onEnter`, which runs again when the player comes back from a
level, so progress is always current without listeners or caches.

## Progress model
- **From GD:** beaten levels (`hasCompletedOnlineLevel`), best percent, silver coins.
- **Saved by the mod** (`Mod::get()` saved data): campaign stars, claimed achievements,
  checkpoints and coins, chapters already shown unlocked, seen medals, best percent per level.
- **Computed, never stored:** XP, rank, mastery tier, medals. Changing a formula needs no
  migration, and values can't drift from the real state.
- A level counts for a campaign only once its chapter is unlocked (`isCompleted`), so a
  campaign can't be skipped by beating its last levels first.
- A saved claim counts only while it is still valid (the level is still in the campaign and
  still reached), and claims are never deleted, so content updates can't cost progress.

## Campaign data
Each campaign is defined in `tools/campaigns/<id>.def.json`: theme, chapters as lists of level
IDs, achievements and medal names. `tools/build-campaign.ps1` turns it into
`resources/<id>.json`, adding names, creators, difficulties, coins and GDDL tiers, and refusing
unrated or missing levels. `tools/check-campaigns.ps1` validates all campaigns (structure,
duplicate levels, stable achievement IDs, a rising difficulty curve; `-Online` also checks that
every level still exists and is rated).

Adding a campaign: write its definition, run the builder, add the file to `CAMPAIGN_FILES` in
`src/Campaign.cpp` (`mod.json` packs every `resources/*.json`), then run the check.

## Art
Detailed art (campaign cards, mastery badges, rank emblems, medals, the logo and banner) is
pre-drawn by the PowerShell scripts in `tools/make-*.ps1` and packed as sprites. Animated
effects are built at runtime from GD's own sprites. Shapes drawn with `CCDrawNode` are baked
once into a smoothed texture (`ui::bakeSmooth`) instead of being redrawn every frame.

## Paged campaigns
The model and the map support a second kind of campaign: chapters that are pools of levels
with a goal ("beat 20 of these 30"), shown on a map of several vertically stacked pages. It
is used by The Long Climb, a campaign planned for a later update (its definition is in
`tools/campaigns/shelved/`). No released campaign uses it yet; those code paths stay inactive
until a paged campaign is listed in `CAMPAIGN_FILES`.

## Build
Geode SDK v6.1.0, Clang on Windows (`-T ClangCL`); see the README. The code builds without
warnings in its own files at `/W4`.
