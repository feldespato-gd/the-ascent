param([string]$OutDir = "$PSScriptRoot\..\resources", [string]$Preview = "")
# Generates resources/mastery-inferno-0.png ... -7.png: Inferno's own mastery badges (one set per campaign;
# a campaign without its own borrows Altitude's). A round pit seen from above, its rings the circles of
# hell, lit one more each tier going down, with a fire in the middle that grows with the names:
#  (behind it all, a crown of flames that grows every tier: one tongue, three, five, down the sides, all around)
#  1 Sinner: a spark   2 Damned: a glowing coal, embers around   3 Firebrand: a flame
#  4 Pyromancer: a molten rim   5 Hellknight: a full ring of flames, a hot inner layer   6 Archdemon: taller
#  7 Hellborn: the tallest fire, a white-hot core, every circle lit
# Same canvas and unit as the other sets (280x280, one unit = 100 px, center (140, 145)), so
# the game places them the same way. Also mastery-inferno-1..7-locked.png (see Locked).
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'

$COLORS = @(
    @(70, 64, 62), @(150, 65, 38), @(185, 75, 34), @(215, 90, 34),
    @(240, 108, 32), @(255, 122, 36), @(255, 100, 40), @(255, 76, 44)
)
$U = 100.0; $CX = 140.0; $CY = 145.0; $SIZE = 280
$BY = -0.1 # the badge's center, in units

function C([double[]]$rgb, [int]$a = 255) { [System.Drawing.Color]::FromArgb($a, [int][math]::Round($rgb[0]), [int][math]::Round($rgb[1]), [int][math]::Round($rgb[2])) }
function Mix([double[]]$a, [double[]]$b, [double]$t) { @(($a[0] + ($b[0] - $a[0]) * $t), ($a[1] + ($b[1] - $a[1]) * $t), ($a[2] + ($b[2] - $a[2]) * $t)) }
$WHITE = @(255, 255, 255); $BLACK = @(0, 0, 0)
$RED = @(200, 30, 20); $YELLOW = @(255, 225, 110)
function P([double]$x, [double]$y) { New-Object System.Drawing.PointF ([single]($CX + $x * $U)), ([single]($CY - $y * $U)) }
function Circle([double]$x, [double]$y, [double]$r) {
    $c = P $x $y; $rp = $r * $U
    $e = New-Object System.Drawing.Drawing2D.GraphicsPath
    $e.AddEllipse([single]($c.X - $rp), [single]($c.Y - $rp), [single]($rp * 2), [single]($rp * 2)); $e
}
function Bounds($path) { $r = $path.GetBounds(); $r.Inflate(1, 1); $r }
function VGrad([System.Drawing.RectangleF]$r, $colors, [single[]]$stops) {
    $b = New-Object System.Drawing.Drawing2D.LinearGradientBrush ($r, $colors[0], $colors[-1], [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
    $blend = New-Object System.Drawing.Drawing2D.ColorBlend $colors.Count
    $blend.Colors = $colors; $blend.Positions = $stops
    $b.InterpolationColors = $blend; $b
}
function Pen([double[]]$rgb, [int]$a, [double]$w) { $p = New-Object System.Drawing.Pen ((C $rgb $a), [single]$w); $p.LineJoin = 'Round'; $p }
function Brush([double[]]$rgb, [int]$a = 255) { New-Object System.Drawing.SolidBrush (C $rgb $a) }
function Glow($g, [double]$x, [double]$y, [double]$r, [double[]]$col, [int]$a) {
    $e = Circle $x $y $r
    $b = New-Object System.Drawing.Drawing2D.PathGradientBrush $e
    $b.CenterColor = C $col $a; $b.SurroundColors = @(C $col 0)
    $g.FillPath($b, $e)
}

# A flame standing on (x, y), h tall, w half-wide: round base, a side lick, a leaning tip.
function FlamePath([double]$x, [double]$y, [double]$h, [double]$w) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddBezier((P ($x + $w * .1) ($y + $h)), (P ($x + $w * .35) ($y + $h * .62)), (P ($x + $w * 1.05) ($y + $h * .45)), (P ($x + $w) ($y + $w * .2)))
    $c = P $x ($y + $w * .2); $r = $w * $U
    $p.AddArc([single]($c.X - $r), [single]($c.Y - $r), [single]($r * 2), [single]($r * 2), 0, 180)
    $p.AddBezier((P ($x - $w) ($y + $w * .2)), (P ($x - $w * 1.05) ($y + $h * .4)), (P ($x - $w * .7) ($y + $h * .55)), (P ($x - $w * .62) ($y + $h * .78)))
    $p.AddBezier((P ($x - $w * .62) ($y + $h * .78)), (P ($x - $w * .35) ($y + $h * .6)), (P ($x - $w * .15) ($y + $h * .72)), (P ($x + $w * .1) ($y + $h)))
    $p.CloseFigure(); $p
}
# A flame in three layers: red outside, orange, a yellow-white core.
function Flame($g, [double]$x, [double]$y, [double]$h, [double]$w, [double[]]$col, [switch]$Hot) {
    $outer = FlamePath $x $y $h $w
    $g.FillPath((VGrad (Bounds $outer) @((C (Mix $col $YELLOW .3)), (C $col), (C (Mix $col $RED .55))) @(0, .45, 1)), $outer)
    $g.DrawPath((Pen @(60, 14, 8) 230 2.4), $outer)
    $mid = FlamePath $x ($y + $w * .05) ($h * .7) ($w * .66)
    $g.FillPath((VGrad (Bounds $mid) @((C $YELLOW), (C (Mix $col $YELLOW .4))) ([single[]]@(0, 1))), $mid)
    $core = FlamePath $x ($y + $w * .08) ($h * .4) ($w * .36)
    $coreCol = if ($Hot) { $WHITE } else { Mix $YELLOW $WHITE .6 }
    $g.FillPath((Brush $coreCol 235), $core)
}
# One tongue of the fire ring: a flame rotated to point away from the badge's center.
function Tongue($g, [double]$deg, [double]$len, [double]$w, [double[]]$col) {
    $path = FlamePath 0 ($BY + .78) $len $w
    $m = New-Object System.Drawing.Drawing2D.Matrix
    $m.RotateAt([single]$deg, (P 0 $BY))
    $path.Transform($m)
    $g.FillPath((VGrad (Bounds $path) @((C (Mix $col $YELLOW .45)), (C $col), (C (Mix $col $RED .6))) @(0, .5, 1)), $path)
    $g.DrawPath((Pen @(60, 14, 8) 220 2.2), $path)
}
function Spark($g, [double]$x, [double]$y, [double]$r, [double[]]$col, [int]$a = 235) {
    $c = P $x $y; $R = $r * $U; $k = $R * .22
    $pts = @(
        (New-Object System.Drawing.PointF $c.X, ([single]($c.Y - $R))), (New-Object System.Drawing.PointF ([single]($c.X + $k)), ([single]($c.Y - $k))),
        (New-Object System.Drawing.PointF ([single]($c.X + $R)), $c.Y), (New-Object System.Drawing.PointF ([single]($c.X + $k)), ([single]($c.Y + $k))),
        (New-Object System.Drawing.PointF $c.X, ([single]($c.Y + $R))), (New-Object System.Drawing.PointF ([single]($c.X - $k)), ([single]($c.Y + $k))),
        (New-Object System.Drawing.PointF ([single]($c.X - $R)), $c.Y), (New-Object System.Drawing.PointF ([single]($c.X - $k)), ([single]($c.Y - $k)))
    )
    $g.FillPolygon((Brush $col $a), [System.Drawing.PointF[]]$pts)
}

# A ring of flames around the badge: n pointed tips (one straight up), rounded valleys, taller on
# top, each tip bending up toward the top like rising fire. Mirror-symmetric.
# Spread: the flames fade out below the angle whose cosine is Spread (1 = top only, -1 or less =
# all around), so the early tiers have a crown of fire on top only.
function Aura($g, [int]$n, [double]$r0, [double]$amp, [double[]]$inner, [double[]]$outer, [double]$Spread = -2, [switch]$NoLine) {
    $pts = @()
    $steps = 720
    for ($i = 0; $i -lt $steps; $i++) {
        $th = -[math]::PI + 2 * [math]::PI * $i / $steps # 0 = straight up
        $wave = 1 - [math]::Abs([math]::Sin($n * $th / 2))
        $a = $amp * (.62 + .38 * [math]::Cos($th)) * [math]::Pow($wave, .9)
        if ($Spread -gt -1) { $a *= [math]::Pow([math]::Max(0, [math]::Min(1, ([math]::Cos($th) - $Spread) / (1 - $Spread))), .5) }
        $bent = $th * (1 - 1.1 * $a)
        $r = $r0 + $a
        $pts += P ([math]::Sin($bent) * $r) ($BY + .04 + [math]::Cos($bent) * $r)
    }
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $path.AddClosedCurve([System.Drawing.PointF[]]$pts, [single].3)
    $b = New-Object System.Drawing.Drawing2D.PathGradientBrush $path
    $b.CenterPoint = P 0 $BY
    $b.CenterColor = C $inner
    $b.SurroundColors = @(C $outer)
    $blend = New-Object System.Drawing.Drawing2D.Blend 4
    $blend.Factors = [single[]]@(0, .65, 1, 1); $blend.Positions = [single[]]@(0, .12, .3, 1)
    $b.Blend = $blend
    $g.FillPath($b, $path)
    if (-not $NoLine) { $g.DrawPath((Pen @(60, 14, 8) 220 2.2), $path) }
}


function Badge([int]$tier, [switch]$NoShadow) {
    $col = [double[]]$COLORS[$tier]
    $unranked = $tier -eq 0
    $bmp = New-Object System.Drawing.Bitmap $SIZE, $SIZE, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $g.CompositingQuality = 'HighQuality'

    # Soft shadow first, so it never darkens the fire.
    for ($k = 6; $k -ge 1 -and -not $NoShadow; $k--) {
        $g.FillPath((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(16, 0, 0, 0))), (Circle 0 ($BY - .04) (1.0 + $k * .018)))
    }
    # Fire behind the badge, one smooth, symmetric crown of flames rising toward the top (rotated
    # single flames would look like spiky leaves) that grows every tier, so each silhouette is a step up
    # from the last:
    # Sinner one small tongue on top, Damned three, Firebrand five, Pyromancer down the sides,
    # Hellknight a full ring with a hot inner layer, Archdemon taller, Hellborn the tallest.
    if ($tier -ge 1) {
        $spread = @{ 1 = .8; 2 = .42; 3 = -.05; 4 = -.6; 5 = -2; 6 = -2; 7 = -2 }[$tier]
        $amp = @{ 1 = .24; 2 = .28; 3 = .32; 4 = .36; 5 = .4; 6 = .48; 7 = .56 }[$tier]
        Aura $g 10 .88 $amp $YELLOW (Mix $col $RED .3) -Spread $spread
        if ($tier -ge 5) { Aura $g 10 .88 ($amp * .6) (Mix $YELLOW $WHITE .5) (Mix $col $YELLOW .45) -Spread $spread -NoLine }
    }
    # Shadow, outline, rim.
    $g.FillPath((Brush (Mix $col $BLACK .88)), (Circle 0 $BY 1.0))
    $rim = Circle 0 $BY .94
    if ($tier -ge 4) {
        # Molten rim: hot at the top, cooling to dark red below.
        $g.FillPath((VGrad (Bounds $rim) @((C (Mix $col $YELLOW .55)), (C $col), (C (Mix $col $RED .7)), (C @(70, 16, 10))) @(0, .35, .7, 1)), $rim)
    }
    else {
        # Dark iron with a warm sheen.
        $g.FillPath((VGrad (Bounds $rim) @((C (Mix @(120, 112, 110) $col .35)), (C @(62, 56, 56)), (C @(24, 20, 20))) @(0, .45, 1)), $rim)
    }
    # The pit: black at the edge, glowing from the depth (more each tier).
    $face = Circle 0 $BY .8
    $g.FillPath((Brush @(16, 10, 10)), $face)
    if (-not $unranked) { Glow $g 0 $BY .8 (Mix $col $RED .35) (50 + $tier * 14) }
    # The circles of hell: five rings, lit from the outside in, one more each tier (all at 7).
    $radii = @(.72, .6, .48, .36, .24)
    $lit = [math]::Min(5, [math]::Max(0, $tier - 2) + $(if ($tier -ge 1) { 1 } else { 0 }))
    if ($tier -ge 7) { $lit = 5 }
    for ($i = 0; $i -lt 5; $i++) {
        $ring = Circle 0 $BY $radii[$i]
        if ($i -lt $lit) { $g.DrawPath((Pen (Mix $col $YELLOW .25) 170 2.4), $ring) }
        else { $g.DrawPath((Pen @(70, 40, 34) 150 1.8), $ring) }
    }
    $g.DrawPath((Pen @(8, 4, 4) 220 3), $face)

    # The fire in the middle.
    $base = $BY - .4
    switch ($tier) {
        0 { }
        1 { Glow $g 0 $BY .3 $YELLOW 170; Spark $g 0 $BY .2 (Mix $YELLOW $WHITE .5) }
        2 {
            Glow $g 0 $BY .38 $col 200
            $coal = Circle 0 $BY .17
            $cb = New-Object System.Drawing.Drawing2D.PathGradientBrush $coal
            $cb.CenterColor = C (Mix $YELLOW $WHITE .4); $cb.SurroundColors = @(C (Mix $col $RED .5))
            $g.FillPath($cb, $coal); $g.DrawPath((Pen @(60, 14, 8) 220 2.2), $coal)
        }
        default {
            $h = @{ 3 = .6; 4 = .66; 5 = .72; 6 = .78; 7 = .84 }[$tier]
            $w = @{ 3 = .21; 4 = .23; 5 = .25; 6 = .27; 7 = .29 }[$tier]
            Glow $g 0 ($base + $h * .35) ($h * .75) $col 170
            Flame $g 0 $base $h $w $col -Hot:($tier -ge 7)
        }
    }
    # Embers (2+), more higher up; plain sparks around Hellborn.
    if ($tier -ge 2 -and -not $NoShadow) {
        $embers = @(@(-0.98, 0.62, .05), @(1.02, 0.4, .045), @(0.86, -0.95, .04))
        if ($tier -ge 4) { $embers += , @(-1.05, -0.62, .04) }
        foreach ($e in $embers) { Glow $g $e[0] $e[1] ($e[2] * 2.6) $col 150; $g.FillPath((Brush (Mix $YELLOW $WHITE .3)), (Circle $e[0] $e[1] $e[2])) }
    }
    if ($tier -ge 7 -and -not $NoShadow) {
        $sp = Mix $YELLOW $WHITE .5
        Spark $g -1.12 0.25 .1 $sp; Spark $g 1.12 -0.15 .09 $sp; Spark $g 0.7 1.02 .08 $sp
    }
    $g.Dispose()
    $bmp
}

# A locked tier: the badge's shape (no shadow) filled dark, with a smooth rim in a muted hint of
# its color (like the other sets' locked art).
$LOCKED_SCALE = .94
function TintAttrs([double[]]$rgb) {
    $m = New-Object System.Drawing.Imaging.ColorMatrix
    $m.Matrix00 = 0; $m.Matrix11 = 0; $m.Matrix22 = 0
    $m.Matrix40 = [single]($rgb[0] / 255); $m.Matrix41 = [single]($rgb[1] / 255); $m.Matrix42 = [single]($rgb[2] / 255)
    $a = New-Object System.Drawing.Imaging.ImageAttributes; $a.SetColorMatrix($m); $a
}
function Locked([int]$tier) {
    $art = Badge $tier -NoShadow
    $bmp = New-Object System.Drawing.Bitmap $SIZE, $SIZE, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'; $g.InterpolationMode = 'HighQualityBicubic'; $g.PixelOffsetMode = 'HighQuality'
    $w = $SIZE * $LOCKED_SCALE; $o = ($SIZE - $w) / 2
    $rimAttrs = TintAttrs (Mix ([double[]]$COLORS[$tier]) @(110, 104, 128) .5)
    for ($i = 0; $i -lt 24; $i++) {
        $a = 2 * [math]::PI * $i / 24
        $dest = New-Object System.Drawing.Rectangle ([int][math]::Round($o + [math]::Cos($a) * 7)), ([int][math]::Round($o + [math]::Sin($a) * 7)), ([int][math]::Round($w)), ([int][math]::Round($w))
        $g.DrawImage($art, $dest, 0, 0, $SIZE, $SIZE, [System.Drawing.GraphicsUnit]::Pixel, $rimAttrs)
    }
    $dest = New-Object System.Drawing.Rectangle ([int][math]::Round($o)), ([int][math]::Round($o)), ([int][math]::Round($w)), ([int][math]::Round($w))
    $g.DrawImage($art, $dest, 0, 0, $SIZE, $SIZE, [System.Drawing.GraphicsUnit]::Pixel, (TintAttrs @(22, 18, 26)))
    $g.Dispose(); $art.Dispose()
    $bmp
}

$sheet = $null
if ($Preview) {
    $sheet = New-Object System.Drawing.Bitmap (8 * 150 + 20), 340
    $sg = [System.Drawing.Graphics]::FromImage($sheet); $sg.Clear([System.Drawing.Color]::FromArgb(255, 30, 34, 52)); $sg.InterpolationMode = 'HighQualityBicubic'
}
for ($t = 0; $t -le 7; $t++) {
    $b = Badge $t
    $b.Save((Join-Path $OutDir "mastery-inferno-$t.png"), [System.Drawing.Imaging.ImageFormat]::Png)
    if ($sheet) { $sg.DrawImage($b, 10 + $t * 150, 10, 140, 140); $sg.DrawImage($b, 10 + $t * 150 + 50, 152, 34, 34) }
    $b.Dispose()
    if ($t -ge 1) {
        $l = Locked $t
        $l.Save((Join-Path $OutDir "mastery-inferno-$t-locked.png"), [System.Drawing.Imaging.ImageFormat]::Png)
        if ($sheet) { $sg.DrawImage($l, 10 + $t * 150, 195, 140, 140) }
        $l.Dispose()
    }
}
if ($sheet) { $sheet.Save($Preview, [System.Drawing.Imaging.ImageFormat]::Png); $sg.Dispose(); "preview: $Preview" }
"wrote mastery-inferno-0..7.png to $OutDir"
