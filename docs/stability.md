# Stability, performance and testing

How The Ascent stays safe and light in the game, how it was tested, and what is known. Written
after a full review of the code (December 2026), with the fixes it led to. Useful for anyone
reading the code or changing it.

## In short
- **Three hooks, all of them calling the original:** the Create menu (to add the button) and
  `PlayLayer::levelComplete` / `destroyPlayer` (to record campaign stars and checkpoints).
  Everything else is the mod's own screens.
- **No network requests of its own.** Levels open through GD's own level browser.
- **GD's save is only read, never written.** The mod keeps its stars and claims in its own
  Geode save data.
- **Nothing to corrupt:** XP, ranks, mastery and medals are computed from progress each time,
  never stored. Claims are never deleted, so updates can't cost progress.
- **Careful with cheat mods:** a campaign star needs GD's own saved completion, so safe mode
  gives none, and noclip doesn't count as a death toward checkpoints.
- **Light:** nothing heavy runs per frame. Background particles, the beat card, the unlock
  animation and sounds can be turned off in the settings.

The details follow.

## How it was made
The code was mostly written with AI assistance (Claude), under the developer's direction:
every feature was designed, played and checked in game step by step, visual changes went
through several rounds of feedback, and the codebase has been closely read and reviewed.
Before release the code was reviewed as a whole for crashes, leaks and hidden bugs (this
document). How the code is organized is in [architecture.md](architecture.md); the design
notes and decisions are kept in `CLAUDE.md`.

## What the mod touches in the game
- **Two PlayLayer hooks**, `levelComplete` and `destroyPlayer` (`src/main.cpp`). Both call the
  original exactly once on every path and never throw. They do nothing for practice mode,
  start positions (`m_isTestMode`), the end animation, or levels that aren't in a campaign
  (local and editor levels have ID 0 and match nothing).
- **One CreatorLayer hook** that adds the entry button to Geode's `bottom-left-menu`.
- Everything else is the mod's own scenes and popups. Level lists open GD's own map-pack
  search, so other mods that change the level browser keep working.

## Cheat mods (noclip, safe mode)
- A campaign star needs GD's own saved completion (`isBeaten`), checked right away and again
  0.6 s later in case GD saves late.
- A death counts toward checkpoints only if `m_isDead` is set after the original ran (noclip
  skips the death) and it isn't GD's anticheat spike.
- With noclip, the death hook can run every frame while the player touches a hazard. On that
  path it only reads the level's checkpoint count (cheap). The full progress snapshot (XP,
  medals) is taken only after a real death confirmed by the original.

## Saved data
- Progress comes from GD (beaten levels, best %, coins). XP, ranks, mastery and medals are
  computed, never stored, so they can't drift or corrupt.
- The mod's own keys live in `Mod::get()` saved data: claims, campaign stars, favorites, seen
  unlocks and medals, best % per level. Parsing never throws (`numFromString`, string sets);
  a malformed value is ignored.
- Claims are never deleted. A claim counts only while it still holds, so a content update or a
  deleted level can't cost progress (`questState`, `stepState`, `coinState`, mastery points).
- `saveNow()` writes the save after each claim, star or favorite, never per frame.
- `save-version` is written once, for future migrations.

## Lifetime and timing
- Delayed work (the 0.6 s beat card) captures only values (level ID, flags, a snapshot), never
  pointers to the PlayLayer, the level or a scene. It runs on a node in the running scene, so
  it stops if that scene goes away, and it checks `getRunningScene()` again before showing.
- Rebuilds started by a button inside the menu being rebuilt are deferred with
  `queueInMainThread` and a `Ref<>` to the layer.
- Popup buttons that rebuild their own page (Claim, Claim All, checkpoints, coins, page
  arrows) are kept alive until the end of the frame (`keepAlive`), since the menu still reads
  the tapped item after its callback returns.
- Screens are built once in `onEnter` (before the first draw), and again on every return so
  progress refreshes.

## Memory and rendering
- Smoothed shapes (`ui::bakeSmooth`) are rendered once into a texture owned by their sprite and
  freed with it. The supersampling adapts to the screen: about 1.5x the screen's own pixels
  per point, not a fixed 2x on top of the texture quality's scale (that made 8 px per point
  at High quality).
- The animated sound waves (Breakpoint) reuse one render texture and one sprite batch,
  redrawn each frame; the batch is retained once and released in the destructor. If the
  render texture can't be created, the node stays empty instead of null.
- Pre-drawn art (rank emblems, mastery badges, medals, card frames, campaign star) is packed
  as sprites and registered once as frames. Every frame name the code uses from GD's own
  sheets exists in 2.2091; Geode falls back to a placeholder for anything missing.
- Static caches are fixed in size (a few entries each).
- Background particles cap their spawn timer, so one long frame doesn't spawn a burst.
- Hidden scenes pause their actions and schedulers, so effects stop under a pushed screen.
- No custom shaders.

## Performance
- Measured at the game's frame cap (180 FPS here) on the busiest screens: the maps with
  animated effects (Breakpoint's sound waves, Inferno's fire bed, Sanctum's ash).
- Nothing heavy runs per frame: the costly effects (sound waves) draw into one batch and one
  texture; most art is pre-drawn or baked once when a screen opens.
- Progress (XP, medals, mastery) is computed when a screen opens or a level ends, never per
  frame. The one hook that can run every frame (deaths under noclip) only reads a level's
  checkpoints.
- Texture memory: the pre-drawn card frames are about 2 MB each at High quality; baked shapes
  follow the screen's real resolution and are freed when their screen closes.
- Background particles can be turned off in the settings (`particles`), as can the beat card,
  the unlock animation and sounds.

## Data
- Campaign JSON is read with checked accessors (`unwrapOr`); a campaign with no chapters or an
  empty chapter is skipped, so chapter and level indexes are never empty. Button tags are
  bounds-checked before indexing.
- `tools/check-campaigns.ps1` checks every campaign before a release (`-Online` also checks
  that each level still exists and is rated).

## Testing done
- A full playthrough of a test campaign through every feature (stars, checkpoints, coins,
  achievements, chapter unlocks, mastery tiers, medals, ranks), then the five roads played
  and reviewed level by level.
- Every screen checked in game after the last changes: select screen, all five maps and their
  chapter screens, finales, profile, medal case, every popup.
- Screen shapes: 16:9, 16:10 and 4:3 windows. Texture quality: High and Low.
- `tools/check-campaigns.ps1 -Online`: all 181 levels exist and are rated demons as expected.
- Two code reviews of every file: hooks, timing and saves; memory, textures, resources and UI.
- Compiler warnings: the mod's own files build without warnings at `/W4` (Clang).

## Not tested yet (help welcome)
If you try the mod in any of these setups, a report in the
[issues](https://github.com/feldespato-gd/the-ascent/issues) is very welcome.

- Old or integrated GPUs (render texture failures are handled without crashing, but an
  effect could be missing).
- Combinations with many other mods at once (the common cheat and level-browser mods were
  considered in the code, not tried together).
- Very long sessions while watching memory (screens free their textures when they close).
- Ultrawide (21:9) screens, beyond the layout rules.

## Known limitations
- If a player leaves the end screen within 0.6 s of beating a level and GD saved the completion
  late, the second star check is skipped. The first check, right at completion, usually
  already gave the star.
- Particles and road dots are separate sprites (not batched). Fine at normal frame rates; the
  first place to look if a weak PC struggles.
- The profile rebuilds fully when changing the medal page (a short hitch on weak GPUs).
