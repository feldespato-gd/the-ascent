param(
    [switch]$Online,            # also ask the GD servers and GDDL whether levels changed (~3 min)
    [switch]$Rebuild,           # rebuild every resources/<id>.json from its definition first
    [double]$TierDrift = 0.75   # with -Online: report levels whose GDDL tier moved at least this much
)
# Health check for every campaign. Run it after editing definitions, before a release, or now
# and then to catch levels that changed upstream.
#
#   .\tools\check-campaigns.ps1             offline checks only (fast)
#   .\tools\check-campaigns.ps1 -Online     plus live GD server and GDDL lookups
#   .\tools\check-campaigns.ps1 -Rebuild    rebuild all resources, then check
#
# Offline: every definition is built and listed in CAMPAIGN_FILES, resources match their
# definitions, no level appears twice, layout limits (6 levels per chapter, 12 chapters),
# finale placement, quest IDs unique and still present since the last commit (claims are saved
# by ID), every quest reachable, and the tier curve climbs chapter by chapter.
# Online: every level still exists and is a rated demon, its demon difficulty hasn't changed,
# and its GDDL tier hasn't drifted. Exits with 1 if anything is wrong.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$errors = [System.Collections.Generic.List[string]]::new()
$warnings = [System.Collections.Generic.List[string]]::new()
function Fail([string]$msg) { $errors.Add($msg) }
function Warn([string]$msg) { $warnings.Add($msg) }

$defs = Get-ChildItem "$PSScriptRoot\campaigns\*.def.json" | ForEach-Object { Get-Content $_ -Raw | ConvertFrom-Json }

if ($Rebuild) {
    foreach ($d in $defs) {
        "Rebuilding $($d.id)..."
        & "$PSScriptRoot\build-campaign.ps1" -Definition "$PSScriptRoot\campaigns\$($d.id).def.json" | Select-Object -First 1
    }
}

# ---- Registration: every definition is built and loaded by the mod, in goal order.
$cpp = Get-Content "$root\src\Campaign.cpp" -Raw
$listed = [regex]::Matches(($cpp -split 'CAMPAIGN_FILES')[1].Split(';')[0], '"([^"]+)\.json"') | ForEach-Object { $_.Groups[1].Value }
foreach ($d in $defs) {
    if (-not (Test-Path "$root\resources\$($d.id).json")) { Fail "$($d.id): not built (run build-campaign.ps1)" }
    if ($d.id -notin $listed) { Fail "$($d.id): missing from CAMPAIGN_FILES in src/Campaign.cpp" }
}
foreach ($id in $listed) { if (-not (Test-Path "$root\resources\$id.json")) { Fail "CAMPAIGN_FILES lists $id.json, which doesn't exist" } }

$campaigns = foreach ($id in $listed) {
    $file = "$root\resources\$id.json"
    if (Test-Path $file) { Get-Content $file -Raw | ConvertFrom-Json }
}

# ---- Per campaign
$seen = @{}
$prevGoal = 0
foreach ($c in $campaigns) {
    $id = $c.id
    $levels = @($c.chapters | ForEach-Object { $_.levels })
    $ids = @($levels | ForEach-Object { [int]$_.id })

    # Resource up to date with its definition?
    $def = $defs | Where-Object id -eq $id
    if ($def) {
        $defIds = @($def.chapters | ForEach-Object { $_.levels } | ForEach-Object { [int]$_ })
        if (($defIds -join ',') -ne ($ids -join ',')) { Fail "${id}: resources/$id.json is out of date with its definition (rebuild it)" }
        $defQuests = @($def.quests | ForEach-Object id) -join ','
        if ($defQuests -ne (@($c.quests | ForEach-Object id) -join ',')) { Fail "${id}: quests differ from the definition (rebuild it)" }
        if ((@($def.mastery) -join ',') -ne (@($c.mastery) -join ',')) { Fail "${id}: mastery names differ from the definition (rebuild it)" }
    }

    # Mastery tier names: all seven or none (generic names), short enough for the card and map chip.
    if ($c.mastery) {
        if (@($c.mastery).Count -ne 7) { Fail "${id}: mastery has $(@($c.mastery).Count) names (needs 7, or none)" }
        foreach ($n in $c.mastery) { if ($n.Length -gt 10) { Warn "${id}: mastery name '$n' is over 10 letters (may shrink a lot on the card)" } }
    }
    elseif (-not $c.pages) { Warn "${id}: no themed mastery names (uses the generic ones)" }

    # No level in two campaigns. The Long Climb (paged) may reuse levels from the others, but not
    # repeat one of its own.
    $paged = [bool]$c.pages
    if ($paged) {
        $dup = $ids | Group-Object | Where-Object Count -gt 1
        foreach ($d in $dup) { Fail "${id}: level $($d.Name) is in it twice" }
    }
    else {
        foreach ($l in $levels) {
            if ($seen.ContainsKey([int]$l.id)) { Fail "$($l.name) ($($l.id)) is in both $($seen[[int]$l.id]) and $id" }
            else { $seen[[int]$l.id] = $id }
        }
    }

    # Layout limits and finale.
    # Paged: up to 8 chapters a page (two rows), pool chapters (with a goal) any size.
    if ($paged) {
        foreach ($g in ($c.chapters | Group-Object page)) {
            if ($g.Count -gt 8) { Fail "${id}: page $($g.Name) has $($g.Count) chapters (max 8, map layout)" }
            if ([int]$g.Name -ge $c.pages.Count) { Fail "${id}: chapters on page $($g.Name), which doesn't exist" }
        }
    }
    elseif ($c.chapters.Count -gt 12) { Fail "${id}: $($c.chapters.Count) chapters (max 12, map layout)" }
    for ($i = 0; $i -lt $c.chapters.Count; $i++) {
        $ch = $c.chapters[$i]
        if ($ch.levels.Count -eq 0) { Fail "${id}: chapter '$($ch.name)' is empty" }
        if ($ch.goal) {
            if ($ch.goal -gt $ch.levels.Count) { Fail "${id}: chapter '$($ch.name)' has a goal of $($ch.goal) but only $($ch.levels.Count) levels" }
        }
        elseif ($ch.levels.Count -gt 6) { Fail "${id}: chapter '$($ch.name)' has $($ch.levels.Count) levels (max 6, chapter screen; or give it a goal)" }
        if ($ch.finale -and $i -ne $c.chapters.Count - 1) { Fail "${id}: finale chapter '$($ch.name)' isn't last" }
    }

    # Tier curve: each chapter's average should be above the previous one's.
    $prevAvg = 0
    foreach ($ch in $c.chapters) {
        $avg = ($ch.levels | Measure-Object tier -Average).Average
        if ($avg -lt $prevAvg) { Warn ("{0}: '{1}' averages tier {2:N1}, easier than the chapter before ({3:N1})" -f $id, $ch.name, $avg, $prevAvg) }
        $prevAvg = $avg
    }

    # Menu order = goal tier (The Long Climb sits apart, last).
    $goal = $c.chapters[-1].levels[-1]
    if (-not $paged -and $goal.tier -lt $prevGoal) { Warn ("{0}: goal {1} (tier {2:N1}) is easier than the campaign before it in CAMPAIGN_FILES" -f $id, $goal.name, $goal.tier) }
    $prevGoal = $goal.tier

    # Quests: unique IDs, all reachable.
    $questIds = @($c.quests | ForEach-Object id)
    $dupQ = $questIds | Group-Object | Where-Object Count -gt 1
    if ($dupQ) { Fail "${id}: duplicate quest IDs: $($dupQ.Name -join ', ')" }
    foreach ($q in $c.quests) {
        $ok = switch ($q.type) {
            'beat_count' { $q.count -le $levels.Count }
            'beat_difficulty' { @($levels | Where-Object difficulty -eq $q.difficulty).Count -ge $q.count }
            'clear_chapter' { $q.chapter -ge 1 -and $q.chapter -le $c.chapters.Count }
            'beat_levels' { @($q.ids | Where-Object { [int]$_ -notin $ids }).Count -eq 0 }
            'beat_tier' { @($levels | Where-Object { $_.tier -ge $q.tier }).Count -ge $q.count }
            'clear_campaign' { $true }
            'collect_coins' {
                $coins = 0
                foreach ($qid in $q.ids) { $coins += [int](@($levels | Where-Object { $_.id -eq [int]$qid })[0].coins) }
                @($q.ids | Where-Object { [int]$_ -notin $ids }).Count -eq 0 -and $q.count -le $coins
            }
            default { $false }
        }
        if (-not $ok) { Fail "${id}: quest '$($q.id)' ($($q.type)) can't be completed" }
    }

    # Quest IDs are saved when claimed: removing or renaming one loses that claim.
    $ErrorActionPreference = 'Continue'   # a campaign new since the last commit makes git complain
    $old = git -C $root show "HEAD:resources/$id.json" 2>$null
    $ErrorActionPreference = 'Stop'
    if ($LASTEXITCODE -eq 0 -and $old) {
        $oldIds = @(($old -join "`n" | ConvertFrom-Json).quests | ForEach-Object id)
        foreach ($q in $oldIds) { if ($q -notin $questIds) { Warn "${id}: quest '$q' was removed or renamed since the last commit (players lose that claim)" } }
    }
}

# ---- Online: GD servers (exists, rated demon, difficulty) and GDDL (tier drift).
if ($Online) {
    $all = @($campaigns | ForEach-Object { $_.chapters } | ForEach-Object { $_.levels })
    $demonNames = @{ '3' = 'easy'; '4' = 'medium'; '0' = 'hard'; '5' = 'insane'; '6' = 'extreme' }
    $gd = @{}
    "Asking the GD servers about $($all.Count) levels..."
    for ($i = 0; $i -lt $all.Count; $i += 10) {
        $batch = @($all[$i..([Math]::Min($i + 9, $all.Count - 1))] | ForEach-Object { $_.id })
        $body = "secret=Wmfd2893gb7&type=10&str=$($batch -join ',')"
        $txt = (Invoke-WebRequest -Uri 'https://www.boomlings.com/database/getGJLevels21.php' -Method Post -Body $body -UserAgent '' -ContentType 'application/x-www-form-urlencoded' -UseBasicParsing -TimeoutSec 30).Content
        if ($txt -ne '-1') {
            foreach ($lv in $txt.Split('#')[0].Split('|')) {
                $parts = $lv.Split(':'); $h = @{}
                for ($k = 0; $k + 1 -lt $parts.Length; $k += 2) { $h[$parts[$k]] = $parts[$k + 1] }
                if ($h['1']) { $gd[[int]$h['1']] = @{ stars = [int]$h['18']; demon = if ($h['17'] -eq '1') { $demonNames[$h['43']] } } }
            }
        }
        Start-Sleep -Milliseconds 700
    }
    "Asking GDDL for current tiers..."
    foreach ($l in $all) {
        $g = $gd[[int]$l.id]
        if (-not $g) { Fail "$($l.name) ($($l.id)): not found on the GD servers (deleted or unlisted?)"; continue }
        if ($g.stars -ne 10 -or -not $g.demon) { Fail "$($l.name) ($($l.id)): no longer a rated demon" }
        elseif ($g.demon -ne $l.difficulty) { Warn "$($l.name) ($($l.id)): now $($g.demon) demon (was $($l.difficulty)); rebuild to update" }

        $tier = $null
        for ($try = 0; $try -lt 4 -and $null -eq $tier; $try++) {
            try { $r = Invoke-RestMethod -Uri "https://gdladder.com/api/levels/$($l.id)" -TimeoutSec 30; $tier = if ($r.Rating) { [double]$r.Rating } else { -1 } }
            catch { Start-Sleep -Seconds (2 * ($try + 1)) }
        }
        if ($null -eq $tier) { Warn "$($l.name) ($($l.id)): GDDL didn't answer" }
        elseif ($tier -lt 0) { Fail "$($l.name) ($($l.id)): no GDDL tier any more" }
        elseif ([Math]::Abs($tier - $l.tier) -ge $TierDrift) { Warn ("{0} ({1}): GDDL tier {2:N1} -> {3:N1}; rebuild, and check it still fits its chapter" -f $l.name, $l.id, $l.tier, $tier) }
        Start-Sleep -Milliseconds 250
    }
}

# ---- Report
""
"{0} campaigns, {1} levels" -f @($campaigns).Count, $seen.Count
foreach ($w in $warnings) { Write-Host "warning: $w" -ForegroundColor Yellow }
foreach ($e in $errors) { Write-Host "error:   $e" -ForegroundColor Red }
if ($errors.Count -eq 0 -and $warnings.Count -eq 0) { Write-Host "All good." -ForegroundColor Green }
if ($errors.Count -gt 0) { exit 1 }
exit 0 # (a git lookup for a campaign new since the last commit leaves exit code 128 behind)
