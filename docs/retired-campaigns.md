# Retired campaigns

Removed in v1.10.0 (dev history) to keep fewer, more worked-on campaigns (the roads now: Inferno, Breakpoint, Sanctum, Altitude, Red Tide). Their full definitions (`tools/campaigns/<id>.def.json`), built data (`resources/<id>.json`) and styles (`src/styles/<Style>.cpp`) are in git history: last present at commit 9663b6a. To bring one back: restore those files, register the style in `styleFor` and the particles in `EmberField`, add the JSON to `CAMPAIGN_FILES`, rebuild.

## Tailwind (`tailwind`)

Road to Windy Landscape: **Windy Landscape** by WOOGI1411 (insane, GDDL 15.78). Twenty-eight ship-and-timing demons up the wind scale, from dead calm to a strong breeze. Then WOOGI1411's Windy Landscape.

- Look: style `breeze` (Breeze.cpp: rolling hills, gusts blowing across with curls, ribbon path; particles `leaves` (blown sideways, tumbling)), font `gjFont13.fnt`, background 18, direction `up`, primary 150,235,185, accent 255,235,140, panel 40,120,105, background color 60,150,140.

| Chapter | Levels (name, creator, difficulty, tier, ID) |
|---|---|
| Calm - Force 0 | Skyline Pt II (pocke, easy, 1.15, 114222375); Luminous Sky (TheRealWind, easy, 1.18, 94824580); crying clouds (bli, easy, 1.27, 74217160); The Clouds Give Way (Subwoofer, easy, 2.08, 71645931) |
| Light Air - Force 1 | Windswept Way (scorpsi, easy, 2.09, 107501498); Cloud9er (ewop, easy, 2.25, 90461987); Windborn (Anya21, easy, 2.8, 84057079); THE HILLS HAVE EYES (100foxes, easy, 3.1, 74735688) |
| Light Breeze - Force 2 | MEGAlevel (BurningBanana2, medium, 3.77, 92656633); Energetic Field (Edooox, easy, 3.87, 90157488); Hallow Hills (Alex112300, easy, 4.16, 57695320); ICE AGE COMING (ivyteal, medium, 5.66, 90241484) |
| Gentle Breeze - Force 3 | Stable Skyline (Split72, medium, 5.67, 92405538); Sky Mirage (Zoroa, medium, 6.14, 137369971); Aqueous (WOOGI1411, medium, 6.67, 4831539); Tengu Wind (Shemo, medium, 7.06, 47853491) |
| Moderate Breeze - Force 4 | windglass (glyphicon, hard, 7.82, 107020156); BLU3SCR33N3D (82wyatt, medium, 8.19, 97978158); Electric Landscape (TamaN, medium, 8.85, 10411548); Buoy Base (NateFH, medium, 9.15, 105263180) |
| Fresh Breeze - Force 5 | Dont Let Me Drown (MaxxoRMeN, hard, 10.06, 89713477); Forgotten Metropolis (GGLudvigg, hard, 10.39, 113276574); Soulwind (ViPriN, hard, 11.77, 5206452); Solar Wind (willowrowan, hard, 12.04, 90408422) |
| Strong Breeze - Force 6 | Crystal of Miracle (WOOGI1411, hard, 13.02, 4364121); earth shatter (Devilmine, hard, 13.98, 91680867); Try Together (DianaGWCB, insane, 14.12, 90646526); Droppy (TeamNoX, hard, 14.79, 63422509) |
| Windy Landscape (goal) | Windy Landscape (WOOGI1411, insane, 15.78, 4957691) |

Quests:
- `first-gust` **First Gust** (100 XP): Beat your first demon in this campaign
- `calm` **Calm Before** (150 XP): Clear Calm
- `ten` **Picking Up** (300 XP): Beat 10 demons in this campaign
- `medium-5` **Weathervane** (400 XP): Beat 5 medium demons
- `winds` **Six Winds** (800 XP): Beat Windswept Way, Windborn, Tengu Wind, windglass, Soulwind and Solar Wind
- `halfway` **Halfway Up** (500 XP): Clear Gentle Breeze
- `hard-5` **Headwind** (700 XP): Beat 5 hard demons
- `woogi` **WOOGI's Weather** (700 XP): Beat Aqueous and Crystal of Miracle
- `ready` **Full Sail** (1200 XP): Beat all 28 demons before the goal
- `mirage-coins` **Mirage Coins** (250 XP): Collect 2 coins in Sky Mirage
- `drown-coin` **Message in a Bottle** (400 XP): Collect a coin in Dont Let Me Drown
- `landscape` **Windy Landscape** (2500 XP): Beat Windy Landscape

## Starbound (`starbound`)

Road to Interstellar Entropy: **Interstellar Entropy** by LastPrismAlex (extreme, GDDL 21.76). Forty-eight demons, from liftoff to the edge of the sky, picked to play like Interstellar Entropy. Then the extreme itself.

- Look: style `cosmos` (Cosmos.cpp: ringed planet, moon, shooting stars, orbit marker around the current chapter; particles `stars` (streaming down, twinkling)), font `gjFont08.fnt`, background 17, direction `up`, primary 90,190,255, accent 170,255,220, panel 50,75,160, background color 30,50,120.

| Chapter | Levels (name, creator, difficulty, tier, ID) |
|---|---|
| Liftoff - Stage 1 | PXTTXRN SXXKXR (Viot, easy, 2.04, 81391957); Shristal (ClingingBog, easy, 2.05, 128322818); fair heart (gBen, easy, 2.13, 140783321); NEO Sound (empsea, easy, 2.8, 110769048); Teardrop Boss Fight (ALDTne, easy, 2.76, 128528103); Beyond Everything (AddBadx, easy, 3.04, 93170582) |
| Low Orbit - Stage 2 | Turn To Page (Grar19, medium, 3.86, 124018530); Double W (onvoyo, medium, 4.19, 117023529); S 0veee42 (Vodyanitsa, medium, 4.36, 128150039); string theocracy (IIIGamBiTIII, medium, 4.85, 127215324); Electric Algal Bloom (ivyteal, easy, 5.18, 110535166); Metamorphosis (fawksgdd, medium, 5.34, 110732600) |
| The Moon - Stage 3 | Forever Single (YukiMasterGD, medium, 6.01, 129076716); Nostalgic Journey (TeamThrowback, medium, 6.35, 60878509); Freedom Is A Lie (FadedCat, medium, 6.96, 83265357); ID (ivyteal, medium, 7.17, 111166788); Aquatic Expedition (MINEGOLD3, hard, 7.79, 119098096); JAM FACTORY (Jambriee, medium, 8.01, 75281752) |
| Asteroid Belt - Stage 4 | Double Helix (Viot, hard, 9.08, 123911049); Cosmic War (czodi, hard, 9.2, 109304383); Astrum (ivyteal, medium, 9.43, 82363775); Glittery Gateway (dashiell10, hard, 9.43, 128719659); NongPholic (unne, hard, 10.24, 93320781); Elixir (Lime39, hard, 10.26, 129954367) |
| Gas Giants - Stage 5 | Ocellios (dolphe, hard, 10.96, 92891999); Warhead (goose, hard, 11.33, 22300473); HATE EVERYTHING (Subperfect, hard, 11.85, 90882513); Astral Decay  (ToastLord, hard, 12.02, 90049478); Golden Days (BigBGaming, hard, 12.18, 125561948); Arius (unne, hard, 12.59, 108082068) |
| Ring World - Stage 6 | Break with Silence (tigeo, hard, 13.22, 119036426); The Eschaton (Xender Game, hard, 13.34, 56946102); NUCLEO (iIMiXXdUpIi, hard, 13.97, 105920590); Handshake (Yuuchouze, hard, 14.12, 106883994); Ti dichiaro fumato (AAAAAlex, hard, 14.8, 93077274); MonopgA (stanstanmansan, insane, 15.03, 94896515) |
| Nebula - Stage 7 | Fool Moon Paranoid (unne, insane, 16.08, 87932531); Schming Summit (Aimbotter, insane, 16.31, 124396116); Ultrachromatic (gmdmann, insane, 16.93, 78602801); Luminescence (gradientxd, insane, 16.96, 87381537); MoonblasT (stanstanmansan, insane, 17.18, 115077554); Flowering (xTet, insane, 17.26, 115351997) |
| Supernova - Stage 8 | THORNS and BRAMBLES (YoReid, insane, 18.22, 71920375); Maverick (SoDaZ, insane, 18.82, 94320862); Dawnshard (thexxuser, insane, 19.02, 118184491); Trick Room (rply, insane, 19.27, 91054490); Pictured as Perfect (tenzk, insane, 20.01, 92744725); Night Life (para, insane, 20.03, 58620226) |
| Interstellar (goal) | Interstellar Entropy (LastPrismAlex, extreme, 21.76, 68578147) |

Quests:
- `liftoff` **We Have Liftoff** (100 XP): Beat your first demon in this campaign
- `orbit` **In Orbit** (150 XP): Clear Liftoff
- `ten` **Escape Velocity** (300 XP): Beat 10 demons in this campaign
- `medium-5` **Cruising Altitude** (450 XP): Beat 5 medium demons
- `halfway-4` **Halfway There** (600 XP): Clear the Asteroid Belt
- `space-names` **Star Chart** (700 XP): Beat Cosmic War, Astrum and Astral Decay
- `lunar-2` **Lunar Cycle** (1000 XP): Beat Fool Moon Paranoid and MoonblasT
- `hard-5` **Hard Vacuum** (900 XP): Beat 5 hard demons
- `tier-15` **Star Power** (1000 XP): Beat a demon of GDDL tier 15 or higher
- `insane-3` **Supermassive** (1500 XP): Beat 3 insane demons
- `ready` **Countdown** (2000 XP): Beat all 48 demons before the goal
- `lunar-coins` **Moon Rocks** (300 XP): Collect 2 coins in Freedom Is A Lie
- `stardust` **Stardust** (600 XP): Collect a coin in Flowering
- `interstellar` **Interstellar** (3000 XP): Beat Interstellar Entropy

## Mind Palace (`mind-palace`)

Road to Retention: **Retention** by WOOGI1411 (extreme, GDDL 21.76). Forty-eight demons deep into memory, picked to play like Retention, with WOOGI1411's levels along the way. Then Retention itself.

- Look: style `mind` (Mind.cpp: neurons firing along curved fibers, drifting memory frames; particles `embers` in lavender), font `gjFont06.fnt`, background 10, direction `down`, primary 175,150,255, accent 130,240,210, panel 60,50,120, background color 70,55,140.

| Chapter | Levels (name, creator, difficulty, tier, ID) |
|---|---|
| Impressions - Memory I | Fully Charged (PepeTheGod, easy, 1.9, 128446426); GGEZ (wetols, easy, 1.92, 122299385); 0 exit (MinAY, easy, 1.96, 127602122); NdStyle (eddydo, easy, 1.96, 140710761); Muse Rush (pugmaster706, easy, 2.26, 118369586); Royal Roost Ruins (Glubfuberz, easy, 2.69, 109558636) |
| Daydreams - Memory II | wishlane (Rykoh1, easy, 2.86, 112525002); earth with you (MMANH, medium, 3.18, 126816216); Milky Ways (Alexchi, medium, 3.97, 110395624); LOCH MESS (MIKROKASCIM, medium, 4, 118586506); Octagon Force (ratliffigd, easy, 4.37, 127833662); Redshift (Wiff1220, medium, 4.93, 139223450) |
| Echoes - Memory III | A Memorable Note (Zoroa, medium, 5.03, 69867020); Sculptures (flash, medium, 5.92, 85457952); Ninerik (Gepsoni4, medium, 6.35, 139909378); Lights Out (POLARnt, medium, 6.74, 105231248); Double Fireball (Unstoppable0357, medium, 6.75, 82575128); WOOGI Fantasy (WOOGI1411, medium, 6.84, 3656240) |
| Deja Vu - Memory IV | WOOGI Jumper (WOOGI1411, medium, 6.99, 4785039); thanks for play (unlurshy, medium, 7, 113659663); Monowi River (clohy, medium, 7.04, 112149591); ATOMGRAD (maizey, hard, 7.71, 136250757); Endless (ErrorIGd, medium, 8.84, 122008164); Eunos (IAmRozz, hard, 8.92, 110158754) |
| Fragments - Memory V | PoisonGate (HugoLA, hard, 9.01, 117389317); 163 (Diffuse, medium, 9.21, 77723735); harubi (Subperfect, medium, 9.75, 121251305); Collerb Map (GaeLaser, hard, 9.86, 111882388); ERIC VAN IMPOSSIBLE (PyroGix, hard, 10.69, 121443336); DEPRIVATION (AudieoVisual, hard, 10.97, 139005102) |
| Nostalgia - Memory VI | FLOWER POWER (Kcool101, hard, 11.84, 138268336); Companion Cube (Shig, hard, 12.11, 110223538); Monopole (Tassium, hard, 12.21, 96842422); cosr (llertt, hard, 12.57, 108096074); Neur Absence (cherryteam, hard, 13.64, 96566713); TRIPPY TRIPPY (Wulzy, hard, 13.96, 89956836) |
| Recall - Memory VII | severe head injury (Trifoon, hard, 14.16, 93352808); Xombis Univrse (xGDFUNx, hard, 14.73, 125354390); Melody of Violins (WOOGI1411, insane, 15.72, 8304817); Time Machine (ivyteal, insane, 15.74, 89316218); Peaks and Shrieks (Loltad, insane, 15.75, 113018329); One North (IAmRozz, insane, 15.96, 92111845) |
| The Archive - Memory VIII | Endorphin (WOOGI1411, insane, 16.83, 11992926); Colorful OverNight (WOOGI1411, insane, 16.87, 7899562); Asymmetry (WOOGI1411, insane, 18.27, 13572922); Superlunar (CelestialCat, insane, 18.3, 108633124); Boom Shakalaka (Akunakunn, insane, 19.33, 89865688); Master Duel (Zylenox, insane, 20.5, 57359114) |
| Retention (goal) | Retention (WOOGI1411, extreme, 21.76, 18697406) |

Quests:
- `first-memory` **First Memory** (100 XP): Beat your first demon in this campaign
- `impressions` **Lasting Impression** (150 XP): Clear Impressions
- `ten` **Short-Term Memory** (300 XP): Beat 10 demons in this campaign
- `medium-5` **Daydreamer** (450 XP): Beat 5 medium demons
- `memories` **Memorable** (700 XP): Beat A Memorable Note and Time Machine
- `halfway` **Halfway Down** (600 XP): Clear Deja Vu
- `twenty-five` **Long-Term Memory** (700 XP): Beat 25 demons in this campaign
- `hard-5` **Hard to Forget** (900 XP): Beat 5 hard demons
- `tier-15` **Deep Recall** (1000 XP): Beat a demon of GDDL tier 15 or higher
- `insane-3` **Total Recall** (1500 XP): Beat 3 insane demons
- `woogi` **WOOGI's Archive** (2000 XP): Beat all six WOOGI1411 levels on the way
- `ready` **Photographic** (2000 XP): Beat all 48 demons before the goal
- `pressed-flowers` **Pressed Flowers** (400 XP): Collect 2 coins in FLOWER POWER
- `kept-memory` **Kept Memory** (1000 XP): Collect a coin in Retention
- `retained` **Retained** (3000 XP): Beat Retention

## Overcharge (`overcharge`)

Road to Plasma Pulse Finale: **Plasma Pulse Finale** by xSmokes (extreme, GDDL 31.04). From hard demons to eighteen extremes, picked to play like Plasma Pulse Finale. Then the finale itself.

- Look: style `neon` (Neon.cpp: circuit traces with pulses, LightningField, grid-floor card; particles `embers` in cyan), font `gjFont45.fnt`, background 20, direction `up`, primary 0,225,255, accent 255,90,230, panel 55,30,120, background color 150,60,255.

| Chapter | Levels (name, creator, difficulty, tier, ID) |
|---|---|
| Spark - Circuit 1 | Poinsettia (BloomOcean, hard, 10.19, 127395809); Options (kotabird, hard, 10.25, 109796810); Chronologic (Hypno, hard, 10.94, 130046620); Kidcore (EstebannGD, hard, 11.08, 107774727); METAL TEST (100foxes, hard, 11.11, 79353871); glitter (MonkeyInABowl, hard, 11.96, 113554991) |
| Current - Circuit 2 | Twisted Fantasy (ToastLord, hard, 12.33, 65412304); HYPER MAGIC BEAM (TornadoMan616, hard, 12.81, 113985283); Sweet Summer (TheBlackHell, hard, 12.81, 78407103); Eternelle Vehemence (vrymer, hard, 13.01, 62028241); Bloom (fhewi, hard, 13.42, 94166144); WRAP (SwagMasta001, hard, 13.83, 73695516) |
| Voltage - Circuit 3 | LOUD (enjicore, hard, 14.06, 103252065); Elucidator (Gusearth, hard, 14.77, 94030091); FLORAL STROBE (ivyteal, hard, 14.84, 96182791); Mastermind (Hinds, hard, 14.91, 71220097); Overload (Lyal, insane, 15.38, 92704715); irises (rply, insane, 15.4, 96066286) |
| Amplifier - Circuit 4 | footnotes (spark, insane, 16.07, 80414998); Shallow Dive (gmdblue, insane, 16.1, 68068624); FFFFFF (Vlacc, insane, 16.11, 68983167); Hyper Beam (Darwin, insane, 16.8, 62928150); heal (MineCat9000, insane, 16.82, 126958109); goober zone (Eggsncoffee, insane, 17.18, 94406576) |
| Overload - Circuit 5 | Heavy Gears (SeniorSaturno, insane, 18.29, 129140431); Tangerine (mephhh, insane, 18.44, 94773925); DVP (sprei, insane, 18.72, 78385421); kidsmoke (GmD SamUL, insane, 19.06, 59014439); MOTHMELONS (Valentlne, insane, 19.28, 79428382); Mind Machine (Aimbotter, extreme, 19.87, 78873287) |
| Arc Flash - Circuit 6 | Mystic Bounds (gmdmann, extreme, 20.4, 93549959); FEEL ALIVE (Loc9e, extreme, 20.43, 114231424); Lost Love (TheBlackHell, extreme, 20.76, 85933508); Clarity (Hypno, extreme, 20.81, 112412828); Fun Friday (Zeronium, extreme, 20.86, 127135884); headlock (pocke, extreme, 21.85, 94353238) |
| Storm Cell - Circuit 7 | Esencia (Zafkiel7, extreme, 22.76, 54988894); Karma (ARtu, extreme, 23.12, 63471387); Plasma Pulse III (xSmokes, extreme, 23.64, 20159880); Heavens Door (TMco, extreme, 23.78, 91739197); cytokinesis (cherryteam, extreme, 23.88, 93752979); Blade of Justice (Manix648, extreme, 24.96, 35448603) |
| Meltdown - Circuit 8 | SPEEDRUN (Kaito, extreme, 25.78, 58507437); Worse Trip (Loltad, extreme, 26.16, 78248443); Berserk (TrusTa, extreme, 26.84, 60130895); Ethereal Artifice (zeroya, extreme, 27.49, 58252259); Killbot (BoldStep, extreme, 27.78, 38754426); Chromatic Haze (Cirtrax, extreme, 28.89, 62869408) |
| The Pulse (goal) | Plasma Pulse Finale (xSmokes, extreme, 31.04, 38655495) |

Quests:
- `power-on` **Power On** (150 XP): Beat your first demon in this campaign
- `spark` **First Spark** (300 XP): Clear Spark
- `ten` **Live Wire** (600 XP): Beat 10 demons in this campaign
- `overload` **Overloaded** (800 XP): Clear Voltage
- `insane-10` **High Voltage** (1200 XP): Beat 10 insane demons
- `halfway` **Halfway Charged** (1500 XP): Clear Overload, the fifth level
- `extreme-1` **Arc Flash** (2000 XP): Beat an extreme demon
- `tier-22` **Overcurrent** (2000 XP): Beat a demon of GDDL tier 22 or higher
- `plasma-3` **Prequel** (2000 XP): Beat Plasma Pulse III
- `extreme-10` **Storm Chaser** (3000 XP): Beat 10 extreme demons
- `tier-27` **Meltdown** (3000 XP): Beat a demon of GDDL tier 27 or higher
- `bloom-coins` **Bloom Coins** (400 XP): Collect 2 coins in Bloom
- `pulse-coin` **Pulse Coin** (1500 XP): Collect a coin in Plasma Pulse Finale
- `full-power` **Full Power** (5000 XP): Beat Plasma Pulse Finale

