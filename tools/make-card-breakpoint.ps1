param([string]$Out = "$PSScriptRoot\..\resources\card-breakpoint.png", [string]$Preview = "")
# Generates resources/card-breakpoint.png: Breakpoint's pre-drawn card frame (see card-kit.ps1).
# A jet's hull: a brushed steel rim with a blue light seam, angular steel corner plates with
# rivets and blue lights, a steel chevron crest with a lit chevron, a dark navy body with blue
# speed streaks on the sides, a steel footer plate, and a small gauge under the banner, its
# needle in the orange of the engine flame.
. "$PSScriptRoot\card-kit.ps1"

$STEEL_HI = @(176, 192, 214); $STEEL = @(72, 84, 108); $STEEL_LO = @(24, 30, 44)
$BLUE = @(90, 170, 255); $CYAN = @(185, 232, 255); $DEEP = @(30, 90, 220); $ORANGE = @(255, 160, 60)
$GROOVE = @(5, 9, 18)

New-Card 21
Draw-Rim $STEEL_HI $STEEL $STEEL_LO @(10, 12, 20)
# Brushed metal: fine horizontal streaks across the rim (the body covers its middle).
$g.SetClip($outer)
for ($i = 0; $i -lt 140; $i++) {
    $y = $rnd.NextDouble() * 204 - 2; $x = $rnd.NextDouble() * 154 - 2; $len = 6 + $rnd.NextDouble() * 30
    $g.DrawLine((Pen @(255, 255, 255) ($rnd.Next(6, 18)) .2), (P $x $y), (P ($x + $len) $y))
}
$g.ResetClip()
Draw-Body @(16, 22, 42) @(11, 16, 32) @(18, 30, 62) @(80, 110, 170)

# Speed streaks flying past on the sides, clear of the texts in the middle.
$g.SetClip($inner)
Glow 75 -4 80 $DEEP 40 .3
foreach ($side in @(1, -1)) {
    for ($i = 0; $i -lt 9; $i++) {
        $y = 30 + $rnd.NextDouble() * 56
        $len = 5 + $rnd.NextDouble() * 12
        $x0 = if ($side -eq 1) { 2.5 } else { 147.5 }
        $x1 = $x0 + $side * $len
        $a = $rnd.Next(60, 150)
        $g.DrawLine((Pen $DEEP ([int]($a * .5)) 1.2), (P $x0 $y), (P $x1 $y))
        $g.DrawLine((Pen $BLUE $a .3), (P $x0 $y), (P $x1 $y))
        Disc $x1 $y .3 (Brush $CYAN $a)
    }
}
$g.ResetClip()

Draw-Seam $DEEP $GROOVE $BLUE
Draw-Footer @(62, 74, 96) @(32, 40, 56) @(16, 20, 30) $DEEP $GROOVE $BLUE
foreach ($x in @(9, 141)) { Rivet $x 19.5 @(8, 10, 16) @(150, 166, 192) }
Cut-Window @(6, 8, 14) $STEEL $DEEP $BLUE

# Corner plates: angular steel with two rivets and a blue light.
$lights = @()
Begin-Corners
foreach ($cn in $CORNERS) {
    $x = $cn[0]; $y = $cn[1]; $sx = $cn[2]; $sy = $cn[3]
    CornerPlate $x $y $sx $sy 21 3.8 $STEEL_HI $STEEL $STEEL_LO
    # an engine-orange stripe along the plate's inner edges
    $g.DrawLines((Pen $ORANGE 200 .35), (Pts @(($x + $sx * 17), ($y + $sy * 3.2), ($x + $sx * 8), ($y + $sy * 3.2))))
    $g.DrawLines((Pen $ORANGE 200 .35), (Pts @(($x + $sx * 3.2), ($y + $sy * 8), ($x + $sx * 3.2), ($y + $sy * 17))))
    Rivet ($x + $sx * 13) ($y + $sy * 1.9) @(8, 10, 16) @(170, 186, 210) .8
    Rivet ($x + $sx * 1.9) ($y + $sy * 13) @(8, 10, 16) @(170, 186, 210) .8
    $lights += , @(($x + $sx * 6), ($y + $sy * 6))
}
# The crest: a steel plate on the top rim with a lit chevron pointing up.
$crest = Poly @(62, 196.2, 66, 200.6, 84, 200.6, 88, 196.2)
Fill3 $crest $STEEL_HI $STEEL $STEEL_LO
$g.DrawPath((Pen @(0, 0, 0) 255 .5), $crest)
GlowLine @(69.5, 197.2, 75, 199.8, 80.5, 197.2) $BLUE $CYAN .45 110
End-Corners
foreach ($l in $lights) {
    Glow $l[0] $l[1] 4.5 $BLUE 150
    Disc $l[0] $l[1] 1.7 (Brush $GROOVE)
    Disc $l[0] $l[1] 1.15 (Brush $BLUE)
    Disc ($l[0] - .25) ($l[1] + .25) .5 (Brush $CYAN)
}

# A small gauge under the banner: a dial with ticks, the needle near the red line.
$my = $BY0 - .5
Glow 75 $my 8 $BLUE 80
Disc 75 $my 5.2 (Brush @(4, 6, 12))
Disc 75 $my 4.5 (Brush $STEEL)
Disc 75 $my 3.6 (Brush @(10, 16, 30))
for ($i = 0; $i -le 8; $i++) {
    $ang = (210 - $i * 30) * [math]::PI / 180
    $col = if ($i -ge 7) { $ORANGE } else { $CYAN }
    $g.DrawLine((Pen $col 220 .25), (P (75 + [math]::Cos($ang) * 2.6) ($my + [math]::Sin($ang) * 2.6)), (P (75 + [math]::Cos($ang) * 3.3) ($my + [math]::Sin($ang) * 3.3)))
}
$na = 25 * [math]::PI / 180
$g.DrawLine((Pen $ORANGE 255 .35), (P 75 $my), (P (75 + [math]::Cos($na) * 2.9) ($my + [math]::Sin($na) * 2.9)))
Disc 75 $my .55 (Brush $STEEL_HI)

Save-Card $Out
Save-Preview $Preview 33 @(22, 40, 100) "BREAKPOINT" "Supersonic" @(200, 225, 255) $BLUE
