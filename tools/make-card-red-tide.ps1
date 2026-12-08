param([string]$Out = "$PSScriptRoot\..\resources\card-red-tide.png", [string]$Preview = "")
# Generates resources/card-red-tide.png: Red Tide's pre-drawn card frame (see card-kit.ps1).
# Black and blood red, like Bloodbath: a black obsidian rim with a blood seam, black corner plates
# with blood lines and blood gems, a spiked crest with the demon star, blood dripping from
# the banner frame and from the top rim, splatters on the body's lower sides, a black footer with
# a blood line, and a drop of blood under the banner.
. "$PSScriptRoot\card-kit.ps1"

$OBS_HI = @(92, 26, 32); $OBS = @(34, 8, 11); $OBS_LO = @(10, 2, 4)
$BLOOD = @(220, 20, 35); $DARK = @(110, 0, 10); $BRIGHT = @(255, 110, 110)
$GROOVE = @(5, 0, 2)

# A drop of blood hanging from (x, y): a thin run down len points ending in a round drop.
function Drip([double]$x, [double]$y, [double]$len, [double]$width) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddPolygon((Pts @(($x - $width * 1.4), $y, ($x + $width * 1.4), $y, ($x + $width * .5), ($y - $len * .6), ($x + $width * .5), ($y - $len), ($x - $width * .5), ($y - $len), ($x - $width * .5), ($y - $len * .6))))
    $g.FillPath((Brush $DARK), $p)
    Disc $x ($y - $len) ($width * 1.05) (Brush $DARK)
    $g.DrawLine((Pen $BLOOD 200 ($width * .45)), (P ($x - $width * .1) ($y - .4)), (P ($x - $width * .1) ($y - $len)))
    Disc ($x - $width * .3) ($y - $len + $width * .3) ($width * .35) (Brush $BRIGHT 200)
}
# A splatter: a blob with droplets thrown around it.
function Splat([double]$x, [double]$y, [double]$r) {
    Disc $x $y $r (Brush $DARK 210)
    for ($i = 0; $i -lt 6; $i++) {
        $a = $rnd.NextDouble() * 6.283; $d = $r * (.5 + $rnd.NextDouble() * .5)
        Disc ($x + [math]::Cos($a) * $d) ($y + [math]::Sin($a) * $d) ($r * (.35 + $rnd.NextDouble() * .3)) (Brush $DARK 210)
    }
    for ($i = 0; $i -lt 9; $i++) {
        $a = $rnd.NextDouble() * 6.283; $d = $r * (1.4 + $rnd.NextDouble() * 1.6)
        Disc ($x + [math]::Cos($a) * $d) ($y + [math]::Sin($a) * $d) ($r * (.08 + $rnd.NextDouble() * .14)) (Brush $DARK 200)
    }
    Disc ($x - $r * .3) ($y + $r * .3) ($r * .25) (Brush $BLOOD 120)
}
New-Card 66
Draw-Rim $OBS_HI $OBS $OBS_LO @(6, 1, 2)
Draw-Body @(16, 5, 7) @(10, 3, 5) @(24, 4, 7) @(80, 22, 26)

$g.SetClip($inner)
Glow 75 -4 80 $DARK 50 .3
Splat 10 40 2.6
Splat 140 62 2.2
Splat 7 74 1.6
Splat 143 33 1.5
$g.ResetClip()

Draw-Seam $BLOOD $GROOVE $BLOOD
Draw-Footer @(40, 10, 13) @(20, 5, 7) @(9, 2, 3) $BLOOD $GROOVE $BLOOD
foreach ($x in @(9, 141)) { Rivet $x 19.5 @(4, 0, 1) @(110, 30, 36) }
Cut-Window @(4, 0, 1) $OBS $BLOOD $BLOOD

# Blood running down from the banner frame into the body (on the sides, clear of the texts), and
# a little from the top rim over the banner's corners.
Drip 14 90.5 6 .55
Drip 19 90.5 3 .45
Drip 133 90.5 9 .6
Drip 139 90.5 4 .45
Drip 22 197.2 4 .45
Drip 127 197.2 6 .5
Drip 132 197.2 2.5 .4

# Corners: black plates with a blood line along their inner edges and a blood gem.
$gems = @()
Begin-Corners
foreach ($cn in $CORNERS) {
    $x = $cn[0]; $y = $cn[1]; $sx = $cn[2]; $sy = $cn[3]
    CornerPlate $x $y $sx $sy 19 3.8 $OBS_HI $OBS $OBS_LO
    $g.DrawLines((Pen $BLOOD 160 .3), (Pts @(($x + $sx * 16), ($y + $sy * 3.4), ($x + $sx * 8), ($y + $sy * 3.4))))
    $g.DrawLines((Pen $BLOOD 160 .3), (Pts @(($x + $sx * 3.4), ($y + $sy * 8), ($x + $sx * 3.4), ($y + $sy * 16))))
    $gems += , @(($x + $sx * 6), ($y + $sy * 6))
}
# The crest: a black spiked plate with the demon star in a ring.
$plate = Poly @(61, 196.2, 64, 199.4, 66.5, 198.6, 69, 201.2, 81, 201.2, 83.5, 198.6, 86, 199.4, 89, 196.2)
Fill3 $plate $OBS_HI $OBS $OBS_LO
$g.DrawPath((Pen @(0, 0, 0) 255 .5), $plate)
$g.DrawPath((Pen $BLOOD 140 .25), $plate)
End-Corners
$sc = @(75, 198.6)
Glow $sc[0] $sc[1] 5 $BLOOD 150
Disc $sc[0] $sc[1] 2.6 (Brush $GROOVE)
Ring $sc[0] $sc[1] 2.3 (Pen $BLOOD 255 .3)
$star = for ($i = 0; $i -lt 5; $i++) { $a = [math]::PI / 2 + $i * 2 * (2 * [math]::PI / 5); ($sc[0] + [math]::Cos($a) * 2.0); ($sc[1] + [math]::Sin($a) * 2.0) }
$star += $star[0]; $star += $star[1]
$g.DrawLines((Pen $BLOOD 255 .25), (Pts $star))
foreach ($gm in $gems) {
    Glow $gm[0] $gm[1] 4.5 $BLOOD 140
    Disc $gm[0] $gm[1] 1.7 (Brush $GROOVE)
    Disc $gm[0] $gm[1] 1.15 (Brush $BLOOD)
    Disc ($gm[0] - .3) ($gm[1] + .3) .45 (Brush $BRIGHT)
}

# Under the banner: a drop of blood in a black ring.
$my = $BY0 - .5
Glow 75 $my 8 $BLOOD 80
Disc 75 $my 5.2 (Brush @(4, 0, 1))
Disc 75 $my 4.5 (Brush $OBS)
Disc 75 $my 3.6 (Brush @(12, 2, 4))
$drop = New-Object System.Drawing.Drawing2D.GraphicsPath
$drop.AddBezier((P 75 ($my + 2.9)), (P 75.6 ($my + 1.6)), (P 77.2 ($my + .2)), (P 77.2 ($my - .9)))
$drop.AddBezier((P 77.2 ($my - .9)), (P 77.2 ($my - 3.0)), (P 72.8 ($my - 3.0)), (P 72.8 ($my - .9)))
$drop.AddBezier((P 72.8 ($my - .9)), (P 72.8 ($my + .2)), (P 74.4 ($my + 1.6)), (P 75 ($my + 2.9)))
$drop.CloseFigure()
$g.FillPath((VGrad $drop @((C $BLOOD), (C @(170, 10, 24)), (C $DARK)) @(0, .5, 1)), $drop)
Disc 74.2 ($my - .6) .5 (Brush $BRIGHT 220)

Save-Card $Out
Save-Preview $Preview 9 @(70, 0, 8) "RED TIDE" "Bloodbath" @(255, 160, 160) $BLOOD
