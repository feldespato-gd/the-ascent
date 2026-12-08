param([string]$Out = "$PSScriptRoot\..\resources\card-sanctum.png", [string]$Preview = "")
# Generates resources/card-sanctum.png: Sanctum's pre-drawn card frame (see card-kit.ps1). A dark
# temple in black, grey and white: a carved stone rim with a cold white seam, stone corner blocks
# with a carved ring and a small white light, a pediment crest with a white flame, faint fluted
# columns on the body's sides, a Greek key band on top of the stone footer, and a small ring with
# the white flame of the mastery badges under the banner.
. "$PSScriptRoot\card-kit.ps1"

$STONE_HI = @(178, 178, 188); $STONE = @(88, 88, 97); $STONE_LO = @(32, 32, 38)
$WHITE = @(244, 244, 250); $PALE = @(205, 205, 222); $COLD = @(170, 175, 200)
$GROOVE = @(7, 7, 9)

# A small flame standing on (x, y), h tall: a teardrop with a lean.
function FlameShape([double]$x, [double]$y, [double]$h) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $w = $h * .38
    $p.AddBezier((P $x ($y + $h)), (P ($x + $w * .5) ($y + $h * .6)), (P ($x + $w * 1.2) ($y + $h * .35)), (P $x $y))
    $p.AddBezier((P $x $y), (P ($x - $w * 1.2) ($y + $h * .35)), (P ($x - $w * .5) ($y + $h * .6)), (P $x ($y + $h)))
    $p.CloseFigure(); $p
}
function WhiteFlame([double]$x, [double]$y, [double]$h) {
    Glow $x ($y + $h * .4) ($h * 1.1) $PALE 120
    $f = FlameShape $x $y $h
    $g.FillPath((VGrad $f @((C $WHITE), (C $PALE), (C $COLD)) @(0, .5, 1)), $f)
    $g.FillPath((Brush $WHITE), (FlameShape $x ($y + $h * .08) ($h * .55)))
}

New-Card 33
Draw-Rim $STONE_HI $STONE $STONE_LO @(14, 14, 17)
# Stone: blotches of lighter and darker grey over the rim (the body covers its middle).
$g.SetClip($outer)
for ($i = 0; $i -lt 260; $i++) {
    $x = $rnd.NextDouble() * 154 - 2; $y = $rnd.NextDouble() * 204 - 2
    $col = if ($rnd.NextDouble() -lt .5) { @(255, 255, 255) } else { @(0, 0, 0) }
    Disc $x $y (.4 + $rnd.NextDouble() * 1.4) (Brush $col ($rnd.Next(6, 20)))
}
$g.ResetClip()
Draw-Body @(22, 22, 26) @(15, 15, 18) @(26, 26, 31) @(110, 110, 122)

# Fluted columns standing on the body's sides, faint, from the footer up to the banner.
$g.SetClip($inner)
foreach ($cx in @(7.2, 142.8)) {
    $shaft = Poly @(($cx - 3.6), 28, ($cx + 3.6), 28, ($cx + 3.2), 88, ($cx - 3.2), 88)
    $g.FillPath((Brush @(60, 60, 68) 60), $shaft)
    for ($k = -2; $k -le 2; $k++) {
        $fx = $cx + $k * 1.3
        $g.DrawLine((Pen @(0, 0, 0) 70 .35), (P $fx 29), (P ($fx * .995 + $cx * .005) 87))
        $g.DrawLine((Pen @(200, 200, 215) 26 .2), (P ($fx + .45) 29), (P ($fx + .45) 87))
    }
    # capital and base
    $g.FillPath((Brush @(70, 70, 80) 90), (Poly @(($cx - 4.6), 86.4, ($cx + 4.6), 86.4, ($cx + 4.6), 88.4, ($cx - 4.6), 88.4)))
    $g.FillPath((Brush @(70, 70, 80) 90), (Poly @(($cx - 4.6), 26.6, ($cx + 4.6), 26.6, ($cx + 4.6), 28.6, ($cx - 4.6), 28.6)))
}
# Ash drifting down.
for ($i = 0; $i -lt 40; $i++) {
    Disc ($rnd.NextDouble() * 150) (26 + $rnd.NextDouble() * 64) (.25 + $rnd.NextDouble() * .4) (Brush @(190, 190, 200) ($rnd.Next(40, 110)))
}
Glow 75 -4 80 $COLD 22 .3
$g.ResetClip()

Draw-Seam $COLD $GROOVE $WHITE 160
Draw-Footer @(70, 70, 79) @(38, 38, 44) @(18, 18, 22) $COLD $GROOVE $WHITE -NoLine
# A Greek key band along the footer's top edge: two lines and a run of hooks between them.
$g.FillRectangle((Brush @(16, 16, 19)), (New-Object System.Drawing.RectangleF ((P 3 28.2).X), ((P 3 28.2).Y), ((P 147 0).X - (P 3 0).X), (3.8 * $PXS)))
$g.DrawLine((Pen $PALE 150 .3), (P 4 28), (P 146 28))
$g.DrawLine((Pen $PALE 150 .3), (P 4 24.6), (P 146 24.6))
for ($x = 6.4; $x -lt 143; $x += 3.4) {
    $g.DrawLines((Pen $PALE 170 .28), (Pts @($x, 25.2, $x, 27.4, ($x + 2.5), 27.4, ($x + 2.5), 25.9, ($x + 1.2), 25.9)))
}

Cut-Window @(8, 8, 10) $STONE $COLD $WHITE 200

# Corner blocks: carved stone with a ring cut in them.
$lights = @()
Begin-Corners
foreach ($cn in $CORNERS) {
    $x = $cn[0]; $y = $cn[1]; $sx = $cn[2]; $sy = $cn[3]
    CornerPlate $x $y $sx $sy 20 4 $STONE_HI $STONE $STONE_LO
    $g.DrawLines((Pen @(230, 230, 240) 60 .3), (Pts @(($x + $sx * 18), ($y + $sy * .6), ($x + $sx * 15.4), ($y + $sy * 3.4), ($x + $sx * 8), ($y + $sy * 3.4))))
    $lights += , @(($x + $sx * 6), ($y + $sy * 6))
}
# The crest: a temple pediment on the top rim, a white flame in it.
$ped = Poly @(61, 196.2, 75, 201.8, 89, 196.2)
Fill3 $ped $STONE_HI $STONE $STONE_LO
$g.DrawPath((Pen @(0, 0, 0) 255 .5), $ped)
$g.DrawPath((Pen $GROOVE 255 .3), (Poly @(66, 196.9, 75, 200.4, 84, 196.9)))
End-Corners
WhiteFlame 75 196.9 3.4
foreach ($l in $lights) {
    Disc $l[0] $l[1] 2.1 (Brush $GROOVE)
    Ring $l[0] $l[1] 1.6 (Pen $STONE_HI 220 .3)
    Glow $l[0] $l[1] 3.6 $PALE 110
    Disc $l[0] $l[1] .7 (Brush $WHITE)
}

# Under the banner: a stone ring with the white flame.
$my = $BY0 - .5
Disc 75 $my 5.2 (Brush @(6, 6, 8))
Disc 75 $my 4.5 (Brush $STONE)
Disc 75 $my 3.6 (Brush @(14, 14, 17))
Ring 75 $my 2.9 (Pen $COLD 140 .25)
WhiteFlame 75 ($my - 2.1) 4.0

Save-Card $Out
Save-Preview $Preview 51 @(44, 44, 52) "Sanctum" "Acropolis" @(220, 220, 230) @(170, 170, 182)
