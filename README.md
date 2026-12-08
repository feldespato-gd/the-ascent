<p align="center">
  <img src="resources/banner.png" alt="The Ascent" width="100%">
</p>

<h3 align="center">Roads to legendary demons. One climb.</h3>

<p align="center">
  A <a href="https://geode-sdk.org">Geode</a> mod for Geometry Dash.<br>
  Nine Circles, Supersonic, Bloodbath... Every road leads to one of them,<br>
  and every level on the way is picked to get you ready for it.
</p>

<p align="center">
  <a href="https://github.com/feldespato-gd/the-ascent/releases/latest/download/feldespato-gd.the-ascent.geode">
    <img src="https://img.shields.io/badge/Download-The%20Ascent-d4a017?style=for-the-badge" alt="Download The Ascent" height="44">
  </a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Geometry%20Dash-2.2091-555?style=flat-square" alt="Geometry Dash 2.2091">
  <img src="https://img.shields.io/badge/Geode-v6.1.0-7a4fd6?style=flat-square" alt="Geode v6.1.0">
  <img src="https://img.shields.io/badge/Platform-Windows-2b6cb0?style=flat-square" alt="Windows">
</p>

---

## What it is

**Not a map pack. A journey.** Map packs and gauntlets are collections of levels. The Ascent gives you a road: chapters of demons chosen to train the skills one famous level demands, climbing in difficulty until the goal itself waits at the end.

- **5 roads**, each ending on a legendary demon
- **Climb the ranks** and reach new titles as you earn XP
- **Unlock achievements** on every road
- **Master each road** and earn its own badges, tier by tier
- **Collect medals**, from Common to Legendary

## Why I made this

I like GD, and I like playing with a roadmap: clear objectives, small goals along the way, tiers and ranks to climb. GD doesn't give you that kind of direction, and that's part of its charm, but I missed the roadmap feeling. So I built paths to the demons I want to beat, each with its own completionist side for anyone who wants every goal. Every road was built level by level, played through and reworked until it felt right.

I thought others might enjoy playing this way too. Thanks for stopping by, and enjoy the climb.

## A look inside

<p align="center">
  <img src="docs/images/select-screen.webp" alt="Choosing a road: Inferno, Breakpoint and Sanctum" width="100%">
</p>
<p align="center">
  <img src="docs/images/inferno-map.webp" alt="The Inferno map, nine circles down to Nine Circles" width="49%">
  <img src="docs/images/red-tide-map.webp" alt="The Red Tide map, through blood up to Bloodbath" width="49%">
</p>
<p align="center">
  <img src="docs/images/mastery.png" alt="Sanctum mastery: seven tiers to reach, and where the points come from" width="49%">
  <img src="docs/images/profile.webp" alt="The profile: rank, medals and the ladder of titles" width="49%">
</p>

## The roads

| Road | Goal | Difficulty |
| --- | --- | --- |
| **Inferno**: down through hell | Nine Circles | Hard Demon |
| **Breakpoint**: faster and faster | Supersonic | Insane Demon |
| **Sanctum**: the steps of a dark temple | Acropolis | Insane Demon |
| **Altitude**: a mountain in a storm | Acu | Extreme Demon |
| **Red Tide**: through blood | Bloodbath | Extreme Demon |

More roads are coming.

## Install

1. Install [Geode](https://geode-sdk.org) for Geometry Dash 2.2091.
2. [Download `feldespato-gd.the-ascent.geode`](https://github.com/feldespato-gd/the-ascent/releases/latest/download/feldespato-gd.the-ascent.geode) and put it in `Geometry Dash/geode/mods`.
3. Restart the game. The button is in the bottom-left corner of the **Create** menu.

---

## How the climb works

- Each road is split into chapters. Beat every level in one to unlock the next. The goal waits at the end.
- Beating demons, clearing chapters, completing roads and earning medals give **XP**: rank up and uncover new titles.
- Campaign stars, achievements, checkpoints and silver coins raise a road's **mastery**. Every road has its own tiers and badges.

## How it was made

The code was mostly written with AI assistance (Claude), under the developer's direction. Every system and screen was designed by the developer, every road and feature was played and tested in game, and the visuals were refined over many rounds of feedback. The codebase has been closely read and reviewed, and before release it went through a full stability review: the game hooks, memory and textures, save safety, compatibility with other mods and different screen sizes.

## Reading the code

Curious how it works? Start with [docs/architecture.md](docs/architecture.md): a short tour of the code with a suggested reading order. [docs/stability.md](docs/stability.md) covers what the mod touches in the game, how it was tested, and its known limitations. `CLAUDE.md` holds the detailed design notes and decisions kept during development.

## Building from source

Needs the [Geode SDK](https://docs.geode-sdk.org) (v6.1.0) and Clang on Windows:

```
cmake -S . -B build -A x64 -T ClangCL
cmake --build build --config RelWithDebInfo
```

Campaign data lives in `tools/campaigns/*.def.json` and is built into `resources/` with `tools/build-campaign.ps1`; `tools/check-campaigns.ps1` checks every road. The pre-drawn art (cards, badges, emblems, medals, banner) is generated by the `tools/make-*.ps1` scripts.

## Feedback

Found a bug, or have an idea for a road? [Open an issue](https://github.com/feldespato-gd/the-ascent/issues). Reports with your Geode version and the steps to reproduce are the easiest to fix.

## Credits

Demon tiers and tags come from the [GD Demon Ladder](https://gdladder.com). All levels belong to their creators; the mod only links to them.
