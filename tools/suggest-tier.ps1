param(
    [Parameter(Mandatory)][int[]]$Tier,     # GDDL tier(s): a level is tier t when its rating rounds to t
    [int]$Count = 20,                       # levels to keep per tier
    [double]$MinEnjoyment = 7.5,
    [int]$MinRatings = 30,
    [int[]]$Exclude = @(),                  # level IDs to skip (already picked)
    [string]$Csv                            # optional: write the picks here
)
# Pool helper for tier chapters (The Long Climb): the most enjoyed demons of a GDDL tier, from
# tools/data/gddl-levels.csv (refresh with dump-gddl.ps1). Checks each candidate on GDDL (cached
# in tools/data/gddl-cache like suggest-path.ps1): enough ratings, a real length (0 seconds may be
# a platformer). Prints the picks per tier; the CSV uses decimal commas.
$ErrorActionPreference = 'Stop'
$cacheDir = Join-Path $PSScriptRoot 'data/gddl-cache'
New-Item -ItemType Directory -Force $cacheDir | Out-Null

function Get-Detail([int]$id) {
    $file = Join-Path $cacheDir "levels_$id.json"
    if (Test-Path $file) { return Get-Content $file -Raw | ConvertFrom-Json }
    for ($try = 0; $try -lt 4; $try++) {
        try {
            $res = Invoke-WebRequest -UseBasicParsing -UserAgent '' "https://gdladder.com/api/levels/$id" -TimeoutSec 30
            Set-Content -Path $file -Value $res.Content -Encoding utf8
            Start-Sleep -Milliseconds 150
            return $res.Content | ConvertFrom-Json
        } catch { Start-Sleep -Seconds (2 * ($try + 1)) }
    }
    return $null
}

$num = { param($s) [double]("$s" -replace ',', '.') }
$all = Import-Csv (Join-Path $PSScriptRoot 'data/gddl-levels.csv') | Where-Object { $_.difficulty -ne 'Official' } | ForEach-Object {
    [pscustomobject]@{ id = [int]$_.id; name = $_.name; creator = $_.creator; difficulty = $_.difficulty
        tier = (& $num $_.rating); enjoyment = (& $num $_.enjoyment) }
}
$skip = [System.Collections.Generic.HashSet[int]]::new()
foreach ($id in $Exclude) { [void]$skip.Add($id) }

$picks = @()
foreach ($t in $Tier) {
    $candidates = $all | Where-Object { [math]::Round($_.tier) -eq $t -and $_.enjoyment -ge $MinEnjoyment -and -not $skip.Contains($_.id) } |
        Sort-Object enjoyment -Descending
    $kept = @()
    foreach ($c in $candidates) {
        if ($kept.Count -ge $Count) { break }
        $d = Get-Detail $c.id
        if (-not $d -or $d.RatingCount -lt $MinRatings) { continue }
        if (-not $d.Meta.seconds -or $d.Meta.Length -eq 5) { continue } # platformer or unknown length
        $kept += [pscustomobject]@{ tier = $t; id = $c.id; name = $c.name; creator = $c.creator; difficulty = $c.difficulty
            rating = [math]::Round([double]$d.Rating, 2); enjoyment = [math]::Round([double]$d.Enjoyment, 2); ratings = $d.RatingCount }
        [void]$skip.Add($c.id)
    }
    "-- tier $t : $($kept.Count) picks"
    $kept | Format-Table -AutoSize | Out-String -Width 160
    $picks += $kept
}
if ($Csv) { $picks | Export-Csv -Path $Csv -NoTypeInformation -Encoding utf8 }
