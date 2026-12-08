param([string]$OutDir = "$PSScriptRoot\..\resources", [string]$Preview = "")
# Generates resources/mastery-breakpoint-0.png ... -7.png: Breakpoint's own mastery badges (one set per campaign;
# a campaign without its own borrows Altitude's). A jet-shaped arrowhead pointing up, a flight going
# faster and faster with the tier names:
#  1 Cadet: runway lights   2 Wingman: wings   3 Pilot: an engine flame
#  4 Ace: contrails     5 Hotshot: a vapor cone
#  6 Voyager: an orbit ring   7 Starchaser: light streaks and a white-hot glow
# Steel grey through Breakpoint's blues to cyan and white. Same canvas and unit as the other
# sets (280x280, one unit = 100 px, center (140, 145)), so the game places them the same way.
# Also mastery-breakpoint-1..7-locked.png (see Locked).
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'

$COLORS = @(
    @(72, 76, 88), @(150, 160, 176), @(125, 150, 200), @(95, 145, 240),
    @(70, 160, 255), @(70, 190, 255), @(95, 215, 255), @(185, 240, 255)
)
$U = 100.0; $CX = 140.0; $CY = 145.0; $SIZE = 280
$ORANGE = @(255, 160, 60)

function C([double[]]$rgb, [int]$a = 255) { [System.Drawing.Color]::FromArgb($a, [int][math]::Round($rgb[0]), [int][math]::Round($rgb[1]), [int][math]::Round($rgb[2])) }
function Mix([double[]]$a, [double[]]$b, [double]$t) { @(($a[0] + ($b[0] - $a[0]) * $t), ($a[1] + ($b[1] - $a[1]) * $t), ($a[2] + ($b[2] - $a[2]) * $t)) }
$WHITE = @(255, 255, 255); $BLACK = @(0, 0, 0); $NAVY = @(10, 22, 60)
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
function Brush([double[]]$rgb, [int]$a = 255) { New-Object System.Drawing.SolidBrush (C $rgb $a) }
function Glow($g, [double]$x, [double]$y, [double]$r, [double[]]$col, [int]$a) {
    $e = Circle $x $y $r
    $b = New-Object System.Drawing.Drawing2D.PathGradientBrush $e
    $b.CenterColor = C $col $a; $b.SurroundColors = @(C $col 0)
    $g.FillPath($b, $e)
}

# The arrowhead: a sharp nose, slightly bulging sides, a notched tail. s = scale, dy = shift.
function JetPath([double]$s, [double]$dy = 0) {
    $pt = { param([double]$x, [double]$y) P ($x * $s) ($y * $s + $dy) }
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddBezier((& $pt 0 1.05), (& $pt 0.2 0.6), (& $pt 0.58 -0.2), (& $pt 0.66 -0.8))
    $p.AddLine((& $pt 0.66 -0.8), (& $pt 0 -0.52))
    $p.AddLine((& $pt 0 -0.52), (& $pt -0.66 -0.8))
    $p.AddBezier((& $pt -0.66 -0.8), (& $pt -0.58 -0.2), (& $pt -0.2 0.6), (& $pt 0 1.05))
    $p.CloseFigure(); $p
}
# A swept wing on one side.
function WingPath([double]$side) {
    $s = $side
    Poly @((P ($s * .28) 0.1), (P ($s * 1.18) -0.5), (P ($s * 1.12) -0.72), (P ($s * .42) -0.5))
}
# An arc convex toward the top, centered on x = 0, at height y, half-width w, bulge h.
function ArcPath([double]$y, [double]$w, [double]$h) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddBezier((P (-$w) ($y - $h)), (P (-$w * .45) ($y + $h * .35)), (P ($w * .45) ($y + $h * .35)), (P $w ($y - $h))); $p
}

function Badge([int]$tier, [switch]$NoShadow) {
    $col = [double[]]$COLORS[$tier]
    $unranked = $tier -eq 0
    $ink = Mix $col $NAVY .85
    $bmp = New-Object System.Drawing.Bitmap $SIZE, $SIZE, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $g.CompositingQuality = 'HighQuality'

    # Light streaks (7): thin lines rushing down past the jet, a white-hot glow behind it.
    if ($tier -ge 7) {
        if (-not $NoShadow) {
            Glow $g 0 0.05 1.05 (Mix $col $WHITE .5) 120
            foreach ($st in @(@(-1.2, .9, .7), @(-0.95, .3, .9), @(-1.3, -.2, .6), @(1.22, .75, .75), @(0.98, .15, .95), @(1.3, -.35, .6), @(-0.75, -.95, .5), @(0.8, -1.0, .45))) {
                $x = $st[0]; $y = $st[1]; $len = $st[2]
                $pen = New-Object System.Drawing.Pen ((C $WHITE 200), [single]3)
                $pen.StartCap = 'Round'; $pen.EndCap = 'Round'
                $lb = New-Object System.Drawing.Drawing2D.LinearGradientBrush ((P $x $y), (P $x ($y - $len)), (C $WHITE 230), (C $col 0))
                $pen.Brush = $lb
                $g.DrawLine($pen, (P $x $y), (P $x ($y - $len)))
            }
        }
    }
    # Orbit ring, back half (6+): a tilted ellipse around the jet.
    $orbit = $null
    if ($tier -ge 6) {
        $orbit = New-Object System.Drawing.Drawing2D.GraphicsPath
        $oc = P 0 -0.05
        $orbit.AddEllipse([single]($oc.X - 1.3 * $U), [single]($oc.Y - .38 * $U), [single](2.6 * $U), [single](.76 * $U))
        $m = New-Object System.Drawing.Drawing2D.Matrix; $m.RotateAt([single]-18, $oc); $orbit.Transform($m)
        $g.DrawPath((Pen $ink 230 9), $orbit)
        $g.DrawPath((Pen (Mix $col $WHITE .45) 255 5), $orbit)
    }
    # Contrails (4+): from the wingtips, fading down.
    if ($tier -ge 4) {
        foreach ($side in -1, 1) {
            $s = [double]$side
            $trail = Poly @((P ($s * 1.06) -0.66), (P ($s * 1.2) -0.62), (P ($s * 1.1) -1.36), (P ($s * 1.02) -1.36))
            $tb = New-Object System.Drawing.Drawing2D.LinearGradientBrush ((P 0 -0.6), (P 0 -1.37), (C $WHITE 235), (C $WHITE 0))
            $g.FillPath($tb, $trail)
        }
    }
    # Wings (2+).
    if ($tier -ge 2) {
        foreach ($side in -1, 1) {
            $w = WingPath $side
            $g.FillPath((VGrad (Bounds $w) @((C (Mix $col $WHITE .35)), (C (Mix $col $BLACK .35))) ([single[]]@(0, 1))), $w)
            $g.DrawPath((Pen $ink 240 3), $w)
            # A stripe along the wing in Breakpoint's orange.
            $g.DrawLine((Pen (Mix $ORANGE $col $(if ($unranked) { .8 } else { 0 })) 230 3.2), (P ($side * .5) -0.22), (P ($side * 1.06) -0.55))
        }
    }
    # Vapor cone (5+): a white shell flaring back from the nose, fading toward the tail.
    if ($tier -ge 5) {
        $cone = New-Object System.Drawing.Drawing2D.GraphicsPath
        # A cone: pointed at the nose, its sides almost straight, a thin bright leading edge.
        $cone.AddBezier((P -1.08 -0.7), (P -0.7 0.0), (P -0.2 0.95), (P 0 1.26))
        $cone.AddBezier((P 0 1.26), (P 0.2 0.95), (P 0.7 0.0), (P 1.08 -0.7))
        $cone.AddLine((P 1.08 -0.7), (P 0.86 -0.7))
        $cone.AddBezier((P 0.86 -0.7), (P 0.55 -0.05), (P 0.16 0.8), (P 0 1.1))
        $cone.AddBezier((P 0 1.1), (P -0.16 0.8), (P -0.55 -0.05), (P -0.86 -0.7))
        $cone.CloseFigure()
        $cb = New-Object System.Drawing.Drawing2D.LinearGradientBrush ((P 0 1.28), (P 0 -0.72), (C $WHITE 170), (C $WHITE 0))
        $g.FillPath($cb, $cone)
        $edge = New-Object System.Drawing.Drawing2D.GraphicsPath
        $edge.AddBezier((P -1.08 -0.7), (P -0.7 0.0), (P -0.2 0.95), (P 0 1.26))
        $edge.AddBezier((P 0 1.26), (P 0.2 0.95), (P 0.7 0.0), (P 1.08 -0.7))
        $ep = New-Object System.Drawing.Pen ((C $WHITE 255), [single]2.6)
        $ep.Brush = New-Object System.Drawing.Drawing2D.LinearGradientBrush ((P 0 1.28), (P 0 -0.72), (C $WHITE 240), (C $WHITE 0))
        $g.DrawPath($ep, $edge)
    }

    # Engine flame (3+): a blue jet flame from the tail notch, white-hot inside, behind the body.
    if ($tier -ge 3) {
        $len = @{ 3 = .72; 4 = .78; 5 = .82; 6 = .86; 7 = .9 }[$tier]
        foreach ($layer in @(@(.21, 1.0, $col, 255), @(.13, .75, (Mix $col $WHITE .6), 255), @(.06, .5, $WHITE, 255))) {
            $w = $layer[0]; $l = $len * $layer[1]
            $fp = New-Object System.Drawing.Drawing2D.GraphicsPath
            $fp.AddBezier((P (-$w) -0.42), (P (-$w * 1.15) (-0.7)), (P (-$w * .4) (-0.5 - $l * .75)), (P 0 (-0.45 - $l)))
            $fp.AddBezier((P 0 (-0.45 - $l)), (P ($w * .4) (-0.5 - $l * .75)), (P ($w * 1.15) (-0.7)), (P $w -0.42))
            $fp.CloseFigure()
            $fb = New-Object System.Drawing.Drawing2D.LinearGradientBrush ((P 0 -0.42), (P 0 (-0.46 - $l)), (C $layer[2] $layer[3]), (C $layer[2] 0))
            $fblend = New-Object System.Drawing.Drawing2D.Blend 3
            $fblend.Factors = [single[]]@(0, .15, 1); $fblend.Positions = [single[]]@(0, .45, 1)
            $fb.Blend = $fblend
            $g.FillPath($fb, $fp)
        }
        if (-not $NoShadow) { Glow $g 0 -0.62 .3 (Mix $col $WHITE .4) 150 }
    }
    # Shadow, outline, rim, face.
    for ($k = 6; $k -ge 1 -and -not $NoShadow; $k--) {
        $g.FillPath((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(16, 0, 0, 0))), (JetPath (1.02 + $k * .018) -0.04))
    }
    $g.FillPath((Brush $ink), (JetPath 1.08))
    $rim = JetPath 1.0
    $g.FillPath((VGrad (Bounds $rim) @((C (Mix $col $WHITE .7)), (C (Mix $col $WHITE .15)), (C (Mix $col $NAVY .55))) @(0, .45, 1)), $rim)
    $face = JetPath .8 -0.06
    $faceCols = if ($unranked) { @((C (Mix $col $BLACK .2)), (C (Mix $col $BLACK .35)), (C (Mix $col $BLACK .5))) } else { @((C (Mix $col $WHITE .3)), (C $col), (C (Mix $col $NAVY .45))) }
    $g.FillPath((VGrad (Bounds $face) $faceCols @(0, .5, 1)), $face)
    $g.DrawPath((Pen (Mix $col $NAVY .6) 170 3), $face)
    # Center stripe and the canopy.
    $state = $g.Save(); $g.SetClip($face)
    if (-not $unranked) {
        $stripe = Poly @((P -0.06 0.35), (P 0.06 0.35), (P 0.1 -0.6), (P -0.1 -0.6))
        $g.FillPath((Brush (Mix $col $WHITE .6) 150), $stripe)
        $gloss = New-Object System.Drawing.Drawing2D.LinearGradientBrush ((P 0 0.9), (P 0 0.1), [System.Drawing.Color]::FromArgb(70, 255, 255, 255), [System.Drawing.Color]::FromArgb(0, 255, 255, 255))
        $g.FillPath($gloss, $face)
    }
    $g.Restore($state)
    $canopy = New-Object System.Drawing.Drawing2D.GraphicsPath
    $canopy.AddBezier((P 0 0.72), (P 0.16 0.55), (P 0.17 0.22), (P 0 0.08))
    $canopy.AddBezier((P 0 0.08), (P -0.17 0.22), (P -0.16 0.55), (P 0 0.72))
    $canopy.CloseFigure()
    $glass = if ($unranked) { @((C @(40, 42, 50)), (C @(20, 20, 26))) } else { @((C (Mix $col $WHITE .55)), (C (Mix $NAVY $col .25))) }
    $g.FillPath((VGrad (Bounds $canopy) $glass ([single[]]@(0, 1))), $canopy)
    $g.DrawPath((Pen $ink 230 2.6), $canopy)
    if (-not $unranked) { $g.DrawLine((Pen $WHITE 190 2.4), (P -0.05 0.6), (P -0.08 0.36)) }

    # Orbit ring, front half (6+), with a small satellite.
    if ($orbit) {
        $state = $g.Save()
        $front = New-Object System.Drawing.Region (New-Object System.Drawing.RectangleF 0, ([single]((P 0 -0.05).Y + 8)), $SIZE, $SIZE)
        $g.SetClip($front, [System.Drawing.Drawing2D.CombineMode]::Replace)
        $g.DrawPath((Pen $ink 230 9), $orbit)
        $g.DrawPath((Pen (Mix $col $WHITE .45) 255 5), $orbit)
        $g.Restore($state)
        $sat = Circle 1.12 -0.5 .08
        $g.FillPath((Brush $WHITE), $sat); $g.DrawPath((Pen $ink 230 2.4), $sat)
    }
    # Runway lights (1): a row under the jet.
    if ($tier -eq 1 -and -not $NoShadow) {
        foreach ($x in -0.6, -0.3, 0, 0.3, 0.6) {
            Glow $g $x -1.08 .1 $ORANGE 160
            $g.FillPath((Brush (Mix $ORANGE $WHITE .5)), (Circle $x -1.08 .04))
        }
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
    $b.Save((Join-Path $OutDir "mastery-breakpoint-$t.png"), [System.Drawing.Imaging.ImageFormat]::Png)
    if ($sheet) { $sg.DrawImage($b, 10 + $t * 150, 10, 140, 140); $sg.DrawImage($b, 10 + $t * 150 + 50, 152, 34, 34) }
    $b.Dispose()
    if ($t -ge 1) {
        $l = Locked $t
        $l.Save((Join-Path $OutDir "mastery-breakpoint-$t-locked.png"), [System.Drawing.Imaging.ImageFormat]::Png)
        if ($sheet) { $sg.DrawImage($l, 10 + $t * 150, 195, 140, 140) }
        $l.Dispose()
    }
}
if ($sheet) { $sheet.Save($Preview, [System.Drawing.Imaging.ImageFormat]::Png); $sg.Dispose(); "preview: $Preview" }
"wrote mastery-breakpoint-0..7.png to $OutDir"
