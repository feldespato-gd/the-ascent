param([string]$Out = "$PSScriptRoot\..\resources\card-altitude.png", [string]$Preview = "")
# Generates resources/card-altitude.png: Altitude's pre-drawn card frame (see card-kit.ps1). A
# night storm on the mountain, violet like its badges: a slate rock rim with a violet seam, ice
# shards in the corners with violet gems, three snowy peaks as the crest, a night body with
# falling snow and faint contour lines (the badges' topographic lines) on the lower sides, a rock
# footer whose top edge is a ridge line, and a small compass rose under the banner.
. "$PSScriptRoot\card-kit.ps1"

$ROCK_HI = @(134, 118, 178); $ROCK = @(62, 52, 98); $ROCK_LO = @(24, 20, 42)
$VIOLET = @(170, 104, 255); $LILAC = @(210, 186, 255); $ICE = @(226, 234, 255); $GOLD = @(255, 215, 130)
$GROOVE = @(8, 6, 16)

New-Card 47
Draw-Rim $ROCK_HI $ROCK $ROCK_LO @(12, 10, 22)
Draw-Body @(20, 17, 38) @(13, 11, 27) @(26, 20, 48) @(100, 90, 150)

$g.SetClip($inner)
Glow 75 -4 80 $VIOLET 34 .3
# Contour lines on the lower sides: ridges stacked like a topographic map, clear of the texts.
foreach ($side in @(1, -1)) {
    for ($k = 0; $k -lt 3; $k++) {
        $base = 29 + $k * 4.2
        $xy = @(0, $base, 8, ($base + 5), 13, ($base + 2.4), 22, ($base + 7.5), 31, ($base + 1.5), 40, $base)
        $pts = for ($i = 0; $i -lt $xy.Count; $i += 2) { $x = if ($side -eq 1) { 2.5 + $xy[$i] } else { 147.5 - $xy[$i] }; $x; $xy[$i + 1] }
        $g.DrawLines((Pen $LILAC (70 - $k * 15) .3), (Pts $pts))
    }
}
# Snow falling.
for ($i = 0; $i -lt 70; $i++) {
    $x = $rnd.NextDouble() * 150; $y = 26 + $rnd.NextDouble() * 66
    Disc $x $y (.25 + $rnd.NextDouble() * .45) (Brush $ICE ($rnd.Next(50, 150)))
}
$g.ResetClip()

Draw-Seam $VIOLET $GROOVE $LILAC
Draw-Footer @(70, 60, 108) @(36, 30, 60) @(18, 15, 32) $VIOLET $GROOVE $LILAC -NoLine
# The footer's top edge: a ridge line with snow on the peaks.
$ridge = @(4, 25, 14, 26.6, 19, 25.6, 30, 27.8, 38, 25.4, 52, 26.4, 60, 25.2, 75, 28.2, 90, 25.2, 98, 26.4, 112, 25.4, 120, 27.8, 131, 25.6, 136, 26.6, 146, 25)
$g.DrawLines((Pen $VIOLET 70 2), (Pts $ridge))
$g.DrawLines((Pen $GROOVE 255 .9), (Pts $ridge))
$g.DrawLines((Pen $LILAC 190 .35), (Pts $ridge))
foreach ($pk in @(@(30, 27.8), @(75, 28.2), @(120, 27.8))) { Disc $pk[0] ($pk[1] - .1) .6 (Brush $ICE 230) }

Cut-Window @(8, 6, 16) $ROCK $VIOLET $LILAC

# Corners: rock plates with ice shards growing out of them, a violet gem in each.
$gems = @()
Begin-Corners
foreach ($cn in $CORNERS) {
    $x = $cn[0]; $y = $cn[1]; $sx = $cn[2]; $sy = $cn[3]
    CornerPlate $x $y $sx $sy 19 3.8 $ROCK_HI $ROCK $ROCK_LO
    foreach ($sh in @(@(11, 1.2, 17, 3.0, 13, 4.0), @(1.2, 11, 3.0, 17, 4.0, 13), @(8, 3.6, 13.5, 6.5, 9.6, 6.2), @(3.6, 8, 6.5, 13.5, 6.2, 9.6))) {
        $shard = Poly @(($x + $sx * $sh[0]), ($y + $sy * $sh[1]), ($x + $sx * $sh[2]), ($y + $sy * $sh[3]), ($x + $sx * $sh[4]), ($y + $sy * $sh[5]))
        $g.FillPath((VGrad $shard @((C $ICE 235), (C $LILAC 220), (C @(120, 110, 190) 220)) @(0, .5, 1)), $shard)
        $g.DrawPath((Pen $GROOVE 230 .3), $shard)
    }
    $gems += , @(($x + $sx * 6), ($y + $sy * 6))
}
# The crest: three peaks on the top rim, snow on them.
$peaks = Poly @(61, 196.2, 67, 199.6, 70, 198.4, 75, 201.8, 80, 198.4, 83, 199.6, 89, 196.2)
Fill3 $peaks $ROCK_HI $ROCK $ROCK_LO
$g.DrawPath((Pen @(0, 0, 0) 255 .5), $peaks)
foreach ($cap in @(@(75, 201.8, 1.7), @(67, 199.6, 1.1), @(83, 199.6, 1.1))) {
    $g.FillPath((Brush $ICE 240), (Poly @($cap[0], ($cap[1] - .15), ($cap[0] + $cap[2]), ($cap[1] - $cap[2] * .75), ($cap[0] + $cap[2] * .3), ($cap[1] - $cap[2] * .5), ($cap[0] - $cap[2] * .2), ($cap[1] - $cap[2] * .85), ($cap[0] - $cap[2]), ($cap[1] - $cap[2] * .75))))
}
End-Corners
foreach ($gm in $gems) {
    Glow $gm[0] $gm[1] 4.5 $VIOLET 150
    $d = Poly @($gm[0], ($gm[1] + 1.9), ($gm[0] + 1.5), $gm[1], $gm[0], ($gm[1] - 1.9), ($gm[0] - 1.5), $gm[1])
    $g.FillPath((VGrad $d @((C $LILAC), (C $VIOLET), (C @(90, 40, 170))) @(0, .5, 1)), $d)
    $g.DrawPath((Pen $GROOVE 255 .3), $d)
    Disc ($gm[0] - .35) ($gm[1] + .5) .35 (Brush $ICE)
}

# Under the banner: a compass rose, north in gold.
$my = $BY0 - .5
Glow 75 $my 8 $VIOLET 80
Disc 75 $my 5.2 (Brush @(6, 4, 12))
Disc 75 $my 4.5 (Brush $ROCK)
Disc 75 $my 3.6 (Brush @(14, 11, 28))
foreach ($dir in 0..3) {
    $ang = $dir * [math]::PI / 2 + [math]::PI / 2
    $len = if ($dir -eq 0) { 3.2 } else { 2.4 }
    $col = if ($dir -eq 0) { $GOLD } else { $LILAC }
    $tip = @((75 + [math]::Cos($ang) * $len), ($my + [math]::Sin($ang) * $len))
    $l = @((75 + [math]::Cos($ang + 1.5708) * .8), ($my + [math]::Sin($ang + 1.5708) * .8))
    $r = @((75 + [math]::Cos($ang - 1.5708) * .8), ($my + [math]::Sin($ang - 1.5708) * .8))
    $g.FillPath((Brush $col), (Poly @($tip[0], $tip[1], $l[0], $l[1], 75, $my)))
    $g.FillPath((Brush (Mix $col @(0, 0, 0) .4)), (Poly @($tip[0], $tip[1], $r[0], $r[1], 75, $my)))
}
Disc 75 $my .45 (Brush $ICE)

Save-Card $Out
Save-Preview $Preview 13 @(34, 28, 64) "ALTITUDE" "Acu" @(255, 200, 170) @(255, 140, 90)
