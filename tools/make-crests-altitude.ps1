param([string]$OutDir = "$PSScriptRoot\..\resources", [string]$Preview = "")
# Generates resources/mastery-altitude-0.png ... -7.png: Altitude's own mastery badges (one set per campaign;
# a campaign without its own borrows Altitude's). A shield with a mountain-ridge top going from dark rock to a
# vivid violet, the climb told by the tier names; each tier adds one thing:
#  1 Hiker: a snow cap, a contour line, a gem at the bottom   2 Trekker: corner gems
#  3 Pathfinder: ribbon tails (one more contour line each, up to three)   4 Alpinist: two smaller peaks at the sides
#  5 Stormrider: storm clouds behind and a lightning bolt   6 Summiteer: a star on the summit
#  7 Skyborn: above the storm: wings, rays and a glow instead of the clouds
# Badges should be simple shapes, not objects. Same canvas and unit as the other sets
# (280x280, one unit = 100 px, center (140, 145)). Also mastery-altitude-1..7-locked.png.
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'

$COLORS = @(
    @(60, 56, 72), @(76, 66, 100), @(90, 74, 132), @(104, 80, 164),
    @(120, 86, 196), @(136, 92, 224), @(152, 98, 244), @(170, 104, 255)
)
$U = 100.0; $CX = 140.0; $CY = 145.0; $SIZE = 280
$LIGHT = @(205, 180, 255)
$SNOW = @(232, 228, 252)

function C([double[]]$rgb, [int]$a = 255) { [System.Drawing.Color]::FromArgb($a, [int][math]::Round($rgb[0]), [int][math]::Round($rgb[1]), [int][math]::Round($rgb[2])) }
function Mix([double[]]$a, [double[]]$b, [double]$t) { @(($a[0] + ($b[0] - $a[0]) * $t), ($a[1] + ($b[1] - $a[1]) * $t), ($a[2] + ($b[2] - $a[2]) * $t)) }
$WHITE = @(255, 255, 255); $BLACK = @(0, 0, 0); $INK = @(10, 8, 16)
function P([double]$x, [double]$y) { New-Object System.Drawing.PointF ([single]($CX + $x * $U)), ([single]($CY - $y * $U)) }
function Poly([object[]]$pts) { $p = New-Object System.Drawing.Drawing2D.GraphicsPath; $p.AddPolygon([System.Drawing.PointF[]]$pts); $p }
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
function Pen([double[]]$rgb, [int]$a, [double]$w) { $p = New-Object System.Drawing.Pen ((C $rgb $a), [single]$w); $p.LineJoin = 'Round'; $p.StartCap = 'Round'; $p.EndCap = 'Round'; $p }
function Sharp($pen) { $pen.LineJoin = 'MiterClipped'; $pen.MiterLimit = 8; $pen }
function Brush([double[]]$rgb, [int]$a = 255) { New-Object System.Drawing.SolidBrush (C $rgb $a) }
function Glow($g, [double]$x, [double]$y, [double]$r, [double[]]$col, [int]$a) {
    $e = Circle $x $y $r
    $b = New-Object System.Drawing.Drawing2D.PathGradientBrush $e
    $b.CenterColor = C $col $a; $b.SurroundColors = @(C $col 0)
    $g.FillPath($b, $e)
}

# The badge: a shield whose top edge is a mountain ridge (a summit with a shoulder on each slope).
function PeakPath([double]$s = 1, [double]$dy = 0) {
    $pt = { param([double]$x, [double]$y) P ($x * $s) ($y * $s + $dy) }
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddLines([System.Drawing.PointF[]]@((& $pt 0 1.12), (& $pt 0.36 0.56), (& $pt 0.48 0.68), (& $pt 0.8 0.42), (& $pt 0.8 -0.3)))
    $p.AddBezier((& $pt 0.8 -0.3), (& $pt 0.8 -0.72), (& $pt 0.42 -0.94), (& $pt 0 -1.08))
    $p.AddBezier((& $pt 0 -1.08), (& $pt -0.42 -0.94), (& $pt -0.8 -0.72), (& $pt -0.8 -0.3))
    $p.AddLines([System.Drawing.PointF[]]@((& $pt -0.8 -0.3), (& $pt -0.8 0.42), (& $pt -0.48 0.68), (& $pt -0.36 0.56), (& $pt 0 1.12)))
    $p.CloseFigure(); $p
}
# A smaller peak at one side, behind the badge (Alpinist).
function SidePath([int]$side) {
    $s = [double]$side
    Poly @((P ($s * 1.04) 0.7), (P ($s * 1.38) -0.24), (P ($s * 0.5) -0.24))
}
# A contour line echoing the badge's ridge (summit, notch, shoulder, corner), summit at (0, y).
function RidgePoints([double]$y, [double]$w, [double]$h) {
    $n = @(@(-1, -1), @(-0.6, -0.63), @(-0.45, -0.8), @(0, 0), @(0.45, -0.8), @(0.6, -0.63), @(1, -1))
    [System.Drawing.PointF[]]($n | ForEach-Object { P ($_[0] * $w) ($y + $_[1] * $h) })
}
# A small cut gem (a diamond) at (x, y).
function Gem($g, [double]$x, [double]$y, [double]$w, [double]$h, [double[]]$col) {
    $d = Poly @((P $x ($y + $h)), (P ($x + $w) $y), (P $x ($y - $h)), (P ($x - $w) $y))
    $g.DrawPath((Sharp (Pen $INK 255 6)), $d)
    $g.FillPath((VGrad (Bounds $d) @((C (Mix $col $WHITE .7)), (C $col), (C (Mix $col $BLACK .45))) @(0, .5, 1)), $d)
    $hl = Poly @((P $x ($y + $h * .75)), (P ($x + $w * .45) ($y + $h * .1)), (P $x ($y + $h * .05)), (P ($x - $w * .45) ($y + $h * .1)))
    $g.FillPath((Brush $WHITE 150), $hl)
}
# A four-pointed star.
function Star([double]$x, [double]$y, [double]$r) {
    $pts = @()
    for ($i = 0; $i -lt 8; $i++) {
        $a = [math]::PI / 2 + [math]::PI * $i / 4
        $rr = if ($i % 2) { $r * .26 } else { $r }
        $pts += P ($x + [math]::Cos($a) * $rr) ($y + [math]::Sin($a) * $rr)
    }
    Poly $pts
}
# A pointed feather at (x, y), turned by angle (degrees).
function Leaf($g, [double]$x, [double]$y, [double]$angle, [double]$len, [double]$w, [double[]]$col) {
    $c = P $x $y
    $state = $g.Save()
    $g.TranslateTransform($c.X, $c.Y); $g.RotateTransform([single](-$angle))
    $e = New-Object System.Drawing.Drawing2D.GraphicsPath
    $L = $len * $U; $W = $w * $U
    $e.AddBezier((New-Object System.Drawing.PointF ([single](-$L)), 0), (New-Object System.Drawing.PointF ([single](-$L * .3)), ([single](-$W * 1.3))), (New-Object System.Drawing.PointF ([single]($L * .4)), ([single](-$W * 1.2))), (New-Object System.Drawing.PointF ([single]$L), 0))
    $e.AddBezier((New-Object System.Drawing.PointF ([single]$L), 0), (New-Object System.Drawing.PointF ([single]($L * .4)), ([single]($W * 1.2))), (New-Object System.Drawing.PointF ([single](-$L * .3)), ([single]($W * 1.3))), (New-Object System.Drawing.PointF ([single](-$L)), 0))
    $e.CloseFigure()
    $g.FillPath((VGrad (Bounds $e) @((C (Mix $col $WHITE .5)), (C $col), (C (Mix $col $BLACK .35))) @(0, .5, 1)), $e)
    $g.DrawPath((Pen $INK 220 2), $e)
    $g.Restore($state)
}function Cloud($g, [double]$x, [double]$y, [double]$s) {
    $c = New-Object System.Drawing.Drawing2D.GraphicsPath
    $c.FillMode = 'Winding'
    foreach ($b in @(@(-0.2, -0.02, .15), @(0, 0.06, .2), @(0.2, -0.01, .15), @(0.06, -0.08, .14), @(-0.1, -0.08, .13))) {
        $e = Circle ($x + $b[0] * $s) ($y + $b[1] * $s) ($b[2] * $s)
        $c.AddPath($e, $false)
    }
    $g.DrawPath((Pen $INK 255 7), $c)
    $g.FillPath((VGrad (Bounds $c) @((C @(112, 102, 140)), (C @(60, 54, 82)), (C @(34, 30, 48))) @(0, .5, 1)), $c)
}

function Badge([int]$tier, [switch]$NoShadow) {
    $col = [double[]]$COLORS[$tier]
    $unranked = $tier -eq 0
    $bmp = New-Object System.Drawing.Bitmap $SIZE, $SIZE, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $g.CompositingQuality = 'HighQuality'

    # Skyborn (7): a glow, soft rays and wings: above the storm.
    if ($tier -ge 7) {
        if (-not $NoShadow) {
            Glow $g 0 0.3 1.4 $LIGHT 130
            for ($i = 0; $i -lt 14; $i++) {
                $a = 2 * [math]::PI * ($i + .5) / 14
                $ray = Poly @((P 0 0.3), (P ([math]::Cos($a - .07) * 1.42) (0.3 + [math]::Sin($a - .07) * 1.42)), (P ([math]::Cos($a + .07) * 1.42) (0.3 + [math]::Sin($a + .07) * 1.42)))
                $rb = New-Object System.Drawing.Drawing2D.PathGradientBrush $ray
                $rb.CenterPoint = P 0 0.3; $rb.CenterColor = C $WHITE 150; $rb.SurroundColors = @(C $LIGHT 0)
                $g.FillPath($rb, $ray)
            }
        }
        foreach ($side in -1, 1) {
            foreach ($f in @(@(52, .86, .32, .08), @(34, .96, .36, .09), @(16, 1.0, .34, .085), @(-2, .98, .28, .075))) {
                $a = $f[0] * [math]::PI / 180
                $x = $side * [math]::Cos($a) * $f[1]; $y = 0.55 + [math]::Sin($a) * $f[1]
                $ang = if ($side -gt 0) { $f[0] } else { 180 - $f[0] }
                Leaf $g $x $y $ang $f[2] $f[3] @(196, 168, 252)
            }
        }
    }
    # Stormrider, Summiteer (5-6): storm clouds behind the shoulders, a bolt striking down.
    if ($tier -ge 5 -and $tier -le 6) {
        Cloud $g -0.94 1.02 1.15
        Cloud $g 0.98 0.94 .95
    }
    # Alpinist (4+): two smaller peaks at the sides.
    if ($tier -ge 4) {
        $sc = Mix $col $BLACK .25
        foreach ($side in -1, 1) {
            $sp = SidePath $side
            $g.DrawPath((Sharp (Pen $INK 255 8)), $sp)
            $g.FillPath((VGrad (Bounds $sp) @((C (Mix $sc $BLACK .1)), (C (Mix $sc $BLACK .45)), (C (Mix $sc $BLACK .75))) @(0, .4, 1)), $sp)
            $state = $g.Save(); $g.SetClip($sp)
            $s = [double]$side
            $cap = Poly @((P ($s * 0.5) 1), (P ($s * 1.4) 1), (P ($s * 1.4) 0.42), (P ($s * 1.16) 0.46), (P ($s * 1.08) 0.38), (P ($s * 0.98) 0.48), (P ($s * 0.86) 0.36), (P ($s * 0.5) 0.42))
            $g.FillPath((Brush (Mix $SNOW $col .25)), $cap)
            $g.DrawPath((Sharp (Pen (Mix $col $WHITE .4) 255 5)), $sp)
            $g.Restore($state)
        }
    }

    # Stormrider, Summiteer (5-6): the bolt from the left cloud strikes the side peak.
    if ($tier -ge 5 -and $tier -le 6) {
        $bolt = Poly @((P -1.0 0.92), (P -1.14 0.62), (P -1.05 0.62), (P -1.2 0.28), (P -0.96 0.7), (P -1.05 0.7), (P -0.9 0.92))
        if (-not $NoShadow) { Glow $g -1.06 0.6 .4 $LIGHT 120 }
        $g.DrawPath((Sharp (Pen $INK 255 5)), $bolt)
        $g.FillPath((VGrad (Bounds $bolt) @((C $WHITE), (C $LIGHT)) ([single[]]@(0, 1))), $bolt)
    }

    # Pathfinder (3+): two ribbon tails hanging behind the bottom.
    if ($tier -ge 3) {
        $rib = Mix $col $BLACK .15
        foreach ($side in -1, 1) {
            $s = [double]$side
            $tail = Poly @((P ($s * 0.18) -0.62), (P ($s * 0.66) -0.6), (P ($s * 0.86) -1.24), (P ($s * 0.68) -1.1), (P ($s * 0.5) -1.28), (P ($s * 0.3) -0.98))
            $g.DrawPath((Sharp (Pen $INK 255 6)), $tail)
            $g.FillPath((VGrad (Bounds $tail) @((C (Mix $rib $WHITE .25)), (C $rib), (C (Mix $rib $BLACK .45))) @(0, .5, 1)), $tail)
            $g.DrawLine((Pen (Mix $col $WHITE .55) 200 2.4), (P ($s * 0.5) -0.66), (P ($s * 0.66) -1.12))
        }
    }

    # Shadow, outline, face.
    for ($k = 6; $k -ge 1 -and -not $NoShadow; $k--) {
        $g.FillPath((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(16, 0, 0, 0))), (PeakPath (1.02 + $k * .018) -0.04))
    }
    $face = PeakPath
    $g.DrawPath((Pen $INK 255 11), $face)
    $faceCols = if ($unranked) { @((C (Mix $col $BLACK .15)), (C (Mix $col $BLACK .35)), (C (Mix $col $BLACK .55))) } else { @((C (Mix $col $BLACK .1)), (C (Mix $col $BLACK .4)), (C (Mix $col $BLACK .72))) }
    $g.FillPath((VGrad (Bounds $face) $faceCols @(0, .5, 1)), $face)

    $state = $g.Save(); $g.SetClip($face)
    # The shaded side: right of the ridge.
    $shade = Poly @((P 0 1.2), (P 1.2 1.2), (P 1.2 -1.2), (P 0 -1.2))
    $g.FillPath((Brush $INK 70), $shade)
    $g.DrawLine((Pen $INK 90 2), (P 0 1.12), (P 0 -1.08))
    # Contour lines echoing the ridge, like a topographic map: one at Hiker, two at Trekker, three
    # from Pathfinder, from the top down.
    if ($tier -ge 1) {
        $n = [math]::Min($tier, 3)
        $lc = Mix $col $WHITE .55
        foreach ($k in 0..($n - 1)) {
            $pts = RidgePoints (0.34 - $k * .3) (.5 - $k * .04) .3
            $g.DrawLines((Sharp (Pen $INK 200 8)), $pts)
            $g.DrawLines((Sharp (Pen $lc 235 3.6)), $pts)
        }
    }
    # Gloss on the upper face.
    if (-not $unranked) {
        $gloss = New-Object System.Drawing.Drawing2D.LinearGradientBrush ((P 0 1.12), (P 0 0.1), [System.Drawing.Color]::FromArgb(55, 255, 255, 255), [System.Drawing.Color]::FromArgb(0, 255, 255, 255))
        $gr = New-Object System.Drawing.RectangleF 0, ([single]((P 0 1.12).Y)), $SIZE, ([single](1.0 * $U))
        $g.FillRectangle($gloss, $gr)
    }
    # The rim: wide strokes clipped to the shape (only their inner half shows: an even band, sharp tips).
    $g.DrawPath((Sharp (Pen $INK 170 27)), $face)
    $rp = Sharp (Pen $col 255 23)
    $rp.Brush = VGrad (Bounds $face) @((C (Mix $col $WHITE .5)), (C (Mix $col $WHITE .15)), (C (Mix $col $BLACK .35))) @(0, .45, 1)
    $g.DrawPath($rp, $face)
    # A snow cap from Hiker, lower each tier, painted over the rim (the summit is too narrow for both).
    if ($tier -ge 1) {
        $ys = 1.12 - @{ 1 = .3; 2 = .36; 3 = .41; 4 = .45; 5 = .49; 6 = .53; 7 = .57 }[$tier]
        $cap = Poly @((P -1 1.3), (P 1 1.3), (P 1 ($ys + .02)), (P 0.32 ($ys + .06)), (P 0.2 ($ys - .06)), (P 0.08 ($ys + .02)), (P -0.04 ($ys - .1)), (P -0.16 ($ys + .03)), (P -0.28 ($ys - .05)), (P -1 ($ys + .04)))
        $g.FillPath((VGrad (Bounds $cap) @((C $WHITE), (C $SNOW), (C (Mix $SNOW $col .35))) @(0, .6, 1)), $cap)
        $g.SetClip($cap, 'Intersect')
        $g.FillPath((Brush $INK 55), $shade)
        $g.Restore($state); $state = $g.Save(); $g.SetClip($face)
    }
    $g.Restore($state)

    # Summiteer (6+): a star shining on the summit.
    if ($tier -ge 6) {
        $r = if ($tier -ge 7) { .3 } else { .25 }
        if (-not $NoShadow) { Glow $g 0 1.12 ($r * 1.8) $LIGHT 170 }
        $st = Star 0 1.12 $r
        $g.DrawPath((Sharp (Pen $INK 255 5)), $st)
        $g.FillPath((VGrad (Bounds $st) @((C $WHITE), (C $LIGHT), (C (Mix $LIGHT $col .5))) @(0, .5, 1)), $st)
    }
    # Hiker (1+): a gem at the bottom point. Trekker (2+): gems on the two upper corners.
    if ($tier -ge 1) { Gem $g 0 -1.08 .13 .17 (Mix $col $LIGHT .4) }
    if ($tier -ge 2) { foreach ($s in -1, 1) { Gem $g ($s * 0.8) 0.42 .1 .13 (Mix $col $LIGHT .4) } }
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
    $b.Save((Join-Path $OutDir "mastery-altitude-$t.png"), [System.Drawing.Imaging.ImageFormat]::Png)
    if ($sheet) { $sg.DrawImage($b, 10 + $t * 150, 10, 140, 140); $sg.DrawImage($b, 10 + $t * 150 + 50, 152, 34, 34) }
    $b.Dispose()
    if ($t -ge 1) {
        $l = Locked $t
        $l.Save((Join-Path $OutDir "mastery-altitude-$t-locked.png"), [System.Drawing.Imaging.ImageFormat]::Png)
        if ($sheet) { $sg.DrawImage($l, 10 + $t * 150, 195, 140, 140) }
        $l.Dispose()
    }
}
if ($sheet) { $sheet.Save($Preview, [System.Drawing.Imaging.ImageFormat]::Png); $sg.Dispose(); "preview: $Preview" }
"wrote mastery-altitude-0..7.png to $OutDir"
