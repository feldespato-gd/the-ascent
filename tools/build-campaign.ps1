param(
    [Parameter(Mandatory)][string]$Definition,   # tools/campaigns/<id>.def.json
    [string]$OutDir = "$PSScriptRoot\..\resources"
)
# Builds resources/<id>.json from a definition that only lists level IDs per chapter.
# Name, creator and demon difficulty come from the GD servers; the tier from GDDL.
# Fails loudly if a level is missing or isn't a rated demon.
$ErrorActionPreference = 'Stop'
$def = Get-Content $Definition -Raw | ConvertFrom-Json

$demonNames = @{ '3' = 'easy'; '4' = 'medium'; '0' = 'hard'; '5' = 'insane'; '6' = 'extreme' }

function Parse-Kv([string]$s) {
    $parts = $s.Split(':'); $h = @{}
    for ($i = 0; $i + 1 -lt $parts.Length; $i += 2) { $h[$parts[$i]] = $parts[$i + 1] }
    return $h
}

# GD servers: type 10 (map pack style) returns the levels for a comma-separated ID list, 10 at a time.
$allIds = @($def.chapters | ForEach-Object { $_.levels } | ForEach-Object { [int]$_ })
$dupes = $allIds | Group-Object | Where-Object Count -gt 1
if ($dupes) { throw "Duplicate level IDs: $($dupes.Name -join ', ')" }
$gd = @{}
for ($i = 0; $i -lt $allIds.Count; $i += 10) {
    $batch = $allIds[$i..([Math]::Min($i + 9, $allIds.Count - 1))]
    $body = "secret=Wmfd2893gb7&type=10&str=$($batch -join ',')"
    $txt = (Invoke-WebRequest -Uri 'https://www.boomlings.com/database/getGJLevels21.php' -Method Post -Body $body -UserAgent '' -ContentType 'application/x-www-form-urlencoded' -UseBasicParsing -TimeoutSec 30).Content
    if ($txt -eq '-1') { throw "GD server returned -1 for batch $($batch -join ',')" }
    $sections = $txt.Split('#')
    $players = @{}
    foreach ($pl in $sections[1].Split('|')) { $x = $pl.Split(':'); if ($x.Length -ge 2) { $players[$x[0]] = $x[1] } }
    foreach ($lv in $sections[0].Split('|')) {
        $h = Parse-Kv $lv
        if (-not $h['1']) { continue }
        $gd[[int]$h['1']] = @{
            name = $h['2']; creator = $players[$h['6']]; stars = [int]$h['18']
            coins = if ($h['38'] -eq '1') { [int]$h['37'] } else { 0 }  # verified (silver) coins only
            platformer = $h['15'] -eq '5'
            demon = if ([int]$h['17'] -eq 1 -or $h['17'] -eq '1') { $demonNames[$h['43']] } else { $null }
        }
    }
    Start-Sleep -Milliseconds 700
}

function Get-Tier([int]$id) {
    # Reuse suggest-path.ps1's cache when it has the level.
    $file = Join-Path $PSScriptRoot "data/gddl-cache/levels_$id.json"
    if (Test-Path $file) {
        $g = Get-Content $file -Raw | ConvertFrom-Json
        if ($g.Rating) { return [math]::Round([double]$g.Rating, 2) }
    }
    for ($try = 0; $try -lt 5; $try++) {
        try {
            $g = Invoke-RestMethod -Uri "https://gdladder.com/api/levels/$id" -TimeoutSec 30
            if ($g.Rating) { return [math]::Round([double]$g.Rating, 2) }
            return $null
        } catch { Start-Sleep -Seconds (2 * ($try + 1)) }
    }
    return $null
}

# GDDL tag votes (Timings, Flow, Wave...) per level, cached like suggest-path.ps1. A chapter "trains"
# its top three tags (votes normalized per level, summed over the chapter). "Overall" and "Learny" (on nearly every level) say nothing.
$tagNames = @{}
foreach ($t in (Invoke-RestMethod -Uri 'https://gdladder.com/api/tags' -TimeoutSec 30)) { $tagNames[[int]$t.ID] = $t.Name }
$cacheDir = Join-Path $PSScriptRoot 'data/gddl-cache'
New-Item -ItemType Directory -Force $cacheDir | Out-Null
function Get-Tags([int]$id) {
    $file = Join-Path $cacheDir "levels_${id}_tags.json"
    if (Test-Path $file) { return Get-Content $file -Raw | ConvertFrom-Json }
    for ($try = 0; $try -lt 3; $try++) {
        try {
            $res = Invoke-WebRequest -UseBasicParsing -UserAgent '' "https://gdladder.com/api/levels/$id/tags" -TimeoutSec 30
            Set-Content -Path $file -Value $res.Content -Encoding utf8
            return $res.Content | ConvertFrom-Json
        } catch { Start-Sleep -Seconds 1 }
    }
    return @()
}

$chapters = @()
$problems = @()
foreach ($c in $def.chapters) {
    $levels = @()
    $votes = @{}
    foreach ($k in $tagNames.Keys) { $votes[$k] = 0.0 }
    foreach ($id in $c.levels) {
        $id = [int]$id
        $g = $gd[$id]
        if (-not $g) { $problems += "$id not found on the GD servers"; continue }
        if ($g.stars -ne 10 -or -not $g.demon) { $problems += "$id ($($g.name)) is not a rated demon"; continue }
        if ($g.platformer) { $problems += "$id ($($g.name)) is a platformer"; continue }
        $tier = Get-Tier $id
        if ($null -eq $tier) { $problems += "$id ($($g.name)) has no GDDL tier"; $tier = 0 }
        $lvEntry = [ordered]@{ id = $id; name = $g.name; creator = $g.creator; difficulty = $g.demon; tier = $tier }
        if ($g.coins -gt 0) { $lvEntry.coins = $g.coins }
        $levels += $lvEntry
        if ($c.goal) { Start-Sleep -Milliseconds 20; continue } # pool chapters show their goal, not what they train
        $tags = @(Get-Tags $id | ForEach-Object { $_ })
        $sum = 0.0; foreach ($t in $tags) { if ($t.ReactCount) { $sum += [double]$t.ReactCount } }
        if ($sum -gt 0) { foreach ($t in $tags) { $votes[[int]$t.TagID] += [double]$t.ReactCount / $sum } }
        Start-Sleep -Milliseconds 200
    }
    $entry = [ordered]@{ name = $c.name; subtitle = $c.subtitle; description = $c.description; levels = $levels }
    if ($c.finale) { $entry.finale = $true }
    if ($null -ne $c.page) { $entry.page = [int]$c.page }
    if ($c.goal) { $entry.goal = [int]$c.goal }
    $entry.trains = @($votes.GetEnumerator() | Where-Object { $tagNames[$_.Key] -notin @('Overall', 'Learny') -and $_.Value -gt 0 } |
        Sort-Object Value -Descending | Select-Object -First 3 | ForEach-Object { $tagNames[$_.Key] })
    $chapters += $entry
}
if ($problems) { $problems | ForEach-Object { Write-Warning $_ }; throw "Fix the definition and run again." }

$campaign = [ordered]@{
    id = $def.id; name = $def.name; subtitle = $def.subtitle; description = $def.description
    theme = $def.theme; medals = $def.medals; mastery = $def.mastery; chapters = $chapters; quests = $def.quests
}
if ($def.pages) { $campaign.pages = $def.pages }
$out = Join-Path $OutDir "$($def.id).json"
[IO.File]::WriteAllText($out, ($campaign | ConvertTo-Json -Depth 10), (New-Object Text.UTF8Encoding $false))
"wrote $out"

# Summary table to eyeball the difficulty curve.
$n = 0
foreach ($c in $chapters) {
    $n++
    foreach ($l in $c.levels) { "{0,2} {1,-14} {2,-24} {3,-16} {4,-8} {5,6}" -f $n, $c.name, $l.name, $l.creator, $l.difficulty, $l.tier }
    "   trains: $($c.trains -join ', ')"
}
