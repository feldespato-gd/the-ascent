param(
    [string]$Data = "$PSScriptRoot\data\gddl-levels.csv",
    [string]$Out = "$PSScriptRoot\..\docs\campaign-ideas.md",
    [int]$PerChapter = 5
)
# Builds docs/campaign-ideas.md: themed campaign proposals picked from the GDDL dump.
# Each theme = a name regex + chapter names. Chapters are tier bands; per band we take the
# most enjoyed matching levels. Levels already used (released campaigns or earlier ideas) are skipped.
$ErrorActionPreference = 'Stop'

$levels = Import-Csv $Data | ForEach-Object {
    [pscustomobject]@{
        id = [int]$_.id; name = $_.name; creator = $_.creator; difficulty = $_.difficulty
        tier = if ($_.rating) { [double]($_.rating -replace ',', '.') } else { $null }
        enj = if ($_.enjoyment) { [double]($_.enjoyment -replace ',', '.') } else { 0 }
    }
} | Where-Object { $_.tier -and $_.difficulty -ne 'Official' }

# Skip levels in released campaigns.
$used = @{}
Get-ChildItem "$PSScriptRoot\campaigns\*.def.json" | ForEach-Object {
    (Get-Content $_ -Raw | ConvertFrom-Json).chapters | ForEach-Object { $_.levels } | ForEach-Object { $used[[int]$_] = $true }
}

# Ten tier bands: easy demon (tier ~1) to extreme (tier ~25).
$bands = @(@(1, 1.9), @(1.9, 2.6), @(2.6, 3.6), @(3.6, 5), @(5, 6.5), @(6.5, 8.5), @(8.5, 11), @(11, 14), @(14, 18), @(18, 26))

$themes = @(
    @{ id = 'abyssal-depths'; name = 'Abyssal Depths'; dir = 'down'
       pitch = 'A dive from the shoreline to the bottom of the ocean.'
       look = 'Deep teal and black, light rays from the surface fading as you sink, rising bubbles instead of embers, a path that winds down like a sinking anchor chain.'
       regex = '\bocean|\bsea\b|\bseas\b|aqua|\bdeep\b|\btide|coral|\breef|marine|underwater|submarine|atlantis|lagoon|tsunami|whirlpool|kraken|leviathan|\bshark|jellyfish|tidal|nautic|poseidon|mermaid|\bwater|\bdive\b|\bdiving|abyssal|bubble|\bwaves\b|seabed|pearl|\bfish'
       exclude = 'fried|cut deep|forest|tide pod|cake by|deep sleep|heat waves'
       chapters = 'Shoreline', 'Shallows', 'Coral Reef', 'Kelp Forest', 'Open Water', 'Twilight Zone', 'Shipwreck', 'Midnight Zone', 'The Trench', 'The Leviathan' },
    @{ id = 'neon-grid'; name = 'Neon Grid'; dir = 'up'
       pitch = 'Boot up, break through the firewall, reach the core.'
       look = 'Black with magenta and cyan neon, a scrolling synthwave grid floor, scanline flicker, the path drawn as circuit traces with right angles.'
       regex = 'cyber|neon|digital|glitch|\bdata\b|virus|\bcode\b|matrix|synth|retro|pixel|\bbit\b|8 ?bit|\bbyte|binary|circuit|electro|techno|hack|\bsystem|\berror|program|robot|machine|android|mecha|\bcore\b|reboot|firewall|\bgrid|laser|hologra|vapor|arcade|\bram\b|\bcpu|algorithm'
       chapters = 'Boot Sequence', 'Login', 'The Grid', 'Data Stream', 'Firewall', 'Overclock', 'Malware', 'Mainframe', 'Kernel Panic', 'The Core' },
    @{ id = 'frostbite'; name = 'Frostbite'; dir = 'up'
       pitch = 'A winter expedition up a frozen mountain.'
       look = 'Pale blue and white, falling snow, frosted card borders, icicles hanging from the header, the path as footprints in the snow.'
       regex = '\bice\b|\bicy\b|frost|\bsnow|frozen|winter|glacier|\bcold\b|blizzard|\bpolar|arctic|freez|\bchill|avalanche|tundra|\bhail\b|crystal|december|christmas|xmas|yeti|aurora|subzero|sub zero|frigid|permafrost'
       chapters = 'First Snow', 'Pine Woods', 'Frozen Lake', 'Snowdrift', 'Ice Caves', 'Glacier', 'Blizzard', 'Whiteout', 'Frozen Peak', 'Absolute Zero' },
    @{ id = 'overgrowth'; name = 'Overgrowth'; dir = 'up'
       pitch = 'From a single seed to the top of the world tree.'
       look = 'Greens and warm sunlight, drifting leaves and petals, vines growing along the path as you clear chapters, flowers blooming on cleared nodes.'
       regex = 'forest|jungle|flower|bloom|garden|\bleaf|leaves|nature|\btree|\bvine|blossom|petal|sakura|\brose|lotus|\bmoss|\bgrove|meadow|spring|\bseed|sprout|botan|floral|orchid|lily|tulip|\bfern|willow|\bbamboo|canopy|wilderness|daisy|overgrow|verdant|evergreen|ivy'
       chapters = 'The Seed', 'Sprout', 'Meadow', 'Flower Field', 'Bamboo Grove', 'Old Forest', 'Rainforest', 'Canopy', 'Ancient Roots', 'The World Tree' },
    @{ id = 'dreamscape'; name = 'Dreamscape'; dir = 'down'
       pitch = 'Falling asleep, and sinking from sweet dreams into nightmares.'
       look = 'Soft pastel purple at the top fading into dark red and black at the bottom, floating sparkles, a wobbly hand-drawn path, the map slowly getting darker each chapter.'
       regex = 'dream|nightmare|\bsleep|lucid|insomnia|slumber|fantasy|wonder|illusion|surreal|reverie|imagin|hallucin|delirium|\bsheep|lullaby|\bnap\b|\bbed\b|pillow|\bawake|\bwake\b|paranoi|phobia|fever|haunt|\bghost|phantom|shadow|\bcreep|\bfear\b|terror|horror|psycho'
       exclude = 'stereo madness|ghost ship'
       chapters = 'Drowsy', 'Daydream', 'Wonderland', 'Lucid', 'Drifting', 'Restless', 'Uneasy', 'Night Terrors', 'Sleep Paralysis', 'Wake Up' },
    @{ id = 'olympus'; name = 'Olympus'; dir = 'up'
       pitch = 'Myths and legends: earn your place among the gods.'
       look = 'Marble white and gold, Greek columns framing the screen, golden laurel around cleared nodes, the path as a staircase up the mountain.'
       regex = 'zeus|olymp|ragnar|valhalla|\bodin\b|\bthor\b|anubis|pharaoh|athena|poseidon|\btitans?\b|medusa|\bhydra\b|phoenix|\bdragons?\b|griffin|\bmyth|\blegend|\bgod\b|\bgods\b|goddess|\bares\b|hermes|artemis|osiris|\bloki\b|fenrir|yggdrasil|nirvana|oracle|pegasus|minotaur|cerberus|kraken|valkyrie|excalibur|camelot|\bdeity|divine|celestial|pantheon|achilles|hercules|spartan|throne|kingdom|\bking\b|empire|\bcrown|\bknight|castle|\bwizard|sorcer|\bmagic|enchant|\bquest\b|\bhero|\bsword'
       exclude = 'dragonfruit|dragons daze|like a dragon|bass king|flower crown|king of limbs|kingdom of hearts|toad empire|space magic'
       chapters = 'The Mortal Realm', 'Oracle', 'Labyrinth', 'Trials of Heracles', 'The Underworld', 'Titanomachy', 'Valhalla', 'Ragnarok', 'Mount Olympus', 'Throne of the Gods' },
    @{ id = 'chronos'; name = 'Chronos'; dir = 'up'
       pitch = 'A trip through time, from the first second to the end of eternity.'
       look = 'Bronze and amber, a giant clock face behind the map whose hand points at your current chapter, ticking gears in the corners, sand falling instead of embers.'
       regex = '\btime|clock|chrono|eternal|eternity|\bmoment|\bsecond|minute|\bhour|century|millenni|\bera\b|epoch|tempo|\bpast\b|future|yesterday|tomorrow|forever|infinit|\bage\b|ancient|history|timeless|hourglass|\bdecade|memor|nostalg|end of time|time ?lapse'
       exclude = 'hype time|time to shine|forever single|rush hour|machine'
       chapters = 'Tick', 'Tock', 'Yesterday', 'Antiquity', 'Middle Ages', 'Renaissance', 'Industrial Age', 'Present Day', 'Far Future', 'End of Time' },
    @{ id = 'tempest'; name = 'Tempest'; dir = 'up'
       pitch = 'Chasing the storm: from the first raindrop into the eye of the hurricane.'
       look = 'Slate gray and electric yellow, slanted rain, lightning flashes that briefly light up the whole map, a zig-zag lightning-bolt path.'
       regex = 'storm|thunder|lightning|tempest|hurricane|tornado|cyclone|\bvolt|\bstatic\b|\brain\b|rainy|monsoon|typhoon|\bwinds?\b|windswept|\bgale\b|\bshock|electric|plasma|charge|\bzap|tesla|thunderstrike|\bsurge'
       exclude = 'magnolia|electric co'
       chapters = 'Drizzle', 'Overcast', 'Gusts', 'Downpour', 'Thunderclouds', 'Supercell', 'Hailstorm', 'Tornado Alley', 'The Eye', 'Tempest' }
)

# Era campaigns: no name filter, picked by level ID range (older IDs = older levels).
$eras = @(
    @{ id = 'golden-age'; name = 'Golden Age'; dir = 'up'; minId = 1; maxId = 14000000
       pitch = 'The classics. Demons from GD 1.0 to 1.9 that defined the game.'
       look = 'Old-school GD: the classic blue gradient background, the original button sprites, gold borders and a sepia tint, the path as a pixel trail.'
       chapters = 'Version 1.0', 'Early Days', 'The Classics', 'Hall of Fame', 'Old Guard', 'Legendary Layouts', 'Retro Rush', 'The Grind', 'Old School Pain', 'The Golden Throne' },
    @{ id = 'new-wave'; name = 'New Wave'; dir = 'up'; minId = 97000000; maxId = 999999999
       pitch = 'The best of 2.2: platformer-era decoration and the most loved recent demons.'
       look = 'Clean modern look with bright gradients, glow effects, animated shine on cleared nodes and a smooth curved path.'
       chapters = 'Update Day', 'Fresh Start', 'Rising Stars', 'Daily Picks', 'Weekly Grind', 'Featured', 'Epic', 'Legendary', 'Mythic', 'The New Era' }
)

$taken = @{}
$takenNames = @{}
function Norm($s) { ($s -replace '[^a-z0-9]', '').ToLower() }
foreach ($k in $used.Keys) { $taken[$k] = $true }

function Pick-Chapters($pool) {
    $chapters = @()
    for ($b = 0; $b -lt $bands.Count; $b++) {
        $lo, $hi = $bands[$b]
        $inBand = $pool | Where-Object { $_.tier -ge $lo -and $_.tier -lt $hi -and -not $taken[$_.id] -and -not $takenNames[(Norm $_.name)] }
        # Prefer well liked levels; loosen the bar if the band is thin.
        $pick = @($inBand | Where-Object { $_.enj -ge 7 } | Sort-Object enj -Descending | Select-Object -First $PerChapter)
        if ($pick.Count -lt $PerChapter) {
            $more = @($inBand | Where-Object { $_.enj -ge 6 -and $_.id -notin $pick.id } | Sort-Object enj -Descending | Select-Object -First ($PerChapter - $pick.Count))
            $pick += $more
        }
        foreach ($p in $pick) { $taken[$p.id] = $true; $takenNames[(Norm $p.name)] = $true }
        $chapters += , @($pick | Sort-Object tier)
    }
    return $chapters
}

function Write-Campaign($sb, $t, $chapters) {
    $count = ($chapters | ForEach-Object { $_.Count } | Measure-Object -Sum).Sum
    [void]$sb.AppendLine("## $($t.name)")
    [void]$sb.AppendLine()
    [void]$sb.AppendLine("*$($t.pitch)*")
    [void]$sb.AppendLine()
    [void]$sb.AppendLine("- **ID:** ``$($t.id)``, map goes **$($t.dir)**, $count levels in $($chapters.Count) chapters")
    [void]$sb.AppendLine("- **Look:** $($t.look)")
    [void]$sb.AppendLine()
    for ($i = 0; $i -lt $chapters.Count; $i++) {
        $ch = $chapters[$i]
        $lo, $hi = $bands[$i]
        $title = "$($i + 1). $($t.chapters[$i])"
        if ($ch.Count -lt $PerChapter) { $title += "  (only $($ch.Count) found, fill by hand)" }
        [void]$sb.AppendLine("**$title**, tier $lo-$hi")
        [void]$sb.AppendLine()
        if ($ch.Count -eq 0) { [void]$sb.AppendLine("_No matching levels._"); [void]$sb.AppendLine(); continue }
        [void]$sb.AppendLine("| ID | Level | Creator | Demon | Tier | Enjoyment |")
        [void]$sb.AppendLine("|---|---|---|---|---|---|")
        foreach ($l in $ch) {
            $name = $l.name -replace '\|', '/'
            [void]$sb.AppendLine("| $($l.id) | $name | $($l.creator) | $($l.difficulty) | $([math]::Round($l.tier, 2).ToString([cultureinfo]::InvariantCulture)) | $([math]::Round($l.enj, 1).ToString([cultureinfo]::InvariantCulture)) |")
        }
        [void]$sb.AppendLine()
        [void]$sb.AppendLine("IDs: ``$(($ch.id) -join ', ')``")
        [void]$sb.AppendLine()
    }
}

$sb = New-Object Text.StringBuilder
[void]$sb.AppendLine("# Campaign ideas")
[void]$sb.AppendLine()
[void]$sb.AppendLine("Proposals for future campaigns, picked from the GD Demon Ladder (GDDL) dump in ``tools/data/gddl-levels.csv`` ($($levels.Count) rated demons).")
[void]$sb.AppendLine("Generated by ``tools/suggest-campaigns.ps1``: each theme is a level-name filter, split into 10 tier bands (tier ~1 easy demon up to ~25 extreme); per band it takes the $PerChapter most enjoyed matches. No level appears twice, and levels already in Nine Circles or Starbound are skipped.")
[void]$sb.AppendLine()
[void]$sb.AppendLine("These are starting points, not final lists. Names can match the theme by accident, so swap anything that doesn't fit. To make one real: copy the IDs into ``tools/campaigns/<id>.def.json`` and run ``tools/build-campaign.ps1``, which checks every level on the GD servers.")
[void]$sb.AppendLine()
[void]$sb.AppendLine("Contents: " + ((@($themes) + @($eras) | ForEach-Object { "[$($_.name)](#$($_.name.ToLower() -replace ' ', '-'))" }) -join ' / '))
[void]$sb.AppendLine()

foreach ($t in $themes) {
    $pool = $levels | Where-Object { $_.name -match $t.regex -and (-not $t.exclude -or $_.name -notmatch $t.exclude) }
    Write-Campaign $sb $t (Pick-Chapters $pool)
}
foreach ($t in $eras) {
    $pool = $levels | Where-Object { $_.id -ge $t.minId -and $_.id -le $t.maxId }
    Write-Campaign $sb $t (Pick-Chapters $pool)
}

New-Item -ItemType Directory -Force (Split-Path $Out) | Out-Null
[IO.File]::WriteAllText($Out, $sb.ToString(), (New-Object Text.UTF8Encoding $false))
"wrote $Out"
