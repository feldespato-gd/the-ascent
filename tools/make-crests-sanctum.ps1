param([string]$OutDir = "$PSScriptRoot\..\resources", [string]$Preview = "")
# Generates resources/mastery-sanctum-0.png ... -7.png: Sanctum's own mastery badges (one set per campaign;
# a campaign without its own borrows Altitude's). A flame-shaped badge going from dark stone to white,
# grey and white like Acropolis (grey bricks, grey spikes with light edges); each tier adds one thing:
#  1 Pilgrim: a small white flame lit inside (it grows every tier)   2 Acolyte: a Greek key band
#  3 Guardian: grey spikes along the lower sides   4 Priest: a ring behind   5 Archpriest: spikes
#  on the ring   6 Hierophant: an eye in the flame, a laurel   7 Oracle: white, wings, rays and
#  a glow
# Badges should be simple shapes, not objects.
# Same canvas and unit as the other sets (280x280, one unit = 100 px, center (140, 145)), so
# the game places them the same way. Also mastery-sanctum-1..7-locked.png.
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'

$COLORS = @(
    @(54, 54, 60), @(74, 74, 82), @(96, 96, 106), @(120, 120, 132),
    @(146, 146, 158), @(172, 172, 184), @(200, 200, 210), @(232, 234, 242)
)
$U = 100.0; $CX = 140.0; $CY = 145.0; $SIZE = 280
$LIGHT = @(215, 228, 255)

function C([double[]]$rgb, [int]$a = 255) { [System.Drawing.Color]::FromArgb($a, [int][math]::Round($rgb[0]), [int][math]::Round($rgb[1]), [int][math]::Round($rgb[2])) }
function Mix([double[]]$a, [double[]]$b, [double]$t) { @(($a[0] + ($b[0] - $a[0]) * $t), ($a[1] + ($b[1] - $a[1]) * $t), ($a[2] + ($b[2] - $a[2]) * $t)) }
$WHITE = @(255, 255, 255); $BLACK = @(0, 0, 0); $INK = @(8, 8, 12)
function P([double]$x, [double]$y) { New-Object System.Drawing.PointF ([single]($CX + $x * $U)), ([single]($CY - $y * $U)) }
function Poly([object[]]$pts) { $p = New-Object System.Drawing.Drawing2D.GraphicsPath; $p.AddPolygon([System.Drawing.PointF[]]$pts); $p }
function Circle([double]$x, [double]$y, [double]$r) {
    $c = P $x $y; $rp = $r * $U
    $e = New-Object System.Drawing.Drawing2D.GraphicsPath
    $e.AddEllipse([single]($c.X - $rp), [single]($c.Y - $rp), [single]($rp * 2), [single]($rp * 2)); $e
}
function Rect([double]$x0, [double]$y0, [double]$x1, [double]$y1) { Poly @((P $x0 $y0), (P $x1 $y0), (P $x1 $y1), (P $x0 $y1)) }
function Bounds($path) { $r = $path.GetBounds(); $r.Inflate(1, 1); $r }
function VGrad([System.Drawing.RectangleF]$r, $colors, [single[]]$stops) {
    $b = New-Object System.Drawing.Drawing2D.LinearGradientBrush ($r, $colors[0], $colors[-1], [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
    $blend = New-Object System.Drawing.Drawing2D.ColorBlend $colors.Count
    $blend.Colors = $colors; $blend.Positions = $stops
    $b.InterpolationColors = $blend; $b
}
function HGrad([System.Drawing.RectangleF]$r, $colors, [single[]]$stops) {
    $b = New-Object System.Drawing.Drawing2D.LinearGradientBrush ($r, $colors[0], $colors[-1], [System.Drawing.Drawing2D.LinearGradientMode]::Horizontal)
    $blend = New-Object System.Drawing.Drawing2D.ColorBlend $colors.Count
    $blend.Colors = $colors; $blend.Positions = $stops
    $b.InterpolationColors = $blend; $b
}
function Pen([double[]]$rgb, [int]$a, [double]$w) { $p = New-Object System.Drawing.Pen ((C $rgb $a), [single]$w); $p.LineJoin = 'Round'; $p.StartCap = 'Round'; $p.EndCap = 'Round'; $p }
function Brush([double[]]$rgb, [int]$a = 255) { New-Object System.Drawing.SolidBrush (C $rgb $a) }
function Glow($g, [double]$x, [double]$y, [double]$r, [double[]]$col, [int]$a) {
    $e = Circle $x $y $r
    $b = New-Object System.Drawing.Drawing2D.PathGradientBrush $e
    $b.CenterColor = C $col $a; $b.SurroundColors = @(C $col 0)
    $g.FillPath($b, $e)
}

# The badge: a symmetric flame, a round base and three tips (the middle one tallest). s = scale
# around (0, 0), dy = shift.
function BadgePath([double]$s, [double]$dy = 0) {
    $pt = { param([double]$x, [double]$y) P ($x * $s) ($y * $s + $dy) }
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddBezier((& $pt 0 1.12), (& $pt 0.1 0.86), (& $pt 0.16 0.62), (& $pt 0.22 0.46))
    $p.AddBezier((& $pt 0.22 0.46), (& $pt 0.34 0.56), (& $pt 0.44 0.64), (& $pt 0.5 0.8))
    $p.AddBezier((& $pt 0.5 0.8), (& $pt 0.66 0.4), (& $pt 0.8 0.0), (& $pt 0.7 -0.4))
    $p.AddBezier((& $pt 0.7 -0.4), (& $pt 0.6 -0.86), (& $pt 0.3 -1.06), (& $pt 0 -1.06))
    $p.AddBezier((& $pt 0 -1.06), (& $pt -0.3 -1.06), (& $pt -0.6 -0.86), (& $pt -0.7 -0.4))
    $p.AddBezier((& $pt -0.7 -0.4), (& $pt -0.8 0.0), (& $pt -0.66 0.4), (& $pt -0.5 0.8))
    $p.AddBezier((& $pt -0.5 0.8), (& $pt -0.44 0.64), (& $pt -0.34 0.56), (& $pt -0.22 0.46))
    $p.AddBezier((& $pt -0.22 0.46), (& $pt -0.16 0.62), (& $pt -0.1 0.86), (& $pt 0 1.12))
    $p.CloseFigure(); $p
}
# A simple white flame inside the badge, standing on (0, y).
function InnerFlame([double]$y, [double]$h, [double]$w) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddBezier((P 0 ($y + $h)), (P ($w * .3) ($y + $h * .6)), (P ($w * 1.1) ($y + $h * .4)), (P $w ($y + $w * .4)))
    $c = P 0 ($y + $w * .4); $r = $w * $U
    $p.AddArc([single]($c.X - $r), [single]($c.Y - $r), [single]($r * 2), [single]($r * 2), 0, 180)
    $p.AddBezier((P (-$w) ($y + $w * .4)), (P (-$w * 1.1) ($y + $h * .4)), (P (-$w * .3) ($y + $h * .6)), (P 0 ($y + $h)))
    $p.CloseFigure(); $p
}

# A pointed leaf at (x, y), turned by angle (degrees).
function Leaf($g, [double]$x, [double]$y, [double]$angle, [double]$len, [double]$w, [double[]]$col) {
    $c = P $x $y
    $state = $g.Save()
    $g.TranslateTransform($c.X, $c.Y); $g.RotateTransform([single](-$angle))
    $e = New-Object System.Drawing.Drawing2D.GraphicsPath
    $L = $len * $U; $W = $w * $U
    $e.AddBezier((New-Object System.Drawing.PointF ([single](-$L)), 0), (New-Object System.Drawing.PointF ([single](-$L * .3)), ([single](-$W * 1.3))), (New-Object System.Drawing.PointF ([single]($L * .4)), ([single](-$W * 1.2))), (New-Object System.Drawing.PointF ([single]$L), 0))
    $e.AddBezier((New-Object System.Drawing.PointF ([single]$L), 0), (New-Object System.Drawing.PointF ([single]($L * .4)), ([single]($W * 1.2))), (New-Object System.Drawing.PointF ([single](-$L * .3)), ([single]($W * 1.3))), (New-Object System.Drawing.PointF ([single](-$L)), 0))
    $e.CloseFigure()
    $g.FillPath((VGrad (Bounds $e) @((C (Mix $col $WHITE .5)), (C $col), (C (Mix $col $BLACK .4))) @(0, .5, 1)), $e)
    $g.DrawPath((Pen $INK 220 2), $e)
    $g.Restore($state)
}
function Badge([int]$tier, [switch]$NoShadow) {
    $col = [double[]]$COLORS[$tier]
    $unranked = $tier -eq 0
    $bmp = New-Object System.Drawing.Bitmap $SIZE, $SIZE, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $g.CompositingQuality = 'HighQuality'

    # Oracle (7): a white glow and soft rays behind.
    if ($tier -ge 7 -and -not $NoShadow) {
        Glow $g 0 0.05 1.4 $LIGHT 130
        for ($i = 0; $i -lt 14; $i++) {
            $a = 2 * [math]::PI * ($i + .5) / 14
            $ray = Poly @((P 0 0.05), (P ([math]::Cos($a - .07) * 1.42) (0.05 + [math]::Sin($a - .07) * 1.42)), (P ([math]::Cos($a + .07) * 1.42) (0.05 + [math]::Sin($a + .07) * 1.42)))
            $rb = New-Object System.Drawing.Drawing2D.PathGradientBrush $ray
            $rb.CenterPoint = P 0 0.05; $rb.CenterColor = C $WHITE 150; $rb.SurroundColors = @(C $LIGHT 0)
            $g.FillPath($rb, $ray)
        }
    }
    # Oracle (7): white wings spreading from behind the sides.
    if ($tier -ge 7) {
        foreach ($side in -1, 1) {
            foreach ($f in @(@(48, 1.0, .36, .085), @(30, 1.06, .38, .09), @(12, 1.08, .36, .085), @(-6, 1.04, .3, .075))) {
                $a = $f[0] * [math]::PI / 180
                $x = $side * [math]::Cos($a) * $f[1]; $y = 0.1 + [math]::Sin($a) * $f[1]
                $ang = if ($side -gt 0) { $f[0] } else { 180 - $f[0] }
                Leaf $g $x $y $ang $f[2] $f[3] @(225, 230, 242)
            }
        }
    }    # Archpriest (5+): spikes around the ring's upper half, like the level's spiked balls.
    if ($tier -ge 5) {
        for ($i = 0; $i -lt 9; $i++) {
            $a = [math]::PI * (.12 + .76 * $i / 8)
            $cx0 = 0; $cy0 = -0.05
            $tip = P ([math]::Cos($a) * 1.22) ($cy0 + [math]::Sin($a) * 1.22)
            $b1 = P ([math]::Cos($a - .09) * .96) ($cy0 + [math]::Sin($a - .09) * .96)
            $b2 = P ([math]::Cos($a + .09) * .96) ($cy0 + [math]::Sin($a + .09) * .96)
            $sp = Poly @($b1, $tip, $b2)
            $g.FillPath((Brush @(58, 58, 64)), $sp)
            $g.DrawPath((Pen (Mix $col $WHITE .55) 235 2.2), $sp)
        }
    }
    # Priest (4+): a ring behind the badge.
    if ($tier -ge 4) {
        $ring = Circle 0 -0.05 .98
        $g.DrawPath((Pen $INK 255 12), $ring)
        $g.DrawPath((Pen (Mix $col $WHITE .4) 255 6), $ring)
        $g.DrawPath((Pen $WHITE 120 1.6), (Circle 0 -0.05 1.0))
    }
    # Hierophant (6+): a silver laurel around the ring's lower half.
    if ($tier -ge 6) {
        $leafCol = @(190, 196, 210)
        foreach ($side in -1, 1) {
            for ($i = 0; $i -lt 6; $i++) {
                $deg = -96 + $i * 15
                $a = $deg * [math]::PI / 180
                $x = $side * [math]::Cos($a) * 1.16; $y = -0.05 + [math]::Sin($a) * 1.16
                $tang = $deg + 90
                $ang = if ($side -gt 0) { $tang } else { 180 - $tang }
                Leaf $g $x $y $ang .2 .07 $(if ($i % 2) { $leafCol } else { Mix $leafCol $WHITE .25 })
            }
        }
    }
    # Guardian (3+): grey spikes along the lower sides, light edges like the level's.
    if ($tier -ge 3) {
        foreach ($side in -1, 1) {
            foreach ($deg in 10, 32, 54, 76) {
                $a = $deg * [math]::PI / 180
                $bx = [math]::Cos($a) * .7; $by = -0.4 - [math]::Sin($a) * .62
                $nx = [math]::Cos($a); $ny = -[math]::Sin($a) * .9
                $nl = [math]::Sqrt($nx * $nx + $ny * $ny); $nx /= $nl; $ny /= $nl
                $tx = -$ny; $ty = $nx
                $spike = Poly @((P ($side * ($bx - $tx * .1)) ($by - $ty * .1)), (P ($side * ($bx + $nx * .26)) ($by + $ny * .26)), (P ($side * ($bx + $tx * .1)) ($by + $ty * .1)))
                $g.FillPath((Brush @(58, 58, 64)), $spike)
                $g.DrawPath((Pen (Mix $col $WHITE .55) 235 2.2), $spike)
            }
        }
    }

    # Shadow, outline, rim, face.
    for ($k = 6; $k -ge 1 -and -not $NoShadow; $k--) {
        $g.FillPath((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(16, 0, 0, 0))), (BadgePath (1.02 + $k * .018) -0.04))
    }
    # The rim is a stroke of even width along the outline (a scaled inner copy would make the band thin
    # between the tips at the top).
    # The rim: wide strokes clipped to the shape, so only their inner half shows (an even band
    # with sharp tips), then a thin outline. Unclipped, the outline would poke past every tip as a dark
    # point and the light rim would show in the gaps between the tips.
    $face = BadgePath 1.03
    $sharp = { param($pen) $pen.LineJoin = 'MiterClipped'; $pen.MiterLimit = 8; $pen }
    # The outline goes behind the fill, so only its outer half shows (drawn on top, its inner half
    # would make a dark wedge inside every tip).
    $g.DrawPath((Pen $INK 255 11), $face)
    $faceCols = if ($unranked) { @((C (Mix $col $BLACK .2)), (C (Mix $col $BLACK .35)), (C (Mix $col $BLACK .5))) } else { @((C (Mix $col $BLACK .15)), (C (Mix $col $BLACK .4)), (C (Mix $col $BLACK .7))) }
    $g.FillPath((VGrad (Bounds $face) $faceCols @(0, .5, 1)), $face)

    $state = $g.Save(); $g.SetClip($face)
    # Stone bricks, faint, like the level's walls.
    $joint = Pen $INK 70 1.6
    $row = 0
    for ($y = -1.0; $y -lt 1.1; $y += .2) {
        $g.DrawLine($joint, (P -0.8 $y), (P 0.8 $y))
        $off = if ($row % 2) { .15 } else { 0 }
        for ($x = -0.8 + $off; $x -lt 0.8; $x += .3) { $g.DrawLine($joint, (P $x $y), (P $x ($y + .2))) }
        $row++
    }
    # Acolyte (2+): a Greek key band across the lower part.
    if ($tier -ge 2) {
        $band = Rect -0.8 -0.7 0.8 -0.52
        $g.FillPath((Brush (Mix $col $BLACK .75) 230), $band)
        $g.DrawLine((Pen (Mix $col $WHITE .4) 200 1.8), (P -0.8 -0.52), (P 0.8 -0.52))
        $g.DrawLine((Pen (Mix $col $WHITE .4) 200 1.8), (P -0.8 -0.7), (P 0.8 -0.7))
        $kp = Pen (Mix $col $WHITE .6) 235 2.4
        $kp.StartCap = 'Flat'; $kp.EndCap = 'Flat'; $kp.LineJoin = 'Miter'
        for ($x = -0.81; $x -lt 0.8; $x += .18) {
            $pts = @((P $x -0.67), (P $x -0.56), (P ($x + .13) -0.56), (P ($x + .13) -0.64), (P ($x + .05) -0.64), (P ($x + .05) -0.6), (P ($x + .09) -0.6))
            $g.DrawLines($kp, [System.Drawing.PointF[]]$pts)
            $g.DrawLine($kp, (P $x -0.67), (P ($x + .18) -0.67))
        }
    }
    # The flame within (1+): the badge's own three-tipped shape in white, growing each tier.
    if ($tier -ge 1) {
        $fsc = @{ 1 = .26; 2 = .32; 3 = .37; 4 = .42; 5 = .47; 6 = .52; 7 = .57 }[$tier]
        $fy = -0.32 + $fsc * .7
        if ($tier -ge 2) { $fy = -0.2 + $fsc * .6 }
        $fl = BadgePath $fsc $fy
        if (-not $NoShadow) { Glow $g 0 $fy ($fsc * 1.5) $LIGHT 150 }
        $g.FillPath((VGrad (Bounds $fl) @((C $WHITE), (C $LIGHT), (C (Mix $LIGHT @(130, 138, 160) .5))) @(0, .55, 1)), $fl)
        $g.DrawPath((Pen @(30, 32, 44) 200 2.2), $fl)
        $core = BadgePath ($fsc * .55) ($fy - $fsc * .3)
        $g.FillPath((Brush $WHITE 240), $core)
        # Hierophant (6+): an eye in the flame.
        if ($tier -ge 6) {
            $ey = $fy - $fsc * .2
            $eye = New-Object System.Drawing.Drawing2D.GraphicsPath
            $eye.AddBezier((P -0.16 $ey), (P -0.07 ($ey + .09)), (P 0.07 ($ey + .09)), (P 0.16 $ey))
            $eye.AddBezier((P 0.16 $ey), (P 0.07 ($ey - .09)), (P -0.07 ($ey - .09)), (P -0.16 $ey))
            $eye.CloseFigure()
            $g.FillPath((Brush $WHITE), $eye)
            $g.DrawPath((Pen @(30, 32, 44) 240 2.4), $eye)
            $g.FillPath((Brush @(30, 34, 52)), (Circle 0 $ey .048))
            $g.FillPath((Brush $WHITE), (Circle -0.015 ($ey + .017) .015))
        }
    }    # Gloss on the upper face.
    if (-not $unranked) {
        $gloss = New-Object System.Drawing.Drawing2D.LinearGradientBrush ((P 0 1.0), (P 0 0.1), [System.Drawing.Color]::FromArgb(60, 255, 255, 255), [System.Drawing.Color]::FromArgb(0, 255, 255, 255))
        $gr = New-Object System.Drawing.RectangleF 0, ([single]((P 0 1.0).Y)), $SIZE, ([single](.9 * $U))
        $g.FillRectangle($gloss, $gr)
    }
    $g.DrawPath((& $sharp (Pen $INK 170 29)), $face)
    $rp = & $sharp (Pen $col 255 25)
    $rp.Brush = VGrad (Bounds $face) @((C (Mix $col $WHITE .45)), (C (Mix $col $WHITE .15)), (C (Mix $col $BLACK .35))) @(0, .45, 1)
    $g.DrawPath($rp, $face)
    $g.Restore($state)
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
    $b.Save((Join-Path $OutDir "mastery-sanctum-$t.png"), [System.Drawing.Imaging.ImageFormat]::Png)
    if ($sheet) { $sg.DrawImage($b, 10 + $t * 150, 10, 140, 140); $sg.DrawImage($b, 10 + $t * 150 + 50, 152, 34, 34) }
    $b.Dispose()
    if ($t -ge 1) {
        $l = Locked $t
        $l.Save((Join-Path $OutDir "mastery-sanctum-$t-locked.png"), [System.Drawing.Imaging.ImageFormat]::Png)
        if ($sheet) { $sg.DrawImage($l, 10 + $t * 150, 195, 140, 140) }
        $l.Dispose()
    }
}
if ($sheet) { $sheet.Save($Preview, [System.Drawing.Imaging.ImageFormat]::Png); $sg.Dispose(); "preview: $Preview" }
"wrote mastery-sanctum-0..7.png to $OutDir"
