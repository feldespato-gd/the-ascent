# Campaign ideas

## Roads to legendary demons

This is where the mod is heading: every campaign is a road to **one famous level**, with chapters of demons picked to play like it. Ideas below, grouped by goal difficulty. Tiers are GDDL ratings from `tools/data/gddl-levels.csv`. Levels already used as goals are taken: Nine Circles, Supersonic, Acropolis (Sanctum, v1.12.0), Acu and Bloodbath. The mod keeps few campaigns on purpose (fewer, more worked-on roads); Tailwind, Starbound, Mind Palace and Overcharge were retired in v1.10.0 and are kept in `docs/retired-campaigns.md` (Windy Landscape, Interstellar Entropy, Retention and Plasma Pulse Finale are free again).

How to make one real: `.\tools\suggest-path.ps1 -Target <id> -NameMatch '<theme regex>'` (add `-IncludeExtremes` for extreme goals), pick from `tools/data/path-<id>.csv`, write the definition, build. Length follows the goal: hard → 8 x 3, insane → 7 x 4, extreme → 8 x 6. Rule of thumb: a road works best when it has a story, like the goal's creator, its series, its gameplay or its era.

### The user's shortlist (Dec 2026)

These are the ideas worth considering next. The tables further down are older and broader.

| Idea | Goal(s) | Tier | Notes |
|---|---|---|---|
| **Windy Landscape** | Windy Landscape (4957691, WOOGI1411, insane) | 15.8 | A legendary insane demon, liked (enjoyment 7.3). Ship-heavy, so it could work as a skill road. |
| **Future Funk** | Future Funk (44062068, JonathanGD, hard) | 13.0 | A legendary hard demon, and fun (enjoyment 7.6, ~6k ratings). Fills the gap between Nine Circles (11.2) and the insane goals. Future Funk II (59626284, insane, 17.9) could be a late stop. |
| **Cataclysm** | Cataclysm (3979721, Ggb0y) | 20.9 | One of the most played extremes, many players' first. It was the Armageddon road before Red Tide (in git history). |
| **ViPriN's trilogy** | Artificial Ascent (27122654) → Digital Descent (37456092) → Cybernetic Crescent (66291197) | 28.0 / 28.2 / 30.2 | Could be fun done together: one road through all three, or one road with two of them as late stops. |
| **RGB trilogy** | Sonic Wave (26681070, lSunix, blue) / Yatagarasu (28220417, TrusTa, red) / Erebus (31462941, BoldStep, green) | 29.8 / 29.9 / 29.3 | Pack the three together, each with its color. Could be one long road ending in the three, or three linked roads. Endgame. |
| **The sonic levels** | UltraSonic (8491232, ZenthicAlpha, insane) → HyperSonic (30219145, ViPriN) → SubSonic (33387622, ViPriN) | 18.1 / 21.0 / 26.1 | Harder follow-ups to Breakpoint (Supersonic). Watch Breakpoint's "no Mach names" rule and its levels (no repeats). |
| **EON** | Eon (101478916, extreme, XL) | 23.1 | The XL endurance road: every level XL. Enjoyment 8.3 (90 ratings). Near Bloodbath in tier, but a different kind of road. |
| **Freedom08** | Freedom08 (55274070, Pennutoh) | 29.1 | Could be fun. An extreme, near the RGB levels in tier. |

**Review of the shortlist (Dec 2026, not scheduled; for when new campaigns are made):**
- Goal tiers now: Nine Circles 11.2, Supersonic 16.9, Acropolis 17.2, Acu 20.2, Bloodbath 24.0. Gaps the shortlist fills: ~13 (Future Funk), ~23 (EON, a different kind of road), 26 (SubSonic), 28-30 (endgame).
- **Strongest:** Future Funk (fills the hard-to-insane gap, very well liked), EON (endurance instead of difficulty; maybe shorter than 8 x 6, like 6 x 4 or 7 x 4, since every level is XL), and one sonic road to **SubSonic** with UltraSonic and HyperSonic as milestone stops (Breakpoint's sequel; needs a look of its own, like night, space or high altitude, and no Breakpoint levels).
- **Good but crowded:** Cataclysm is 0.7 above Acu (works as an old-school 1.9/2.0 era road; it was replaced by Bloodbath once). Windy Landscape would be a third insane goal around 15-17 and ship-heavy like Breakpoint.
- **Endgame:** seven goals sit at 28-30 (RGB trilogy, ViPriN trilogy, Freedom08), too many for separate roads. Idea: one capstone road to the RGB trilogy (a ready look: blue, red, green chapters), with Artificial Ascent, Digital Descent and Freedom08 as late stops; or the ViPriN trilogy as its own road later. Few players will finish these. Sonic Wave is the least enjoyed (5.0).
- **Code needed for trilogies:** a finale with three levels (today the finale is one level), e.g. three finale chapters in a row.
- Suggested order: Future Funk, EON, the sonic road, then Cataclysm or Windy Landscape, and RGB last. Recheck the rank balance (each extreme road adds ~30k XP) and keep the campaign count small.

### Hard demon goals (short roads, 8 x 3)

| Goal | ID | Creator | Tier | The road |
|---|---|---|---|---|
| **Forsaken Neon** | 6300721 | Zobros | 12.0 | Zobros' other classic, a sequel road to Inferno. Neon, pulsing, cube and ship; style `neon` in pink. Note: it is a stop in Sanctum now (quest `zobros`), so it would have to move. |
| **Fairydust** | 5310094 | mkComic | 13.8 | Old-school fairy decoration. Sparkles, pastel colors, petals; stops are "glades". |
| **The Furious** | 19564763 | Knobbelboy | 14.8 | Fast, angry, timing-heavy. Also the natural midpoint of a Bloodlust road. |

### Insane demon goals (medium roads, 7 x 4)

| Goal | ID | Creator | Tier | The road |
|---|---|---|---|---|
| **Plasma Pulse** | 8148420 | Giron | 15.8 | The start of the Plasma Pulse series. It could be a prequel road to the retired Overcharge (Plasma Pulse Finale), or a stop on it. |
| **Dark Travel** | 32885972 | JonathanGD | 16.9 | Well liked (7.1). A dark journey; map goes down. |
| **Night Terrors** | 15395840 | Hinds | 17.0 | Well liked (7.1). Nightmares: the Dreamscape theme below fits it (pastel turning dark). |
| **UltraSonic** | 8491232 | ZenthicAlpha | 18.1 | The sequel to Supersonic. Route: FuryDynamix (16.1), FuryLocked (16.1), Tremble (14.6), Azure Paralyzer (15.1). Then HyperSonic as an extreme road, for a "Sonic trilogy". |
| **Crimson Clutter** | 9700312 | RedUniverse | 19.0 | Clutterfunk-style classic. Red/black, chaotic. |
| **Duelo Maestro** | 23298409 | Nacho21 | 19.9 | Loved (7.8). A road of dual-heavy levels (the GDDL `Duals` tag). |
| **ICE Carbon Diablo X** | 814678 | Alex | 19.8 | Ancient legend. Old 1.x-era levels only, for a "time capsule" road. |

### Extreme demon goals (long roads, 8 x 6)

| Goal | ID | Creator | Tier | The road |
|---|---|---|---|---|
| **Cataclysm** | 3979721 | Ggb0y | 20.9 | Was the Armageddon campaign (v1.8 to v1.9, in git history), replaced by Red Tide (the road to Bloodbath). The first famous extreme. Ggb0y's levels along the way: Ascend (8.0), Toxic Ruins (10.2), MiracleFunk (11.1), Neon Overdrive (13.3), Theory of the Past (18.8). Dark red storm look. |
| **HyperSonic** | 30219145 | ViPriN | 21.0 | Finishes the Sonic trilogy (Supersonic → UltraSonic → HyperSonic). ViPriN levels on the way (Soulwind was in the retired Tailwind). |
| **The Ultimate Phase** | 7174110 | Andromeda GMD | 21.4 | Andromeda's levels: Poltergeist (16.0), Summer Breeze (7.8), ChipWorld (9.6). |
| ~~**Bloodbath**~~ | 10565740 | Riot | 24.0 | **Done: Red Tide** (replaced Armageddon). Ship and nerve-control levels picked by tag match to Bloodbath, with Riot's Red World Rebirth (21.8) as the last stop. Style `blood`. |
| **Blade of Justice** | 35448603 | Manix648 | 25.0 | The best-liked of the classic top extremes (7.8). Swords, gold and steel; stops are "trials". |
| **Phobos** | 19759411 | KrmaL | 25.1 | KrmaL's road: Conical Depression (23.8), Black Blizzard (27.2) could be its own road, xo (29.6) the far end. Mars red, two moons. |
| **Sakupen Hell** | 23262780 | TrusTa | 24.9 | Wave-heavy hell. Use the GDDL `Wave` tag. |
| **Sonic Wave** | 26681070 | lSunix | 29.8 | The wave legend. An all-wave road: the GDDL `Wave` tag at the top of every chapter. |
| **Bloodlust** | 42584142 | Knobbelboy | 32.0 | Knobbelboy's road, with The Furious at its center. Late extremes; for the endgame. |
| **The Golden** / **Tartarus** / **Zodiac** | 60978746 / 59075347 / 52374843 | | 34-35 | Endgame roads, for after everything else. Very long (10-12 chapters), with the hardest chapters made of extremes only. |

### Roads with a twist (format ideas)
- **Creator roads**: a goal plus that creator's own levels as stops (Supersonic/ZenthicAlpha, Retention/WOOGI1411, Bloodbath/Riot). These feel the most like a journey.
- **Series roads**: a series in order, the last one as the goal (Plasma Pulse I → II → III → Finale, Sonic trilogy).
- **Era roads**: a goal from 1.x or 2.0, with stops from the same era: old-school gameplay, "time capsule" look.
- **Skill roads**: one gameplay skill trained all the way to a goal known for it (Sonic Wave for wave, Duelo Maestro for duals, Windy Landscape for ship).

## Themed proposals (older, generated)

Proposals for future campaigns, picked from the GD Demon Ladder (GDDL) dump in `tools/data/gddl-levels.csv` (9591 rated demons).
Generated by `tools/suggest-campaigns.ps1`: each theme is a level-name filter, split into 10 tier bands (tier ~1 easy demon up to ~25 extreme); per band it takes the 5 most enjoyed matches. No level appears twice, and levels already in Nine Circles or Starbound are skipped.

These are starting points, not final lists. Names can match the theme by accident, so swap anything that doesn't fit. To make one real: copy the IDs into `tools/campaigns/<id>.def.json` and run `tools/build-campaign.ps1`, which checks every level on the GD servers.

Contents: [Abyssal Depths](#abyssal-depths) / [Neon Grid](#neon-grid) / [Frostbite](#frostbite) / [Overgrowth](#overgrowth) / [Dreamscape](#dreamscape) / [Olympus](#olympus) / [Chronos](#chronos) / [Tempest](#tempest) / [Golden Age](#golden-age) / [New Wave](#new-wave)

## Abyssal Depths

*A dive from the shoreline to the bottom of the ocean.*

- **ID:** `abyssal-depths`, map goes **down**, 45 levels in 10 chapters
- **Look:** Deep teal and black, light rays from the surface fading as you sink, rising bubbles instead of embers, a path that winds down like a sinking anchor chain.

**1. Shoreline  (only 2 found, fill by hand)**, tier 1-1.9

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 111558838 | Sea Hunter  | DaVyZ | Easy | 1.05 | 7.2 |
| 108861000 | Nautical Nightmare | EnoOr4Real | Easy | 1.24 | 6.8 |

IDs: `111558838, 108861000`

**2. Shallows**, tier 1.9-2.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 72188215 | Jellyfish Jam | talia | Easy | 1.96 | 7.5 |
| 142462103 | Aquacullis | Dymond16 | Easy | 2.01 | 7.9 |
| 72687502 | Eyes in The Water | BowtieGD | Easy | 2.03 | 6.7 |
| 105528721 | Deep Blue Sea | TimeRed | Easy | 2.1 | 7.6 |
| 60358537 | Bubble Gum | Galaxxyss | Easy | 2.58 | 7.4 |

IDs: `72188215, 142462103, 72687502, 105528721, 60358537`

**3. Coral Reef**, tier 2.6-3.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 80297890 | Aquariq | Horxet | Easy | 2.65 | 7 |
| 78462931 | Ocean Dephts | ALK4A | Easy | 2.72 | 6.4 |
| 71170815 | Aquamenti | NEKONGAMES | Easy | 2.85 | 6.8 |
| 94756396 | Fishy fish | TropoGD | Easy | 2.86 | 7.6 |
| 70400682 | tiny submarine | noxycraft | Easy | 2.87 | 6.9 |

IDs: `80297890, 78462931, 71170815, 94756396, 70400682`

**4. Kelp Forest**, tier 3.6-5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 110094424 | Water World | SleyGD | Easy | 3.83 | 7.4 |
| 98705273 | FISHPUNCH | Vadi | Easy | 4.07 | 7.9 |
| 54842344 | Aqualast | f3lixsram | Easy | 4.1 | 7.6 |
| 67211207 | Poseidon | Ardolf | Easy | 4.11 | 6.6 |
| 136131790 | Divine Dive | Aconn | Easy | 4.9 | 8.1 |

IDs: `110094424, 98705273, 54842344, 67211207, 136131790`

**5. Open Water**, tier 5-6.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 35155397 | Aqua Vanessa | Mulpan | Medium | 5.39 | 7.2 |
| 118518308 | Water Factory | Waterbound | Medium | 5.88 | 8 |
| 58627103 | Ultramarine | BranSilver | Medium | 5.9 | 6.9 |
| 4045128 | Pearlescent | Rublock5 | Medium | 5.91 | 6.9 |
| 153229344 | Isotope Sea | ItsZii | Medium | 6 | 7.5 |

IDs: `35155397, 118518308, 58627103, 4045128, 153229344`

**6. Twilight Zone**, tier 6.5-8.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 80044470 | Ocean Rush | Serponge | Medium | 7.21 | 6.1 |
| 79938449 | Deep Down | eopc | Medium | 7.58 | 7.8 |
| 119098096 | Aquatic Expedition | MINEGOLD3 | Hard | 7.79 | 8.5 |
| 50663150 | Deep Travel | BlueLite | Medium | 8.11 | 7.6 |
| 84441400 | Krakens Curse | FrostDragonGD | Medium | 8.23 | 6.6 |

IDs: `80044470, 79938449, 119098096, 50663150, 84441400`

**7. Shipwreck  (only 4 found, fill by hand)**, tier 8.5-11

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 8852851 | Dark Sea | Mazl | Medium | 8.61 | 6.2 |
| 123911878 | Bubbles | OliXor | Hard | 8.63 | 8 |
| 129235342 | Sea travel | FikasoZERO | Hard | 9.39 | 7.8 |
| 104968496 | Tidal Line | Sp4rce | Hard | 10.2 | 7.4 |

IDs: `8852851, 123911878, 129235342, 104968496`

**8. Midnight Zone**, tier 11-14

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 4500994 | Blue Marine | ChaozAF | Hard | 11.86 | 6.7 |
| 124820378 | Deep Echo | DangerousROBOT | Hard | 12.13 | 8.3 |
| 82261227 | WATERFALL | a2susie | Hard | 12.82 | 7.1 |
| 108501057 | Ocean dive | caerbanoc | Hard | 13.22 | 6.9 |
| 95594197 | Underwater  | MoVavi | Hard | 13.35 | 7.9 |

IDs: `4500994, 124820378, 82261227, 108501057, 95594197`

**9. The Trench**, tier 14-18

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 86565813 | Fishbass | fishbass | Insane | 16.04 | 7.2 |
| 68068624 | Shallow Dive | GMDBlue | Insane | 16.1 | 8.6 |
| 29374473 | Gust Dive | WOOGI1411 | Insane | 17.18 | 7.7 |
| 11625638 | Sparklic Ocean | Jindotgae | Insane | 17.19 | 6.9 |
| 119057545 | WEIRD FISHES | iKoty | Insane | 17.7 | 8.4 |

IDs: `86565813, 68068624, 29374473, 11625638, 119057545`

**10. The Leviathan  (only 4 found, fill by hand)**, tier 18-26

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 63753778 | Deep Swim | GMDBlue | Insane | 18.74 | 7.1 |
| 89807521 | FISH FISH GODMODE | whoiskeve | Extreme | 20.98 | 6.6 |
| 107653994 | vast waters | HangyKing | Extreme | 21.92 | 7.4 |
| 116352044 | wiggle water | ikkyseen | Extreme | 22 | 7.2 |

IDs: `63753778, 89807521, 107653994, 116352044`

## Neon Grid

*Boot up, break through the firewall, reach the core.*

- **ID:** `neon-grid`, map goes **up**, 50 levels in 10 chapters
- **Look:** Black with magenta and cyan neon, a scrolling synthwave grid floor, scanline flicker, the path drawn as circuit traces with right angles.

**1. Boot Sequence**, tier 1-1.9

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 126185639 | DIGITAL Z | Bluepper | Easy | 1.16 | 7.3 |
| 90771665 | Electro House | Danolex | Easy | 1.65 | 7.4 |
| 121671041 | synthetic fun field | Cluncherp | Easy | 1.78 | 8 |
| 113258273 | MECHANICAL | Ad0NAY27GD | Easy | 1.85 | 7.8 |
| 72817922 | Electro Showdown | HTigerzGD | Easy | 1.86 | 7.4 |

IDs: `126185639, 90771665, 121671041, 113258273, 72817922`

**2. Login**, tier 1.9-2.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 96550218 | memory Reboot | Blogde | Easy | 1.95 | 7.9 |
| 56455318 | Error | iIsane | Easy | 1.96 | 7.7 |
| 66971727 | Glitch Gremlin | spark | Easy | 2.05 | 7.6 |
| 141818587 | Break the System | EpiX07 | Easy | 2.22 | 7.9 |
| 109054383 | PIXELTHING | Akvaz | Easy | 2.59 | 8 |

IDs: `96550218, 56455318, 66971727, 141818587, 109054383`

**3. The Grid**, tier 2.6-3.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 139771614 | Funville Arcade | Apstrom | Easy | 2.64 | 7.7 |
| 87194709 | Infertechno | xVainaja | Easy | 2.66 | 8.4 |
| 109314619 | Laser Tag | R7nTy | Easy | 2.98 | 8.1 |
| 81925556 | SOUL OR SYSTEM | smear | Easy | 3.04 | 7.8 |
| 124587756 | Arcade Punk | robotchief | Easy | 3.21 | 7.6 |

IDs: `139771614, 87194709, 109314619, 81925556, 124587756`

**4. Data Stream**, tier 3.6-5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 116352656 | Generation Arcade | wspRocky | Medium | 3.77 | 7.8 |
| 113012789 | Electroman Heist | DreamZoneGD | Medium | 3.96 | 7.5 |
| 112369288 | The Retro Tower | 16lord | Medium | 3.99 | 7.9 |
| 70521879 | Neon Thrills | Oasis | Easy | 4.09 | 7.9 |
| 94817502 | Into Cyberspace | Whippie37 | Medium | 4.81 | 8.1 |

IDs: `116352656, 113012789, 112369288, 70521879, 94817502`

**5. Firewall**, tier 5-6.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 88519988 | Retrominator | Gekou | Medium | 5.02 | 7.9 |
| 4586404 | Techno Reactor | dhk2725 | Medium | 5.18 | 7.7 |
| 52917530 | ARRE Robot | izhar | Medium | 6.08 | 7.6 |
| 49347491 | Boss 4 Laser eye | Xender Game | Medium | 6.23 | 7.6 |
| 110475489 | Electronic Knocks | BJuanP | Medium | 6.41 | 7.8 |

IDs: `88519988, 4586404, 52917530, 49347491, 110475489`

**6. Overclock**, tier 6.5-8.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 5433594 | System Split | Picha | Medium | 6.77 | 7 |
| 129315468 | Mechanical Disaster | Xtrinsic | Medium | 7.27 | 7.2 |
| 61456298 | ProGramX | KuraiYonaka | Medium | 7.35 | 6.8 |
| 24277132 | Electronica | Matterz | Medium | 7.47 | 7 |
| 61651910 | Digital World | TempledoX | Medium | 8.08 | 7 |

IDs: `5433594, 129315468, 61456298, 24277132, 61651910`

**7. Malware**, tier 8.5-11

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 149408336 | Short Circuit | KingEggplant987 | Hard | 9.23 | 9.2 |
| 118418077 | Neon Assembly | iYene | Hard | 9.98 | 7.7 |
| 85143676 | Mechanical RootS | stanstanmansan | Hard | 10.71 | 7.7 |
| 123009297 | System Shutdown | Unbipentium | Hard | 10.72 | 8.2 |
| 103537789 | PixelLocked | gmdmann | Hard | 10.92 | 8.9 |

IDs: `149408336, 118418077, 85143676, 123009297, 103537789`

**8. Mainframe**, tier 11-14

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 37915591 | TECHnos | stubbypinata | Hard | 11.15 | 8.3 |
| 106977741 | CP Machine | pla | Hard | 11.89 | 8 |
| 15590593 | Cyberspace | potatoplayer | Hard | 12 | 8.4 |
| 72520719 | Pixel Terror | AAAAAlex | Hard | 12.14 | 8 |
| 25709518 | Electroman Insanity | TheDevon | Hard | 12.74 | 8.3 |

IDs: `37915591, 106977741, 15590593, 72520719, 25709518`

**9. Kernel Panic**, tier 14-18

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 91578396 | Core Complex | zNickname | Insane | 15.25 | 7.8 |
| 119058795 | The Time Machine | vayulena | Insane | 15.68 | 8 |
| 89316218 | Time Machine | ivyteal | Insane | 15.74 | 8.6 |
| 71612061 | pixel thingie | tenzk | Insane | 17.38 | 8.2 |
| 142874299 | Core | Krosshair | Insane | 17.83 | 8.6 |

IDs: `91578396, 119058795, 89316218, 71612061, 142874299`

**10. The Core**, tier 18-26

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 74710072 | Neon Raver | SleyGD | Insane | 18.94 | 8.3 |
| 78873287 | Mind Machine | Aimbotter | Insane | 19.87 | 8.4 |
| 105018739 | Neon Mixtape Tour | TwisterDude161 | Extreme | 23.08 | 8.6 |
| 86230468 | FAULTY CODE | TheRealXFuture | Extreme | 23.33 | 8.7 |
| 111731617 | Paranoid Android | Alass | Extreme | 24.26 | 9.3 |

IDs: `74710072, 78873287, 105018739, 86230468, 111731617`

## Frostbite

*A winter expedition up a frozen mountain.*

- **ID:** `frostbite`, map goes **up**, 49 levels in 10 chapters
- **Look:** Pale blue and white, falling snow, frosted card borders, icicles hanging from the header, the path as footprints in the snow.

**1. First Snow**, tier 1-1.9

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 128272104 | FROST VISIONS | hauxz | Easy | 1.17 | 8 |
| 67067298 | Aurora Veil | Edooox | Easy | 1.21 | 7.7 |
| 113126362 | Christmas Is Here | Hack695 | Easy | 1.42 | 7.9 |
| 127590202 | Cold | twigxcabaret | Easy | 1.85 | 7.6 |
| 129641436 | Forever Freeze | Breaker310 | Easy | 1.86 | 8 |

IDs: `128272104, 67067298, 113126362, 127590202, 129641436`

**2. Pine Woods**, tier 1.9-2.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 95507089 | Winterlude | Vicolor | Easy | 2.06 | 8.1 |
| 129933803 | Winter Blitz II | DuckNgl | Easy | 2.07 | 8 |
| 77617824 | Blizzard | AutoNick | Easy | 2.11 | 7.4 |
| 113246618 | A Divine Christmas | TwisterDude161 | Easy | 2.18 | 7.6 |
| 120278613 | 53 Frost bIh | kreno | Easy | 2.34 | 7.6 |

IDs: `95507089, 129933803, 77617824, 113246618, 120278613`

**3. Frozen Lake**, tier 2.6-3.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 122132864 | Crystal Caverns v2 | SupaCLUCK | Easy | 2.68 | 8 |
| 65990474 | Sminxmas | Grax | Easy | 2.69 | 7.2 |
| 78720337 | Joyfrost | SophPaprika | Easy | 2.85 | 7.6 |
| 60352859 | The Winter Ends | Met3o | Easy | 2.89 | 7.1 |
| 94861600 | Winterbliss | ivyteal | Easy | 3.07 | 7.9 |

IDs: `122132864, 65990474, 78720337, 60352859, 94861600`

**4. Snowdrift**, tier 3.6-5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 87166249 | winter holidays | Vizitek | Easy | 3.72 | 7.1 |
| 73765117 | Permafrost | Brimbis | Easy | 4.02 | 7.1 |
| 131182120 | Ice Age | VulitzGD | Easy | 4.07 | 7.5 |
| 87366435 | SnowBound | ZidaneGS | Medium | 4.74 | 7.6 |
| 65952945 | Crystal 48 | TheGalaxyCat | Medium | 4.87 | 7.2 |

IDs: `87166249, 73765117, 131182120, 87366435, 65952945`

**5. Ice Caves**, tier 5-6.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 21377852 | New Age Blizzard | Platnuu | Easy | 5.03 | 7.4 |
| 113495588 | Ice Melt | YakobNugget | Medium | 5.03 | 8.1 |
| 110971137 | Christmas Scavenge | ItzAdrift | Medium | 5.12 | 6.7 |
| 90241484 | ICE AGE COMING | ivyteal | Medium | 5.66 | 8.3 |
| 92718050 | Frozen Icefall | Dartling | Medium | 6 | 7.7 |

IDs: `21377852, 113495588, 110971137, 90241484, 92718050`

**6. Glacier**, tier 6.5-8.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 51962726 | Tundra | Jayuff | Medium | 6.84 | 7.4 |
| 96226630 | Glacier 15 | dolphe | Medium | 6.87 | 8.4 |
| 118415475 | Chillin on da clouD | mmssel | Hard | 7.2 | 7.4 |
| 85665630 | polar | orots | Medium | 7.36 | 7.5 |
| 65982096 | Snowblind | YakobNugget | Medium | 7.85 | 7.6 |

IDs: `51962726, 96226630, 118415475, 85665630, 65982096`

**7. Blizzard**, tier 8.5-11

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 620758 | frozen castle | StarBombKR | Hard | 8.93 | 6.1 |
| 61234515 | Awaiting Blizzard | ItzMezzo | Medium | 9.09 | 7 |
| 20980504 | Frozen Peak | EpicLucas | Medium | 9.14 | 7 |
| 18379283 | frozen sector | vismuth | Hard | 9.86 | 7.4 |
| 11251508 | FireFrost Rebirth | Minesap | Hard | 10.2 | 7.3 |

IDs: `620758, 61234515, 20980504, 18379283, 11251508`

**8. Whiteout**, tier 11-14

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 15107687 | Permafrost Caverns | LmAnubis | Hard | 11.19 | 7.4 |
| 76050147 | polarizing | NateFH | Hard | 11.89 | 7.5 |
| 88726421 | Frigid Voyage | Terraform | Hard | 11.97 | 8.5 |
| 113484363 | A Farbidi Christmas | TMco | Hard | 12.63 | 7.9 |
| 62345670 | Crystal Peak | CameronDane | Hard | 13.02 | 7.4 |

IDs: `15107687, 76050147, 88726421, 113484363, 62345670`

**9. Frozen Peak  (only 4 found, fill by hand)**, tier 14-18

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 81351691 | Chromatic Winter | LifeCheck0 | Insane | 15.16 | 6.2 |
| 95477471 | Frostbite | DrSandwich | Insane | 15.59 | 7.1 |
| 93316755 | Recrystallized | pierce60 | Insane | 15.75 | 7.9 |
| 8091369 | Frozen Space | Aquatias | Insane | 16.2 | 6.9 |

IDs: `81351691, 95477471, 93316755, 8091369`

**10. Absolute Zero**, tier 18-26

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 110479533 | Cold Level Go BRRRR | MrSupremeGD | Extreme | 21.25 | 6.8 |
| 112777891 | Nacreous Snowmelt | YraX | Extreme | 21.41 | 7 |
| 89437280 | stand in the snow | heheJorse | Extreme | 21.8 | 7.2 |
| 69646791 | Frozen | RatQuesadilla | Extreme | 23.76 | 7.2 |
| 28880422 | Aurora | TheKris | Extreme | 23.88 | 6.6 |

IDs: `110479533, 112777891, 89437280, 69646791, 28880422`

## Overgrowth

*From a single seed to the top of the world tree.*

- **ID:** `overgrowth`, map goes **up**, 50 levels in 10 chapters
- **Look:** Greens and warm sunlight, drifting leaves and petals, vines growing along the path as you clear chapters, flowers blooming on cleared nodes.

**1. The Seed**, tier 1-1.9

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 129434648 | Flowers III | SilveiraGD | Easy | 1.17 | 7.4 |
| 138810051 | Foggy Meadows | rileynya | Easy | 1.2 | 8 |
| 95484955 | Petal Patch | Ghotstav | Easy | 1.28 | 7.4 |
| 120893454 | lucent garden | LupoDZN | Easy | 1.3 | 7.7 |
| 104748225 | Audio Jungle | Sobeann | Easy | 1.72 | 8 |

IDs: `129434648, 138810051, 95484955, 120893454, 104748225`

**2. Sprout**, tier 1.9-2.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 110148863 | Flower Festival | NGTofficial | Easy | 1.95 | 7.4 |
| 115528545 | Silhouette Garden | Vizitek | Easy | 2.03 | 7.7 |
| 122121203 | Law of the Jungle | early20rager | Easy | 2.04 | 7.5 |
| 148664236 | art garden | AtomicRest | Medium | 2.06 | 8.4 |
| 113246934 | Forestopia | StyphonTV | Easy | 2.38 | 8.4 |

IDs: `110148863, 115528545, 122121203, 148664236, 113246934`

**3. Meadow**, tier 2.6-3.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 108440528 | Hybrid Nature | doritos1 | Easy | 2.78 | 7.4 |
| 117265082 | Meadow | BloomOcean | Easy | 2.87 | 8.3 |
| 153234439 | World Blossom | InideuX | Medium | 3 | 9 |
| 73955917 | Deep Forest | Gepsoni4 | Easy | 3.09 | 7.4 |
| 85146968 | Cherry Blossom | cherryteam | Easy | 3.12 | 7.1 |

IDs: `108440528, 117265082, 153234439, 73955917, 85146968`

**4. Flower Field**, tier 3.6-5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 65227464 | Dream flower | Xender Game | Easy | 3.7 | 8.9 |
| 96257670 | Rosegold | KryptGMD | Easy | 3.86 | 7.8 |
| 95506191 | Moonflowers | rply | Easy | 3.95 | 8.2 |
| 124843179 | lotus flower | min479 | Medium | 4.06 | 8 |
| 94472929 | Flowers Rush | WarningGoat | Medium | 4.26 | 7.8 |

IDs: `65227464, 96257670, 95506191, 124843179, 94472929`

**5. Bamboo Grove**, tier 5-6.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 142211671 | Shadow Garden | agdor | Medium | 5.14 | 7 |
| 110535166 | Electric Algal Bloom | ivyteal | Easy | 5.18 | 8.5 |
| 89330236 | Space Jungle | Arturlist | Medium | 5.78 | 7.4 |
| 110924002 | sky garden | Grenada | Medium | 5.81 | 7.6 |
| 34778278 | Natures Essence | LmAnubis | Medium | 6 | 7.6 |

IDs: `142211671, 110535166, 89330236, 110924002, 34778278`

**6. Old Forest**, tier 6.5-8.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 115453262 | The undergarden | wallywalrus | Medium | 6.75 | 7.5 |
| 104003332 | Flowering Rain | cWinter | Medium | 6.79 | 7.1 |
| 104660020 | The Garden of Eden | XCYNICX | Medium | 6.96 | 7.9 |
| 21877979 | Rose At Dawn | Evasium622 | Medium | 7.23 | 6.4 |
| 86875329 | bloom | AppleCr | Medium | 8.28 | 6.8 |

IDs: `115453262, 104003332, 104660020, 21877979, 86875329`

**7. Rainforest**, tier 8.5-11

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 108417649 | Flower Garden | iwabi | Hard | 8.73 | 6.7 |
| 116644756 | Floral CatastrophE | stanstanmansan | Medium | 8.73 | 8.8 |
| 11384178 | ForestHell | Dorami | Hard | 9.35 | 7 |
| 111209234 | Funky Grove | GdEnDzoNe | Hard | 9.47 | 7.2 |
| 24318979 | Forests Of Sherwood | DysprosiaX | Hard | 10.96 | 7.5 |

IDs: `108417649, 116644756, 11384178, 111209234, 24318979`

**8. Canopy**, tier 11-14

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 69381082 | Sakura | zGodYT | Hard | 11.04 | 7.5 |
| 51865473 | Diamond Rose | MrMeurick | Hard | 11.06 | 7.4 |
| 138268336 | FLOWER POWER | Kcool101 | Hard | 11.84 | 8.7 |
| 72200919 | Marshy Meadows | GDZenmuron | Hard | 12.2 | 8.4 |
| 86938743 | Where Flowers Lead | Snoozzzing | Hard | 13.33 | 7.4 |

IDs: `69381082, 51865473, 138268336, 72200919, 86938743`

**9. Ancient Roots**, tier 14-18

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 96182791 | FLORAL STROBE | ivyteal | Hard | 14.84 | 8.2 |
| 92719108 | xGARDENx | ElectricNJ | Insane | 16.71 | 8.2 |
| 115351997 | Flowering | xTet | Insane | 17.25 | 8.8 |
| 90763727 | rose | Eggsncoffee | Insane | 17.47 | 8.3 |
| 112555436 | ElatedBlossomLTD | ElectricNJ | Insane | 17.61 | 8.6 |

IDs: `96182791, 92719108, 115351997, 90763727, 112555436`

**10. The World Tree**, tier 18-26

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 84460591 | Nature Dreams | kaacu | Insane | 18.75 | 7.8 |
| 81816424 | Delightful Blossoms | Sparkle224 | Insane | 19.01 | 8.1 |
| 94068248 | gardening map  | kalculus19 | Extreme | 22.93 | 8 |
| 93490967 | Electric Forest | motheye | Extreme | 23.27 | 7.8 |
| 108963146 | OUTPUT SPRING | TheRealXFuture | Extreme | 24.11 | 7.7 |

IDs: `84460591, 81816424, 94068248, 93490967, 108963146`

## Dreamscape

*Falling asleep, and sinking from sweet dreams into nightmares.*

- **ID:** `dreamscape`, map goes **down**, 50 levels in 10 chapters
- **Look:** Soft pastel purple at the top fading into dark red and black at the bottom, floating sparkles, a wobbly hand-drawn path, the map slowly getting darker each chapter.

**1. Drowsy**, tier 1-1.9

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 98904941 | Cyberphobia | ZubwaR | Easy | 1.16 | 7.2 |
| 86962653 | Kinemortophobia | NagromX | Easy | 1.16 | 7.9 |
| 96972965 | Dream Odyssey | scesrae | Easy | 1.76 | 7.7 |
| 130682663 | Insomnia RM | Wod | Easy | 1.86 | 7.6 |
| 93313846 | Dream Last Time | KoromiGD | Easy | 1.88 | 7.1 |

IDs: `98904941, 86962653, 96972965, 130682663, 93313846`

**2. Daydream**, tier 1.9-2.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 3895847 | Insomnia | Dako | Easy | 2.14 | 6.9 |
| 143067501 | My Fantasy | Jesus94 | Easy | 2.19 | 7.7 |
| 79637805 | Lucid | Emily419 | Easy | 2.19 | 7.1 |
| 47770907 | Dreamy Abyss | f3lixsram | Easy | 2.24 | 7.1 |
| 124754948 | Dreamquest | TheCubedGuy | Easy | 2.38 | 7.7 |

IDs: `3895847, 143067501, 79637805, 47770907, 124754948`

**3. Wonderland**, tier 2.6-3.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 113264016 | Fever Time | Arkoon | Easy | 2.74 | 7.6 |
| 56885977 | All Inside My Dreams | StevenKsttle | Easy | 3.04 | 7.5 |
| 146198128 | Phantom Duality | TNTking531 | Easy | 3.05 | 8 |
| 84285168 | DreamScape | LifeCheck0 | Easy | 3.07 | 7.2 |
| 111249494 | selaphobia | Pongix | Easy | 3.14 | 8 |

IDs: `113264016, 56885977, 146198128, 84285168, 111249494`

**4. Lucid**, tier 3.6-5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 106109523 | Lavender Dreams | DiddyChud | Easy | 3.66 | 7.5 |
| 68745751 | Foreshadow | Spycold | Easy | 3.72 | 7.4 |
| 69056499 | daydreamer | linus02 | Easy | 3.77 | 7.7 |
| 126786357 | DreamLights | Lunar220 | Medium | 3.84 | 7.7 |
| 80906353 | DREAM NEVER SEEN | NotCyanide | Medium | 4.07 | 7.7 |

IDs: `106109523, 68745751, 69056499, 126786357, 80906353`

**5. Drifting**, tier 5-6.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 57550102 | Upbeat Illusion | Howler | Medium | 5.15 | 6.8 |
| 64720714 | fantastic dream | pyshoGD | Medium | 5.17 | 7.4 |
| 2123704 | Valley of Dreams | noobas | Medium | 5.78 | 8.2 |
| 9730906 | Uranus Fantasy II | GuraNuS | Medium | 5.92 | 6.9 |
| 95806581 | Hayfever | 1ROY | Medium | 6.38 | 8.5 |

IDs: `57550102, 64720714, 2123704, 9730906, 95806581`

**6. Restless**, tier 6.5-8.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 149131454 | daydreaming | Bakonator | Hard | 6.5 | 9 |
| 88909678 | Dream   | Danze2612 | Hard | 6.72 | 8.1 |
| 120549450 | Sheepiful Difference | Cele5tial | Medium | 7.2 | 7.9 |
| 67000241 | Farewell Dream | fufafac | Medium | 7.26 | 7.9 |
| 97990129 | Olanzapine Dreams | Vadi | Medium | 8.02 | 8.3 |

IDs: `149131454, 88909678, 120549450, 67000241, 97990129`

**7. Uneasy**, tier 8.5-11

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 127950287 | TheoryOfNightmares2 | DreamZoneGD | Medium | 9.27 | 8.1 |
| 135382063 | OnRoseWalk Insomniac | Tro5 | Hard | 10.07 | 7.6 |
| 105330253 | Dreamcatcher | Crysticai | Hard | 10.08 | 7.7 |
| 127572909 | Imaginal Seasons | Bibuu | Hard | 10.11 | 7.7 |
| 80994187 | Haunty Halls | ItzElectrix | Hard | 10.45 | 7.5 |

IDs: `127950287, 135382063, 105330253, 127572909, 80994187`

**8. Night Terrors**, tier 11-14

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 73304066 | Dreamin  | Gtnaon8 | Hard | 11.07 | 7.9 |
| 86990515 | Daydream Adventure | Anya21 | Hard | 11.87 | 7.8 |
| 16047165 | Awakening | goose | Hard | 12.23 | 7.6 |
| 65412304 | Twisted Fantasy | ToastLord | Hard | 12.33 | 8.4 |
| 108403301 | We Can Dream | RevueGD | Hard | 13.23 | 7.4 |

IDs: `73304066, 86990515, 16047165, 65412304, 108403301`

**9. Sleep Paralysis**, tier 14-18

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 94030091 | Elucidator | Gusearth | Hard | 14.77 | 8.4 |
| 127617884 | Hopes and Dreams | fnafbonnie2012 | Insane | 15.18 | 8.2 |
| 139130794 | Pipe Dream | Bonsow | Insane | 15.82 | 9 |
| 97615807 | Fantasy Seal | X2004 | Insane | 16 | 8.9 |
| 87932531 | Fool Moon Paranoid | unne | Insane | 16.08 | 9 |

IDs: `94030091, 127617884, 139130794, 97615807, 87932531`

**10. Wake Up**, tier 18-26

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 152262965 | Forever Fantasy | 2Marley2 | Extreme | 21 | 8.5 |
| 123186264 | A Fleeting Reverie | Exscher | Extreme | 21.29 | 8.9 |
| 119653522 | Steel Terrors | DreamZoneGD | Extreme | 21.52 | 8.6 |
| 141179568 | Paranoid | Deppied | Extreme | 21.56 | 8.7 |
| 126978758 | Sleepwalking | Waterbound | Extreme | 22.44 | 8.1 |

IDs: `152262965, 123186264, 119653522, 141179568, 126978758`

## Olympus

*Myths and legends: earn your place among the gods.*

- **ID:** `olympus`, map goes **up**, 42 levels in 10 chapters
- **Look:** Marble white and gold, Greek columns framing the screen, golden laurel around cleared nodes, the path as a staircase up the mountain.

**1. The Mortal Realm  (only 1 found, fill by hand)**, tier 1-1.9

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 74261049 | Olympic Faith | Zhak | Easy | 1.11 | 7.2 |

IDs: `74261049`

**2. Oracle**, tier 1.9-2.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 55644969 | God Yeeter | Danzmen | Easy | 2.05 | 7.2 |
| 107221860 | Real Legends | GDTicLos | Easy | 2.12 | 8.3 |
| 125493611 | CELESTIAL PINNACLE | StraRQ | Easy | 2.18 | 7.4 |
| 60830850 | Sword Dance | akApple | Easy | 2.21 | 6.7 |
| 140226997 | Castle Rock | wetols | Easy | 2.38 | 8.4 |

IDs: `55644969, 107221860, 125493611, 60830850, 140226997`

**3. Labyrinth  (only 4 found, fill by hand)**, tier 2.6-3.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 72518353 | Ancient Magic | Galaxxyss | Easy | 2.67 | 6.8 |
| 14526561 | Magic Lab | GrenAde | Easy | 2.77 | 6 |
| 127838029 | Kingdom | CyanBoi | Easy | 2.97 | 7.5 |
| 92567334 | The Icon Kingdom | Twandash | Easy | 3.06 | 6.5 |

IDs: `72518353, 14526561, 127838029, 92567334`

**4. Trials of Heracles**, tier 3.6-5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 95789062 | Barcode Valkyrie | johdanlop | Medium | 3.83 | 8.6 |
| 61656103 | Claim Our Throne | DYZEX | Easy | 3.87 | 7.6 |
| 71009727 | Celestial Surge | royen | Easy | 3.96 | 7.2 |
| 77660587 | Neon Castle | PotatoBaby | Easy | 4.27 | 7 |
| 5678682 | Chrome Castle | DWShin | Medium | 4.91 | 7.4 |

IDs: `95789062, 61656103, 71009727, 77660587, 5678682`

**5. The Underworld**, tier 5-6.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 59884271 | Enchanted Villa | Furorem | Medium | 5.6 | 7.6 |
| 97480971 | Slydens Castle | SoulzGaming | Medium | 5.6 | 7.8 |
| 124795152 | SWORD AND SAMPLERY | sweetsilver | Medium | 5.79 | 8 |
| 107968177 | wizardy | lemumn | Medium | 5.92 | 7.8 |
| 31751923 | Titan Dance | Juhou | Medium | 6.22 | 7.6 |

IDs: `59884271, 97480971, 124795152, 107968177, 31751923`

**6. Titanomachy**, tier 6.5-8.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 74747627 | magical Realm | oaf | Medium | 6.8 | 7.6 |
| 56964387 | Skies of Olympia | kDarko | Medium | 6.94 | 7.1 |
| 49994214 | Against the God | 1374 | Medium | 7.02 | 8.1 |
| 121624148 | wizardy 2 | lemumn | Hard | 7.42 | 7.9 |
| 33124814 | Light Knight | ML500 | Medium | 7.6 | 7.5 |

IDs: `74747627, 56964387, 49994214, 121624148, 33124814`

**7. Valhalla**, tier 8.5-11

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 48570673 | Magic Trip | Darwin | Medium | 8.79 | 7.4 |
| 62315442 | magical symphony  | Vfighter | Medium | 9.07 | 7.2 |
| 110534770 | Hollow Knight | SaraGM | Hard | 9.99 | 6.8 |
| 96063585 | THIS MAGIC TRAVEL | VEONE | Hard | 10.11 | 7.1 |
| 29183052 | Castle of Redemption | Grabajusz | Hard | 10.89 | 6.7 |

IDs: `48570673, 62315442, 110534770, 96063585, 29183052`

**8. Ragnarok**, tier 11-14

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 14193650 | The Legend  | LaSaria | Hard | 11.7 | 7.7 |
| 121836008 | The Divine Chord | MissBurnout | Hard | 12.46 | 8.7 |
| 113985283 | HYPER MAGIC BEAM | TornadoMan616 | Hard | 12.81 | 8.5 |
| 87174085 | Magical Funk | EstebannGD | Hard | 12.9 | 7.8 |
| 73056190 | Celestial Dimension | Anya21 | Hard | 13.98 | 7.8 |

IDs: `14193650, 121836008, 113985283, 87174085, 73056190`

**9. Mount Olympus**, tier 14-18

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 17382902 | Dual Knight | dhk2725 | Insane | 15.75 | 7.6 |
| 27380464 | Future Knight | RyanAB | Insane | 16.15 | 7.3 |
| 95290558 | Magic Life | Astraa | Insane | 16.28 | 7.7 |
| 33389349 | Anubis Gate | F5night | Insane | 16.68 | 8.3 |
| 48993719 | Soul Knight | gdParallax | Insane | 17.75 | 7.7 |

IDs: `17382902, 27380464, 95290558, 33389349, 48993719`

**10. Throne of the Gods  (only 2 found, fill by hand)**, tier 18-26

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 26258120 | Osiris | jakerz95 | Insane | 19.29 | 7.2 |
| 94505292 | Yggdrasil | vismuth | Extreme | 21.12 | 6.9 |

IDs: `26258120, 94505292`

## Chronos

*A trip through time, from the first second to the end of eternity.*

- **ID:** `chronos`, map goes **up**, 50 levels in 10 chapters
- **Look:** Bronze and amber, a giant clock face behind the map whose hand points at your current chapter, ticking gears in the corners, sand falling instead of embers.

**1. Tick**, tier 1-1.9

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 88494611 | Eternal | YunHaSeu14 | Easy | 1.04 | 7.7 |
| 108879915 | Minutest Reborn | Earthum | Easy | 1.11 | 7.2 |
| 57317894 | Time flies | OSIRIS GD | Easy | 1.16 | 7.3 |
| 142691128 | future hope | LupoDZN | Easy | 1.71 | 7 |
| 110695801 | Memory Lane | ItzAdrift | Easy | 1.9 | 8.2 |

IDs: `88494611, 108879915, 57317894, 142691128, 110695801`

**2. Tock**, tier 1.9-2.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 92901605 | Momento Mori | BuiltInMacro | Easy | 2.08 | 7.6 |
| 75281685 | Lost in Time | ivyteal | Easy | 2.09 | 7.9 |
| 88873265 | time plus tragedy | rply | Easy | 2.12 | 7.8 |
| 145021004 | flora2future | archermeta | Easy | 2.15 | 8.1 |
| 85689619 | We of the future | truongwf | Easy | 2.27 | 7.3 |

IDs: `92901605, 75281685, 88873265, 145021004, 85689619`

**3. Yesterday**, tier 2.6-3.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 65626791 | Time Warp | AbstractDark | Easy | 2.85 | 7.4 |
| 65244783 | past | neigefeu | Easy | 2.93 | 8.5 |
| 110692530 | CYBER INFINITY | Extrox | Easy | 3.04 | 7.4 |
| 112413278 | Void of Time | JustFili | Medium | 3.17 | 7.9 |
| 87073548 | About time | Kiriia | Easy | 3.21 | 7.6 |

IDs: `65626791, 65244783, 110692530, 112413278, 87073548`

**4. Antiquity**, tier 3.6-5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 115860579 | Space Time Force | DreamZoneGD | Easy | 3.75 | 7.3 |
| 105453159 | Forever | Defentum | Easy | 3.8 | 8.5 |
| 51616869 | Nostalgic Travel | TeamThrowback | Easy | 4.21 | 8 |
| 86935458 | A Final Memorial | ItzKiba | Easy | 4.68 | 7.8 |
| 92059774 | Lost To Time | Billyg1122 | Easy | 4.99 | 7.6 |

IDs: `115860579, 105453159, 51616869, 86935458, 92059774`

**5. Middle Ages**, tier 5-6.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 69867020 | A Memorable Note | Zoroa | Medium | 5.03 | 8.3 |
| 85182933 | No Time To Die | MrSpaghetti | Easy | 5.1 | 7.8 |
| 75350682 | Infinite chase | CocoXs32 | Medium | 5.11 | 7.9 |
| 58946577 | memories | Xender Game | Medium | 5.21 | 7.9 |
| 60878509 | Nostalgic Journey | TeamThrowback | Medium | 6.35 | 8.5 |

IDs: `69867020, 85182933, 75350682, 58946577, 60878509`

**6. Renaissance**, tier 6.5-8.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 120561319 | One minute | eggslon | Hard | 6.82 | 7.7 |
| 100124550 | Infinite Powa | Razzley | Medium | 7.53 | 7 |
| 113546457 | the room with clocks | DianaGWCB | Medium | 7.59 | 7.5 |
| 72946432 | The Infinite Hole | spl1nt | Hard | 8.16 | 7.2 |
| 98959233 | Future | residual | Hard | 8.25 | 7.5 |

IDs: `120561319, 100124550, 113546457, 72946432, 98959233`

**7. Industrial Age**, tier 8.5-11

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 56859910 | Golden Future | SuprianGD  | Medium | 8.86 | 7.4 |
| 65725681 | Clocktown | Vicolor | Hard | 9.28 | 7.9 |
| 89164098 | BIG TIME | truongwf | Hard | 10.23 | 7.9 |
| 131422225 | Time Lapse BD | srcomedia | Hard | 10.71 | 7.9 |
| 130046620 | Chronologic | Hypno | Hard | 10.94 | 8.2 |

IDs: `56859910, 65725681, 89164098, 131422225, 130046620`

**8. Present Day**, tier 11-14

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 93979993 | timeless dawn | sscyt | Hard | 11.17 | 7.7 |
| 4683194 | The Final Hour | Vlacc | Hard | 11.74 | 7.3 |
| 10479334 | Rainbow Future | dhk2725 | Hard | 13.06 | 7.4 |
| 52210597 | MEMORY | BIANOX | Hard | 13.06 | 7.7 |
| 18156693 | Chrono Sanctuary | Deevoo | Hard | 13.74 | 7.8 |

IDs: `93979993, 4683194, 10479334, 52210597, 18156693`

**9. Far Future**, tier 14-18

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 136821628 | how long is forever | bluehuman05 | Insane | 16 | 7.8 |
| 106109673 | Infinite Decimal Pi | cosmokobold | Insane | 16.16 | 7.6 |
| 96904106 | Golden Future II | SuprianGD  | Insane | 16.88 | 7.9 |
| 82595578 | My Time | Blueskiii | Insane | 16.89 | 7.8 |
| 139749669 | BEFOREVER | WarningGoat | Insane | 17.67 | 8 |

IDs: `136821628, 106109673, 96904106, 82595578, 139749669`

**10. End of Time**, tier 18-26

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 88559663 | Hazy Memories | oleki | Extreme | 20.79 | 8.7 |
| 83801688 | Miscellaneous Memory | Enfur | Extreme | 21.24 | 7.9 |
| 67699606 | Time Pulse | Xinpa | Extreme | 21.97 | 9 |
| 118533277 | Momentary Affection | TheBlackHell | Extreme | 22.6 | 9.3 |
| 122269216 | time dilation | shmigels | Extreme | 25 | 9 |

IDs: `88559663, 83801688, 67699606, 118533277, 122269216`

## Tempest

*Chasing the storm: from the first raindrop into the eye of the hurricane.*

- **ID:** `tempest`, map goes **up**, 48 levels in 10 chapters
- **Look:** Slate gray and electric yellow, slanted rain, lightning flashes that briefly light up the whole map, a zig-zag lightning-bolt path.

**1. Drizzle  (only 4 found, fill by hand)**, tier 1-1.9

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 119592250 | atomic storm | GHHH | Easy | 1.13 | 6.6 |
| 66689817 | Shock Therapy | Edooox | Easy | 1.22 | 7.7 |
| 56687274 | lightning vortex | dakiro | Easy | 1.82 | 6.6 |
| 128446426 | Fully Charged | PepeTheGod | Easy | 1.9 | 8.6 |

IDs: `119592250, 66689817, 56687274, 128446426`

**2. Overcast**, tier 1.9-2.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 82031904 | Voltage | kelemsk | Easy | 1.9 | 6.9 |
| 135989737 | thunderscape | R3XX3R | Easy | 1.91 | 7.7 |
| 107501498 | Windswept Way | scorpsi | Easy | 2.09 | 7.6 |
| 113886832 | Zap Cannon | Raivolt | Easy | 2.16 | 7.9 |
| 118881262 | Discharge | DangerKat | Easy | 2.34 | 7.6 |

IDs: `82031904, 135989737, 107501498, 113886832, 118881262`

**3. Gusts**, tier 2.6-3.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 128334674 | Quartz Winds | FlaMiRedDash | Medium | 2.79 | 7.4 |
| 58074935 | HyperCharged | Yendis | Easy | 2.84 | 8 |
| 150829754 | VOLTSTORM | Failcat | Easy | 2.86 | 8.2 |
| 143197178 | Living In The Static | SkullyHop | Easy | 3.09 | 7.5 |
| 91817583 | Rain Dance | jrocks5455 | Easy | 3.28 | 9 |

IDs: `128334674, 58074935, 150829754, 143197178, 91817583`

**4. Downpour**, tier 3.6-5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 86940256 | Electrical Room | LightPotatoDev | Easy | 4.05 | 7.9 |
| 1891945 | Electric Mine | TrueNature | Medium | 4.12 | 7.1 |
| 145725403 | rainy day | grebe | Hard | 4.2 | 7.8 |
| 142690235 | Plasma | DangerousROBOT | Medium | 4.71 | 7.8 |
| 116586882 | Thunderstrike | Interstellar Ca | Easy | 4.9 | 7.3 |

IDs: `86940256, 1891945, 145725403, 142690235, 116586882`

**5. Thunderclouds  (only 4 found, fill by hand)**, tier 5-6.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 73402938 | Heart of the Storm | n68 | Medium | 5.23 | 7.6 |
| 87490309 | Storm Maker | fruitsnack | Medium | 5.26 | 8.5 |
| 98065104 | Toxic Surge | GiaMmiX | Medium | 5.94 | 7.3 |
| 149402454 | Static | CubicShadow | Hard | 6 | 10 |

IDs: `73402938, 87490309, 98065104, 149402454`

**6. Supercell**, tier 6.5-8.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 114277968 | Charge | HoolyDuck | Medium | 6.75 | 8.3 |
| 67197842 | Anger Storm | MUGNA | Medium | 6.76 | 7.7 |
| 66526872 | Hypercharged Rhythm | NateRavenno | Medium | 6.87 | 7.4 |
| 66007905 | Color Discharge | Darite | Medium | 7.08 | 7 |
| 20343523 | Fast as Lightning X | potatoplayer | Medium | 7.29 | 7.7 |

IDs: `114277968, 67197842, 66526872, 66007905, 20343523`

**7. Hailstorm**, tier 8.5-11

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 114998808 | EVERSTORM | pgunny | Hard | 8.7 | 7.6 |
| 144708907 | Electric Haywire | Knocturnall | Hard | 8.79 | 8.1 |
| 10411548 | Electric Landscape | TamaN | Medium | 8.85 | 6.9 |
| 59460566 | Gravitation Surge | J735 | Medium | 9.37 | 7.5 |
| 72532981 | static shock | RatQuesadilla | Hard | 10.97 | 7.6 |

IDs: `114998808, 144708907, 10411548, 59460566, 72532981`

**8. Tornado Alley**, tier 11-14

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 82015235 | Lightning Speed | LazerBlitz | Hard | 11.18 | 7.7 |
| 88813627 | Surge Overload | ZendyZW | Hard | 11.69 | 7.7 |
| 33457286 | TEMPEST | OverZero | Hard | 11.7 | 7.8 |
| 62521060 | Zap | Darwin | Hard | 12.95 | 7.6 |
| 58097797 | Stormshard | Kelleyxp | Hard | 13.92 | 7.7 |

IDs: `82015235, 88813627, 33457286, 62521060, 58097797`

**9. The Eye**, tier 14-18

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 52757208 | Surgeragon | HHyper | Hard | 15.02 | 8.3 |
| 16592526 | Electric Facility | AbstractDark | Insane | 15.32 | 7.8 |
| 122762323 | VolteoShock | Kazeshini | Insane | 15.46 | 8.3 |
| 21280245 | Digital Shockwave | BIANOX | Insane | 15.63 | 7.7 |
| 95600181 | the rain still falls | danielsbadkarma | Insane | 16.83 | 8.2 |

IDs: `52757208, 16592526, 122762323, 21280245, 95600181`

**10. Tempest**, tier 18-26

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 78218845 | System Surge | SoDaZ | Insane | 18.11 | 8 |
| 117499494 | SURGE | RatQuesadilla | Insane | 18.14 | 8.5 |
| 62875785 | Surge of Renewal | N3moProd | Insane | 18.16 | 7.5 |
| 89201076 | Dismal Duststorm | Multiverse55 | Extreme | 21.35 | 7.5 |
| 83098728 | TORNADO | BIANOX | Extreme | 21.9 | 8.2 |

IDs: `78218845, 117499494, 62875785, 89201076, 83098728`

## Golden Age

*The classics. Demons from GD 1.0 to 1.9 that defined the game.*

- **ID:** `golden-age`, map goes **up**, 50 levels in 10 chapters
- **Look:** Old-school GD: the classic blue gradient background, the original button sprites, gold borders and a sepia tint, the path as a pixel trail.

**1. Version 1.0**, tier 1-1.9

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 156473 | Maximum Risk | FunnyGame | Easy | 1.72 | 6.5 |
| 1233956 | CybericDemon | ZenthicAlpha | Easy | 1.77 | 6.5 |
| 1424106 | Electronic Demon | Sumsar | Easy | 1.86 | 6.5 |
| 3543219 | Speed Racer | ZenthicAlpha | Easy | 1.87 | 7 |
| 776919 | Genesis | FunnyGame | Easy | 1.87 | 6.2 |

IDs: `156473, 1233956, 1424106, 3543219, 776919`

**2. Early Days**, tier 1.9-2.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 3000828 | Cosmic dreamer | CdlAwesomeMe | Easy | 1.93 | 6.7 |
| 947301 | CrepusculeDynamix | crepuscole | Easy | 1.99 | 6.4 |
| 11588490 | Ultra Paracosm | iIiRulasiIi | Easy | 2.05 | 6.5 |
| 3489868 | Uprise | ZenthicAlpha | Easy | 2.06 | 6.7 |
| 665521 | twinkling world | Gelt | Easy | 2.57 | 6.5 |

IDs: `3000828, 947301, 11588490, 3489868, 665521`

**3. The Classics**, tier 2.6-3.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 890580 | Three forts | vismuth | Easy | 2.73 | 7.1 |
| 4924197 | partyt r igng | Iid4sh3riI | Easy | 2.8 | 6.6 |
| 1072272 | prohibited prison | vismuth | Easy | 2.95 | 7.1 |
| 10707888 | The Massacre | dudley | Easy | 3.11 | 7 |
| 1830507 | line land | noobas | Easy | 3.19 | 6.8 |

IDs: `890580, 4924197, 1072272, 10707888, 1830507`

**4. Hall of Fame**, tier 3.6-5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 8254106 | Archetype | dudley | Easy | 3.88 | 7 |
| 2715001 | Punk Hazard | RoXion | Medium | 3.98 | 7.1 |
| 286279 | BIOhazard | tunar98 | Medium | 4.17 | 7.2 |
| 7859839 | Liberation | Pwnzified | Easy | 4.7 | 7.2 |
| 2080758 | VuLtRAGon |  | Medium | 4.88 | 7.3 |

IDs: `8254106, 2715001, 286279, 7859839, 2080758`

**5. Old Guard**, tier 5-6.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 8932480 | Radiotion | DWShin | Medium | 5.14 | 7.5 |
| 1871650 | Unstable | Zeronium | Medium | 5.9 | 7.4 |
| 2620443 | The Hazard Factory |  | Medium | 5.92 | 7.3 |
| 10972106 | Solar Circles | D4rkGryf | Medium | 5.93 | 7.3 |
| 7757896 | The Mechanism | TriAxis | Medium | 6.08 | 7.3 |

IDs: `8932480, 1871650, 2620443, 10972106, 7757896`

**6. Legendary Layouts**, tier 6.5-8.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 2791282 | EvilStep | Cox | Medium | 6.73 | 7.4 |
| 7833763 | Mega Buster | Terron | Medium | 6.85 | 7.7 |
| 5904080 | dynamo | yakine | Medium | 6.88 | 7.5 |
| 4785039 | WOOGI Jumper | WOOGI1411 | Medium | 6.99 | 7.3 |
| 6341294 | Toxic Numbers | CubeDasher | Medium | 8 | 7.3 |

IDs: `2791282, 7833763, 5904080, 4785039, 6341294`

**7. Retro Rush**, tier 8.5-11

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 5748587 | Steampunk | Vermillion | Hard | 10.01 | 7.9 |
| 9545213 | Dark Spear | softable | Hard | 10.04 | 7.5 |
| 10177712 | Tricksters Funhouse | LmAnubis | Hard | 10.8 | 7.3 |
| 2169502 | Final Sector | vismuth | Hard | 10.83 | 7.3 |
| 12340285 | Ecstasy | Matterz | Hard | 10.84 | 7.4 |

IDs: `5748587, 9545213, 10177712, 2169502, 12340285`

**8. The Grind**, tier 11-14

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 9295715 | Theory of Duality | LazerBlitz | Hard | 11.26 | 8.1 |
| 13911982 | Purple Heat | Feko9 | Hard | 11.33 | 7.6 |
| 9042808 | Grind District | Evasium622 | Hard | 11.38 | 8.1 |
| 10552370 | The Void | Uprush | Hard | 11.6 | 7.6 |
| 13676607 | EuroChannel | CarnicoGG | Hard | 12.67 | 7.9 |

IDs: `9295715, 13911982, 9042808, 10552370, 13676607`

**9. Old School Pain**, tier 14-18

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 6690054 | Toxicpower | Rlol | Hard | 15.04 | 7.5 |
| 12616848 | Blood Menace | Toxic GD | Hard | 15.11 | 7.4 |
| 249473 | zirokabi | zaRIKU | Insane | 15.13 | 7.4 |
| 13965242 | Toxin Lab III  | Xaro | Insane | 15.96 | 7.6 |
| 7899562 | Colorful OverNight | WOOGI1411 | Insane | 16.87 | 7.9 |

IDs: `6690054, 12616848, 249473, 13965242, 7899562`

**10. The Golden Throne**, tier 18-26

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 11399086 | MadHouse | GREEN | Insane | 18 | 7 |
| 13572922 | Asymmetry | WOOGI1411 | Insane | 18.27 | 7.2 |
| 12660579 | Nightrush  | Jenkins | Insane | 18.33 | 7.7 |
| 12804868 | Demonic Bass | Miniman2098 | Insane | 18.74 | 7 |
| 7676557 | 2 0 | AranyaDeCueva | Extreme | 20.62 | 6.3 |

IDs: `11399086, 13572922, 12660579, 12804868, 7676557`

## New Wave

*The best of 2.2: platformer-era decoration and the most loved recent demons.*

- **ID:** `new-wave`, map goes **up**, 50 levels in 10 chapters
- **Look:** Clean modern look with bright gradients, glow effects, animated shine on cleared nodes and a smooth curved path.

**1. Update Day**, tier 1-1.9

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 112770258 | experiment | mbed | Easy | 1.34 | 8.8 |
| 145748548 | Hyperheist | LightPotatoDev | Easy | 1.35 | 8.7 |
| 136166417 | The Crossing | ItzKiba | Easy | 1.68 | 9.1 |
| 125383562 | Annyeongz | issanagay | Easy | 1.78 | 8.6 |
| 130427166 | FreeStyle | Vitto918 | Easy | 1.85 | 8.6 |

IDs: `112770258, 145748548, 136166417, 125383562, 130427166`

**2. Fresh Start**, tier 1.9-2.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 144067268 | Loud And Clear | Antedrifter | Easy | 1.92 | 8.7 |
| 143308401 | entropie | empsea | Easy | 1.93 | 8.7 |
| 146175876 | MALEVOLENCE | YraX | Easy | 1.99 | 8.7 |
| 153236123 | In Stellar | DangerousROBOT | Medium | 2 | 10 |
| 140783321 | fair heart | gBen | Easy | 2.13 | 8.7 |

IDs: `144067268, 143308401, 146175876, 153236123, 140783321`

**3. Rising Stars**, tier 2.6-3.6

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 128528103 | Teardrop Boss Fight | ALDTne | Easy | 2.76 | 8.7 |
| 129826121 | CHOMPO | Destriv | Easy | 2.92 | 8.7 |
| 148920673 | Roihuaa | Akvaz | Easy | 3 | 8.8 |
| 112775588 | Night Palace | BrainETR | Easy | 3.09 | 8.7 |
| 97076118 | Ghost Ship | ThanatosGMD | Easy | 3.1 | 8.8 |

IDs: `128528103, 129826121, 148920673, 112775588, 97076118`

**4. Daily Picks**, tier 3.6-5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 146171740 | Princess Demon | BreadKing | Easy | 3.71 | 8.6 |
| 124018530 | Turn To Page | Albergraser19 | Medium | 3.86 | 8.7 |
| 149232391 | Completo | Krboy369 | Medium | 4 | 9 |
| 129420973 | Red CoronatioN | stanstanmansan | Easy | 4.29 | 9.1 |
| 127215324 | string theocracy | IIIGamBiTIII | Medium | 4.85 | 8.9 |

IDs: `146171740, 124018530, 149232391, 129420973, 127215324`

**5. Weekly Grind**, tier 5-6.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 122968809 | TWIN TABULATING | GoldSource | Medium | 5.67 | 8.6 |
| 138343101 | world wide web | simonvevo | Medium | 5.91 | 8.6 |
| 129076716 | Forever Single | YukiMasterGD | Medium | 6.01 | 8.6 |
| 99905276 | gringus | wwintop | Medium | 6.1 | 8.6 |
| 151914229 | Flatline | TheDolb1natoR | Medium | 6.34 | 8.9 |

IDs: `122968809, 138343101, 129076716, 99905276, 151914229`

**6. Featured**, tier 6.5-8.5

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 119782804 | ILOVEYOU | LightPotatoDev | Medium | 7.01 | 9.1 |
| 111166788 | ID | ivyteal | Medium | 7.17 | 8.9 |
| 146198284 | Mk2 | dolphe | Medium | 7.21 | 8.9 |
| 143189976 | Fracture | sirdoggy | Hard | 7.93 | 9.1 |
| 130288302 | Eight OEight | ValveSoftware | Medium | 8.07 | 8.9 |

IDs: `119782804, 111166788, 146198284, 143189976, 130288302`

**7. Epic**, tier 8.5-11

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 123911049 | Double Helix | Viot | Hard | 9.08 | 8.8 |
| 150391318 | OUR LAST SONG | iKoty | Hard | 9.89 | 8.9 |
| 113276574 | Forgotten Metropolis | GGLudvigg | Hard | 10.39 | 8.9 |
| 124079794 | Only The Fallen | bluehuman05 | Hard | 10.89 | 8.9 |
| 111804471 | ITS STEAMPUNK | MinigunGD77 | Hard | 10.95 | 8.9 |

IDs: `123911049, 150391318, 113276574, 124079794, 111804471`

**8. Legendary**, tier 11-14

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 110223538 | Companion Cube | Shig | Hard | 12.11 | 9 |
| 130447758 | Voidluto | iIsane | Hard | 12.14 | 8.9 |
| 152149412 | Mystic | Malachyte | Hard | 12.5 | 8.8 |
| 115600926 | glowfishD | LupoDZN | Hard | 12.71 | 8.8 |
| 105835775 | TEBBtBE | cw2003 GB | Hard | 12.71 | 9.1 |

IDs: `110223538, 130447758, 152149412, 115600926, 105835775`

**9. Mythic**, tier 14-18

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 136017316 | vietnam | Kwol | Insane | 15.72 | 9.2 |
| 140667362 | Sunset Scramble | Tornorr | Insane | 15.98 | 9.4 |
| 145366720 | Train of Thought | KiziBro7 | Insane | 16.48 | 9.5 |
| 129941479 | Magnolia Electric Co | sagecore | Insane | 17.12 | 9.4 |
| 131330690 | R E M | 4chairs | Insane | 17.38 | 9.4 |

IDs: `136017316, 140667362, 145366720, 129941479, 131330690`

**10. The New Era**, tier 18-26

| ID | Level | Creator | Demon | Tier | Enjoyment |
|---|---|---|---|---|---|
| 121727506 | Koantaoh | Szilu | Extreme | 22.67 | 9.7 |
| 143153769 | dnc | llertt | Extreme | 23.5 | 9.5 |
| 109890133 | A Berry | shmigels | Extreme | 24 | 9.5 |
| 99932955 | Supreme Demon Mix | TwisterDude161 | Extreme | 25.5 | 10 |
| 123356141 | Hyperliminal | Andromity | Extreme | 25.5 | 9.5 |

IDs: `121727506, 143153769, 109890133, 99932955, 123356141`

