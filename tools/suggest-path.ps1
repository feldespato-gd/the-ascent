# Suggests a roadmap of demons leading to a target level (usually an extreme), picked for the
# same feel: GDDL tag profile (Timings, Flow, Wave, ...) close to the target's, good enjoyment,
# similar length, same creator as a bonus.
#
#   .\tools\suggest-path.ps1 -Target 61079355
#
# Reads tools/data/gddl-levels.csv (refresh with dump-gddl.ps1), queries gdladder.com for the
# candidates' tags and details (cached in tools/data/gddl-cache), and writes
# tools/data/path-<target>.csv with every scored candidate. Prints the best ones per tier.
param(
    [Parameter(Mandatory)] [int]$Target,
    [double]$MinTier = 1,
    [double]$MaxTier = 0,          # default: target tier - 1
    [int]$PerTier = 14,            # candidates looked up per whole tier
    [double]$MinEnjoyment = 7,
    [int]$Show = 8,                # printed per tier
    [switch]$IncludeExtremes,       # allow extremes below the target (harder campaigns)
    [string]$NameMatch = ""         # regex: matching names join the pool and get a bonus (themed paths)
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$csvPath = Join-Path $root 'tools/data/gddl-levels.csv'
$cacheDir = Join-Path $root 'tools/data/gddl-cache'
New-Item -ItemType Directory -Force $cacheDir | Out-Null

function Get-Gddl([string]$path) {
    $file = Join-Path $cacheDir (($path -replace '[^0-9a-z]', '_') + '.json')
    if (Test-Path $file) { return Get-Content $file -Raw | ConvertFrom-Json }
    for ($try = 0; $try -lt 3; $try++) {
        try {
            $res = Invoke-WebRequest -UseBasicParsing -UserAgent '' "https://gdladder.com/api/$path"
            Set-Content -Path $file -Value $res.Content -Encoding utf8
            return $res.Content | ConvertFrom-Json
        } catch { Start-Sleep -Milliseconds 800 }
    }
    return $null
}

function Get-TagVector($tags) {
    $v = @{}
    $sum = 0.0
    foreach ($t in $tags) { $sum += [double]$t.ReactCount }
    if ($sum -le 0) { return $v }
    foreach ($t in $tags) { $v[[int]$t.TagID] = [double]$t.ReactCount / $sum }
    return $v
}

function Get-Cosine($a, $b) {
    $dot = 0.0; $na = 0.0; $nb = 0.0
    foreach ($k in $a.Keys) { $na += $a[$k] * $a[$k]; if ($b.ContainsKey($k)) { $dot += $a[$k] * $b[$k] } }
    foreach ($k in $b.Keys) { $nb += $b[$k] * $b[$k] }
    if ($na -le 0 -or $nb -le 0) { return 0.0 }
    return $dot / [math]::Sqrt($na * $nb)
}

function To-Num([string]$s) { return [double]::Parse(($s -replace ',', '.'), [Globalization.CultureInfo]::InvariantCulture) }

$targetInfo = Get-Gddl "levels/$Target"
$targetTags = Get-TagVector (Get-Gddl "levels/$Target/tags")
$targetTier = [double]$targetInfo.Rating
$targetCreator = $targetInfo.Meta.Publisher.name
$targetSeconds = [double]$targetInfo.Meta.seconds
if ($MaxTier -le 0) { $MaxTier = $targetTier - 1 }
Write-Host ("Target: {0} by {1}, tier {2:N1}, {3}s" -f $targetInfo.Meta.Name, $targetCreator, $targetTier, $targetSeconds)

$rows = Import-Csv $csvPath | Where-Object {
    ($_.difficulty -in @('Easy', 'Medium', 'Hard', 'Insane') -or ($IncludeExtremes -and $_.difficulty -eq 'Extreme')) -and $_.rating -and $_.enjoyment
} | ForEach-Object {
    [pscustomobject]@{ id = [int]$_.id; name = $_.name; creator = $_.creator; difficulty = $_.difficulty
                       tier = To-Num $_.rating; enjoyment = To-Num $_.enjoyment }
} | Where-Object { $_.tier -ge $MinTier -and $_.tier -le $MaxTier -and $_.enjoyment -ge $MinEnjoyment }

# Per whole tier: the most enjoyed candidates, plus every level by the target's creator.
$pool = @()
foreach ($g in ($rows | Group-Object { [math]::Floor($_.tier) })) {
    $pool += $g.Group | Sort-Object enjoyment -Descending | Select-Object -First $PerTier
}
$pool += $rows | Where-Object { $_.creator -eq $targetCreator }
if ($NameMatch) { $pool += $rows | Where-Object { $_.name -match $NameMatch } }
$pool = $pool | Sort-Object id -Unique
Write-Host "Looking up $($pool.Count) candidates..."

$out = foreach ($lv in $pool) {
    $info = Get-Gddl "levels/$($lv.id)"
    $tags = Get-Gddl "levels/$($lv.id)/tags"
    if (-not $info) { continue }
    $sim = Get-Cosine $targetTags (Get-TagVector $tags)
    $seconds = [double]$info.Meta.seconds
    $count = [int]$info.RatingCount
    $score = $sim * 100 + $lv.enjoyment * 4
    if ($lv.creator -eq $targetCreator) { $score += 15 }
    if ($NameMatch -and $lv.name -match $NameMatch) { $score += 12 }
    if ($seconds -gt 0 -and $seconds -le $targetSeconds * 1.6) { $score += 5 }
    if ($count -lt 40) { $score -= 25 }
    [pscustomobject]@{
        id = $lv.id; name = $lv.name; creator = $lv.creator; difficulty = $lv.difficulty
        tier = [math]::Round($lv.tier, 2); enjoyment = [math]::Round($lv.enjoyment, 2)
        similarity = [math]::Round($sim, 3); seconds = $seconds; ratings = $count; score = [math]::Round($score, 1)
    }
}

$outPath = Join-Path $root "tools/data/path-$Target.csv"
$out | Sort-Object tier | Export-Csv $outPath -NoTypeInformation -Encoding utf8
Write-Host "Wrote $outPath"

foreach ($g in ($out | Group-Object { [math]::Floor($_.tier) } | Sort-Object { [int]$_.Name })) {
    Write-Host "`n== Tier $($g.Name)"
    $g.Group | Sort-Object score -Descending | Select-Object -First $Show |
        Format-Table id, name, creator, difficulty, tier, enjoyment, similarity, seconds, ratings, score -AutoSize | Out-String | Write-Host
}
