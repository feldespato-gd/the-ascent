param([string]$Out)
# Downloads the whole GDDL level list (25 per page) to a CSV.
$rows = New-Object System.Collections.Generic.List[object]
$page = 0
$total = 1
while ($page * 25 -lt $total) {
    $ok = $false
    for ($try = 0; $try -lt 4 -and -not $ok; $try++) {
        try {
            $r = Invoke-RestMethod "https://gdladder.com/api/levels?limit=25&page=$page" -TimeoutSec 30
            $total = $r.total
            foreach ($d in $r.data) {
                $rows.Add([pscustomobject]@{
                    id = $d.id; name = $d.name; creator = $d.publisherName; difficulty = $d.difficulty
                    rating = $d.rating; enjoyment = $d.enjoyment
                })
            }
            $ok = $true
        } catch { Start-Sleep -Seconds 2 }
    }
    $page++
    Start-Sleep -Milliseconds 150
}
$rows | Export-Csv -Path $Out -NoTypeInformation -Encoding utf8
"done: $($rows.Count) rows of $total"
