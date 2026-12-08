param([string]$Out = "$PSScriptRoot\..\resources\card-soon.png", [string]$Preview = "")
# Generates resources/card-soon.png: the Coming Soon card's pre-drawn frame (see card-kit.ps1), so it
# looks like the road cards. The shelved climb's colors, night rising to gold: a gold rim with a
# warm seam, a night-violet body with faint stars and gold light falling from the top, gold corner
# plates with violet gems, a four-pointed gold star as the crest, a dark footer with a gold line,
# and a gold keyhole under the banner (a road still locked).
. "$PSScriptRoot\card-kit.ps1"

$GOLD_HI = @(255, 226, 150); $GOLD = @(196, 146, 62); $GOLD_LO = @(92, 60, 22)
$LIGHT = @(255, 214, 120); $PALE = @(255, 240, 200); $VIOLET = @(150, 100, 255); $LILAC = @(205, 180, 255)
$GROOVE = @(10, 7, 20)

# A four-pointed star centered on (x, y), r long, k the waist.
function Star4([double]$x, [double]$y, [double]$r, [double]$k) {
    Poly @($x, ($y + $r), ($x + $k), ($y + $k), ($x + $r), $y, ($x + $k), ($y - $k), $x, ($y - $r), ($x - $k), ($y - $k), ($x - $r), $y, ($x - $k), ($y + $k))
}

New-Card 58
Draw-Rim $GOLD_HI $GOLD $GOLD_LO @(40, 26, 10)
Draw-Body @(24, 18, 46) @(14, 11, 30) @(20, 14, 40) @(120, 100, 170)

$g.SetClip($inner)
# Gold light falling from the banner, and faint stars, more of them low (the night under the climb).
Glow 75 92 70 $LIGHT 26 .5
Glow 75 -4 80 $VIOLET 30 .3
for ($i = 0; $i -lt 46; $i++) {
    $x = 3 + $rnd.NextDouble() * 144; $y = 26 + [math]::Pow($rnd.NextDouble(), 1.4) * 64
    Disc $x $y (.2 + $rnd.NextDouble() * .4) (Brush $PALE ($rnd.Next(50, 150)))
}
foreach ($s in @(@(9, 70, 1.6), @(141, 44, 1.3), @(13, 33, 1.0), @(138, 80, 1.1))) {
    Glow $s[0] $s[1] ($s[2] * 2.4) $LIGHT 90
    $g.FillPath((Brush $PALE 220), (Star4 $s[0] $s[1] $s[2] ($s[2] * .22)))
}
$g.ResetClip()

Draw-Seam $LIGHT $GROOVE $GOLD_HI
Draw-Footer @(46, 34, 72) @(24, 18, 44) @(12, 9, 24) $LIGHT $GROOVE $GOLD_HI
foreach ($x in @(9, 141)) { Rivet $x 19.5 @(30, 20, 8) $GOLD_HI }
Cut-Window @(12, 8, 22) $GOLD $LIGHT $GOLD_HI

# Corners: gold plates with a fine line along their inner edges and a violet gem.
$gems = @()
Begin-Corners
foreach ($cn in $CORNERS) {
    $x = $cn[0]; $y = $cn[1]; $sx = $cn[2]; $sy = $cn[3]
    CornerPlate $x $y $sx $sy 19 3.8 $GOLD_HI $GOLD $GOLD_LO
    $g.DrawLines((Pen $PALE 150 .28), (Pts @(($x + $sx * 16), ($y + $sy * 3.3), ($x + $sx * 8), ($y + $sy * 3.3))))
    $g.DrawLines((Pen $PALE 150 .28), (Pts @(($x + $sx * 3.3), ($y + $sy * 8), ($x + $sx * 3.3), ($y + $sy * 16))))
    $gems += , @(($x + $sx * 6), ($y + $sy * 6))
}
# The crest: a gold plate on the top rim with a four-pointed star, the light at the top of the climb.
$plate = Poly @(63, 196.2, 66.5, 200.4, 83.5, 200.4, 87, 196.2)
Fill3 $plate $GOLD_HI $GOLD $GOLD_LO
$g.DrawPath((Pen @(0, 0, 0) 255 .5), $plate)
End-Corners
Glow 75 198.4 5.5 $LIGHT 170
$star = Star4 75 198.4 3.2 .75
$g.FillPath((VGrad $star @((C @(255, 255, 240)), (C $LIGHT), (C $GOLD)) @(0, .5, 1)), $star)
$g.DrawPath((Pen $GOLD_LO 230 .2), $star)
foreach ($gm in $gems) {
    Glow $gm[0] $gm[1] 4.5 $VIOLET 150
    Disc $gm[0] $gm[1] 1.7 (Brush $GROOVE)
    Disc $gm[0] $gm[1] 1.15 (Brush $VIOLET)
    Disc ($gm[0] - .3) ($gm[1] + .3) .45 (Brush $LILAC)
}

# Under the banner: a gold ring with a keyhole.
$my = $BY0 - .5
Glow 75 $my 8 $LIGHT 80
Disc 75 $my 5.2 (Brush @(20, 12, 4))
Disc 75 $my 4.5 (Brush $GOLD)
Disc 75 $my 3.6 (Brush @(16, 11, 30))
Disc 75 ($my + .7) 1.1 (Brush $LIGHT)
$g.FillPath((Brush $LIGHT), (Poly @(74.45, ($my + .4), 75.55, ($my + .4), 76.1, ($my - 2.1), 73.9, ($my - 2.1))))

Save-Card $Out
Save-Preview $Preview 1 @(60, 40, 110) "Coming Soon" "???" @(255, 215, 120) $LIGHT
