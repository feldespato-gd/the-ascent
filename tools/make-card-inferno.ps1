param([string]$Out = "$PSScriptRoot\..\resources\card-inferno.png", [string]$Preview = "")
# Generates resources/card-inferno.png: Inferno's select-screen card frame, pre-drawn like the
# mastery badges. Same structure and size as every card (150 x 200 points, the rim 2 outside),
# drawn at 4 px per point (616 x 816). The game puts it over the banner: the banner window is a
# transparent hole (the banner's world shows through), everything else is opaque, and the live
# content (title, goal face, texts, bar, mastery badge, stars) goes on top.
#  - a black iron rim with a molten seam inside it and glowing cracks
#  - the banner window in an iron frame with a thin lava line
#  - iron corner pieces with rivets, small horns on the top ones
#  - a dark basalt body, a footer plate for the mastery row, a circle medallion under the banner
# -Preview <png>: also writes a mockup with a stand-in banner and texts.
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'

$S = 4.0                          # px per point
$W = 154; $H = 204                # the card plus its rim, points
$BX0 = 4; $BX1 = 146; $BY0 = 92; $BY1 = 196   # the banner window, card points (see createCard)

function P([double]$x, [double]$y) { New-Object System.Drawing.PointF ([single](($x + 2) * $S)), ([single]((202 - $y) * $S)) }
function C([double[]]$rgb, [int]$a = 255) { [System.Drawing.Color]::FromArgb($a, [int][math]::Round([math]::Min(255, [math]::Max(0, $rgb[0]))), [int][math]::Round([math]::Min(255, [math]::Max(0, $rgb[1]))), [int][math]::Round([math]::Min(255, [math]::Max(0, $rgb[2])))) }
function Mix([double[]]$a, [double[]]$b, [double]$t) { @(($a[0] + ($b[0] - $a[0]) * $t), ($a[1] + ($b[1] - $a[1]) * $t), ($a[2] + ($b[2] - $a[2]) * $t)) }
function Brush([double[]]$rgb, [int]$a = 255) { New-Object System.Drawing.SolidBrush (C $rgb $a) }
function Pen([double[]]$rgb, [int]$a, [double]$w) { $p = New-Object System.Drawing.Pen ((C $rgb $a), [single]($w * $S)); $p.LineJoin = 'Round'; $p.StartCap = 'Round'; $p.EndCap = 'Round'; $p }
# A rounded rectangle in card points (x0, y0 bottom-left).
function RRect([double]$x0, [double]$y0, [double]$x1, [double]$y1, [double]$r) {
    $tl = P $x0 $y1; $br = P $x1 $y0; $d = $r * 2 * $S
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddArc($tl.X, $tl.Y, $d, $d, 180, 90)
    $p.AddArc($br.X - $d, $tl.Y, $d, $d, 270, 90)
    $p.AddArc($br.X - $d, $br.Y - $d, $d, $d, 0, 90)
    $p.AddArc($tl.X, $br.Y - $d, $d, $d, 90, 90)
    $p.CloseFigure(); $p
}
function VGrad($path, $colors, [single[]]$stops) {
    $r = $path.GetBounds(); $r.Inflate(1, 1)
    $b = New-Object System.Drawing.Drawing2D.LinearGradientBrush ($r, $colors[0], $colors[-1], [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
    $blend = New-Object System.Drawing.Drawing2D.ColorBlend $colors.Count
    $blend.Colors = $colors; $blend.Positions = $stops
    $b.InterpolationColors = $blend; $b
}
function Glow($g, [double]$x, [double]$y, [double]$r, [double[]]$col, [int]$a, [double]$sy = 1) {
    $c = P $x $y; $rx = $r * $S; $ry = $r * $S * $sy
    $e = New-Object System.Drawing.Drawing2D.GraphicsPath
    $e.AddEllipse([single]($c.X - $rx), [single]($c.Y - $ry), [single]($rx * 2), [single]($ry * 2))
    $b = New-Object System.Drawing.Drawing2D.PathGradientBrush $e
    $b.CenterColor = C $col $a; $b.SurroundColors = @(C $col 0)
    $g.FillPath($b, $e)
}
function Disc($g, [double]$x, [double]$y, [double]$r, $brush) {
    $c = P $x $y; $rp = $r * $S
    $g.FillEllipse($brush, [single]($c.X - $rp), [single]($c.Y - $rp), [single]($rp * 2), [single]($rp * 2))
}
function Ring($g, [double]$x, [double]$y, [double]$r, $pen) {
    $c = P $x $y; $rp = $r * $S
    $g.DrawEllipse($pen, [single]($c.X - $rp), [single]($c.Y - $rp), [single]($rp * 2), [single]($rp * 2))
}

$IRON_HI = @(96, 70, 60); $IRON = @(44, 32, 30); $IRON_LO = @(16, 11, 11)
$LAVA = @(255, 96, 30); $HOT = @(255, 196, 90); $EMBER = @(200, 40, 20)
$rnd = New-Object System.Random 9

# A glowing crack: a jagged walk from (x, y) heading at angle a (degrees), n steps of ~len points,
# with a short side branch. Glow first, then a dark edge, then the hot core.
function Crack($g, [double]$x, [double]$y, [double]$a, [int]$n, [double]$len, [double]$heat) {
    $pts = @(P $x $y)
    $ang = $a * [math]::PI / 180
    $branch = $null
    for ($i = 0; $i -lt $n; $i++) {
        $ang += ($rnd.NextDouble() - .5) * 1.1
        $x += [math]::Cos($ang) * $len; $y += [math]::Sin($ang) * $len
        $pts += P $x $y
        if ($i -eq [int]($n / 2) -and -not $branch) { $branch = @($x, $y, ($ang * 180 / [math]::PI + ($rnd.Next(0, 2) * 2 - 1) * 50)) }
    }
    $arr = [System.Drawing.PointF[]]$pts
    $g.DrawLines((Pen $EMBER ([int](50 * $heat)) 2.2), $arr)
    $g.DrawLines((Pen @(8, 4, 4) 230 .9), $arr)
    $g.DrawLines((Pen (Mix $LAVA $HOT .3) ([int](230 * $heat)) .45), $arr)
    if ($branch -and $n -gt 3) { Crack $g $branch[0] $branch[1] $branch[2] ([int]($n / 2) - 1) ($len * .8) ($heat * .8) }
}

$bmp = New-Object System.Drawing.Bitmap ([int]($W * $S)), ([int]($H * $S)), ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $g.InterpolationMode = 'HighQualityBicubic'

$outer = RRect -2 -2 152 202 11
$inner = RRect 2.5 2.5 147.5 197.5 7.5
$window = RRect $BX0 $BY0 $BX1 $BY1 7

# --- The rim: dark iron, lit a little on top, a molten seam along its inner edge.
$g.FillPath((VGrad $outer @((C $IRON_HI), (C $IRON), (C $IRON_LO), (C @(10, 7, 7))) @(0, .08, .6, 1)), $outer)
$g.DrawPath((Pen @(0, 0, 0) 255 1.1), $outer)
$hi = RRect -1.2 -1.2 151.2 201.2 10.2
$g.DrawPath((Pen @(120, 88, 72) 70 .4), $hi)

# --- The body: dark basalt, a little warmer toward the bottom, grainy.
$g.FillPath((VGrad $inner @((C @(22, 13, 14)), (C @(17, 10, 11)), (C @(30, 13, 11))) @(0, .55, 1)), $inner)
$g.SetClip($inner)
for ($i = 0; $i -lt 2600; $i++) {
    $x = $rnd.NextDouble() * 150; $y = $rnd.NextDouble() * 200
    $dot = .25 + $rnd.NextDouble() * .7
    $light = $rnd.NextDouble() -lt .45
    $col = if ($light) { @(70, 44, 40) } else { @(0, 0, 0) }
    Disc $g $x $y $dot (Brush $col ($rnd.Next(14, 46)))
}
# Faint heat rising from the bottom edge (kept low).
Glow $g 75 -4 80 $EMBER 38 .3
# Cracks creeping in from the rim on the lower sides, clear of the texts in the middle.
Crack $g 2.5 40 20 6 3.4 1
Crack $g 2.5 66 -10 4 3 .6
Crack $g 147.5 34 165 6 3.4 1
Crack $g 147.5 60 190 4 3 .6
foreach ($e in @(@(9, 31, .7), @(140, 44, .6), @(20, 50, .45), @(131, 28, .5), @(6, 78, .4), @(144, 74, .45))) {
    Glow $g $e[0] $e[1] 2.2 $LAVA 110
    Disc $g $e[0] $e[1] $e[2] (Brush $HOT 230)
}
$g.ResetClip()

# The molten seam between the rim and the body.
$g.DrawPath((Pen $EMBER 70 2.4), $inner)
$g.DrawPath((Pen @(12, 6, 6) 255 1.0), $inner)
$g.DrawPath((Pen $LAVA 200 .4), (RRect 2.1 2.1 147.9 197.9 7.9))

# --- The footer plate behind the mastery row: an iron strip with a lava line on top.
$foot = New-Object System.Drawing.Drawing2D.GraphicsPath
$foot.AddPath((RRect 2.5 2.5 147.5 25 7.5), $false)
$g.SetClip($inner)
$g.FillPath((VGrad $foot @((C @(38, 26, 24)), (C @(22, 15, 14)), (C @(14, 9, 9))) @(0, .4, 1)), $foot)
$g.ResetClip()
$a = P 6 25; $b = P 144 25
$g.DrawLine((Pen $EMBER 60 2), $a, $b)
$g.DrawLine((Pen @(8, 4, 4) 255 .9), $a, $b)
$g.DrawLine((Pen $LAVA 170 .35), (P 10 25.25), (P 140 25.25))
# A few rivets along it.
foreach ($x in @(9, 75, 141)) {
    if ($x -eq 75) { continue }
    Disc $g $x 19.5 1.3 (Brush @(10, 6, 6))
    Disc $g ($x - .2) 19.7 .9 (Brush @(92, 66, 56))
}

# --- The banner window: an iron frame with a lava line inside, cut out (transparent).
$g.FillPath((Brush @(8, 5, 5)), (RRect ($BX0 - 1.6) ($BY0 - 1.6) ($BX1 + 1.6) ($BY1 + 1.6) 8.4))
$g.FillPath((Brush $IRON), (RRect ($BX0 - 1.0) ($BY0 - 1.0) ($BX1 + 1.0) ($BY1 + 1.0) 7.8))
$g.CompositingMode = 'SourceCopy'
$g.FillPath((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::Transparent)), $window)
$g.CompositingMode = 'SourceOver'
# A lava line just inside the window edge (half over the banner), with a soft glow.
$g.DrawPath((Pen $EMBER 90 1.6), (RRect ($BX0 + .3) ($BY0 + .3) ($BX1 - .3) ($BY1 - .3) 6.7))
$g.DrawPath((Pen $LAVA 230 .45), (RRect ($BX0 + .3) ($BY0 + .3) ($BX1 - .3) ($BY1 - .3) 6.7))

# --- Corner brackets: pointed iron pieces over the rim corners, a glowing lava stud in each, and
# on the top ones a demon horn running out along the top edge.
function Corner($g, [double]$x, [double]$y, [int]$sx, [int]$sy, [bool]$horn) {
    $pl = New-Object System.Drawing.Drawing2D.GraphicsPath
    $pts = [System.Drawing.PointF[]]@((P $x $y), (P ($x + $sx * 20) $y), (P ($x + $sx * 13) ($y + $sy * 3.4)), (P ($x + $sx * 7.5) ($y + $sy * 7.5)), (P ($x + $sx * 3.4) ($y + $sy * 13)), (P $x ($y + $sy * 20)))
    $pl.AddPolygon($pts)
    $g.FillPath((VGrad $pl @((C $IRON_HI), (C $IRON), (C $IRON_LO)) @(0, .5, 1)), $pl)
    $g.DrawPath((Pen @(0, 0, 0) 255 .55), $pl)
    # a lit bevel on the inner edges
    $g.DrawLines((Pen @(150, 110, 90) 90 .3), [System.Drawing.PointF[]]@((P ($x + $sx * 18.6) ($y + $sy * .5)), (P ($x + $sx * 12.6) ($y + $sy * 3.4)), (P ($x + $sx * 7.3) ($y + $sy * 7.3)), (P ($x + $sx * 3.4) ($y + $sy * 12.6)), (P ($x + $sx * .5) ($y + $sy * 18.6))))
    # The stud is drawn after the clip (see Stud), moved in from the corner so the rounding misses it.
    $script:studs += , @(($x + $sx * 6), ($y + $sy * 6))
    if ($horn) {
        # A curved horn lying along the top rim, its tip pointing inward and up.
        $hp = New-Object System.Drawing.Drawing2D.GraphicsPath
        $hp.AddBezier((P ($x + $sx * 15) ($y + $sy * .3)), (P ($x + $sx * 21) ($y + $sy * .2)), (P ($x + $sx * 27) ($y + $sy * .6)), (P ($x + $sx * 31) ($y + $sy * -.2)))
        $hp.AddBezier((P ($x + $sx * 31) ($y + $sy * -.2)), (P ($x + $sx * 27) ($y + $sy * 2.2)), (P ($x + $sx * 21) ($y + $sy * 3.4)), (P ($x + $sx * 13.4) ($y + $sy * 3.6)))
        $hp.CloseFigure()
        $g.FillPath((VGrad $hp @((C @(110, 84, 70)), (C @(46, 32, 28)), (C @(16, 11, 10))) @(0, .45, 1)), $hp)
        $g.DrawPath((Pen @(0, 0, 0) 255 .45), $hp)
        # ridges across the horn
        foreach ($k in @(18, 21.5, 25)) { $g.DrawLine((Pen @(0, 0, 0) 150 .25), (P ($x + $sx * $k) ($y + $sy * .5)), (P ($x + $sx * ($k - .8)) ($y + $sy * (3.1 - ($k - 18) * .2)))) }
    }
}
# Clipped to the rounded outline, then the outline
# drawn again over them.
$script:studs = @()
$g.SetClip($outer)
Corner $g -2 202 1 -1 $true
Corner $g 152 202 -1 -1 $true
Corner $g -2 -2 1 1 $false
Corner $g 152 -2 -1 1 $false

# --- A spiked crest on the middle of the top rim: three iron spikes and a lava gem.
$cr = New-Object System.Drawing.Drawing2D.GraphicsPath
$cr.AddPolygon([System.Drawing.PointF[]]@((P 62 199.2), (P 66.5 200.8), (P 70 199.6), (P 75 201.8), (P 80 199.6), (P 83.5 200.8), (P 88 199.2), (P 82 196.2), (P 68 196.2)))
$g.FillPath((VGrad $cr @((C $IRON_HI), (C $IRON), (C $IRON_LO)) @(0, .5, 1)), $cr)
$g.DrawPath((Pen @(0, 0, 0) 255 .5), $cr)
Glow $g 75 198.4 4 $LAVA 140
$gem = New-Object System.Drawing.Drawing2D.GraphicsPath
$gem.AddPolygon([System.Drawing.PointF[]]@((P 75 200.3), (P 76.8 198.4), (P 75 196.6), (P 73.2 198.4)))
$g.FillPath((VGrad $gem @((C $HOT), (C $LAVA), (C $EMBER)) @(0, .5, 1)), $gem)
$g.DrawPath((Pen @(20, 4, 4) 255 .3), $gem)
$g.ResetClip()
$g.DrawPath((Pen @(0, 0, 0) 255 1.1), $outer)
foreach ($stud in $script:studs) {
    Glow $g $stud[0] $stud[1] 4.5 $LAVA 150
    Disc $g $stud[0] $stud[1] 1.7 (Brush @(10, 4, 4))
    Disc $g $stud[0] $stud[1] 1.15 (Brush $LAVA)
    Disc $g ($stud[0] - .25) ($stud[1] + .25) .5 (Brush $HOT)
}
# --- A small medallion at the bottom center of the window: the circles of hell, glowing.
$my = $BY0 - .5
Glow $g 75 $my 8 $LAVA 90
Disc $g 75 $my 5.2 (Brush @(6, 4, 4))
Disc $g 75 $my 4.5 (Brush $IRON)
Disc $g 75 $my 3.6 (Brush @(14, 6, 6))
Ring $g 75 $my 2.9 (Pen $EMBER 200 .35)
Ring $g 75 $my 2.0 (Pen $LAVA 220 .35)
Ring $g 75 $my 1.1 (Pen $HOT 240 .35)
Disc $g 75 $my .45 (Brush @(255, 240, 200))

$g.Dispose()
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
"wrote $Out"

if ($Preview) {
    # A mockup: the banner's world behind the window, stand-in texts, on a dark backdrop, at 2x.
    $k = 2
    $pv = New-Object System.Drawing.Bitmap ([int](($W + 20) * $S / $k * 1.0)), ([int](($H + 20) * $S / $k))
    $pg = [System.Drawing.Graphics]::FromImage($pv)
    $pg.SmoothingMode = 'AntiAlias'; $pg.InterpolationMode = 'HighQualityBicubic'
    $pg.Clear((C @(40, 30, 60)))
    $ox = 10 * $S / $k; $oy = 10 * $S / $k
    $bg = [System.Drawing.Bitmap]::FromFile("C:\Program Files (x86)\Steam\steamapps\common\Geometry Dash\Resources\game_bg_14_001-uhd.png")
    $wx = ($BX0 + 2) * $S / $k + $ox; $wy = (202 - $BY1) * $S / $k + $oy
    $ww = ($BX1 - $BX0) * $S / $k; $wh = ($BY1 - $BY0) * $S / $k
    $ia = New-Object System.Drawing.Imaging.ImageAttributes
    $cm = New-Object System.Drawing.Imaging.ColorMatrix
    $cm.Matrix00 = 90 / 255 * .8; $cm.Matrix11 = 10 / 255 * .8; $cm.Matrix22 = 20 / 255 * .8
    $ia.SetColorMatrix($cm)
    $pg.DrawImage($bg, (New-Object System.Drawing.Rectangle ([int]$wx), ([int]$wy), ([int]$ww), ([int]$wh)), 0, 0, [int]($bg.Width * .4), [int]($bg.Width * .4 * $wh / $ww), [System.Drawing.GraphicsUnit]::Pixel, $ia)
    $pg.DrawImage($bmp, [single]$ox, [single]$oy, [single]($W * $S / $k), [single]($H * $S / $k))
    function T([string]$txt, [double]$x, [double]$y, [double]$size, $col) {
        $f = New-Object System.Drawing.Font ("Arial Black", [single]($size * $S / $k), [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Pixel)
        $sz = $pg.MeasureString($txt, $f)
        $pg.DrawString($txt, $f, (New-Object System.Drawing.SolidBrush $col), [single](($x + 2) * $S / $k + $ox - $sz.Width / 2), [single]((202 - $y) * $S / $k + $oy - $sz.Height / 2))
    }
    T "INFERNO" 75 184 11 (C @(255, 170, 150))
    T "ROAD TO" 75 84 5 (C @(200, 200, 200) 150)
    T "Nine Circles" 75 69 10 (C @(255, 210, 90))
    $pg.FillRectangle((Brush @(0, 0, 0) 140), [single]((14) * $S / $k + $ox), [single]((202 - 52) * $S / $k + $oy), [single](126 * $S / $k), [single](6 * $S / $k))
    $pg.FillRectangle((Brush @(255, 70, 40)), [single]((14) * $S / $k + $ox), [single]((202 - 51) * $S / $k + $oy), [single](40 * $S / $k), [single](4 * $S / $k))
    T "3 / 8 chapters" 75 30 5 (C @(185, 185, 200))
    T "Sinner" 40 12 6 (C @(150, 150, 165))
    T "12 / 72" 125 12 6 (C @(255, 255, 255))
    $pg.Dispose()
    $pv.Save($Preview, [System.Drawing.Imaging.ImageFormat]::Png)
    "wrote $Preview"
}
