param([string]$OutDir = "$PSScriptRoot\..\resources", [string]$Preview = "")
# Generates resources/medal-0.png ... medal-3.png: the medal base per rarity (Common, Rare, Epic,
# Legendary), drawn with System.Drawing (anti-aliased curves, gradients, soft shadow) like the
# rank emblems and mastery crests. The medal's own icon (a GD sprite) is added on top in game.
# A ribbon of two notched tails, a metal disc with a milled edge and a recessed face; each rarity
# adds a little: a beaded ring (Rare), rim gems (Epic), a sunburst behind the disc (Legendary).
# Also medal-0-locked.png ... medal-3-locked.png: the same medal darkened (not earned yet), its
# rarity color still showing faintly.
# Canvas 280x280, one unit = the disc radius = 100 px, disc centered at (140, 130).
# -Preview <png>: also writes a sheet of all of them on a dark panel.
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'

$COLORS = @(@(190, 200, 210), @(80, 160, 255), @(190, 90, 255), @(255, 190, 50))
$UNIT = 100.0; $CX = 140.0; $CY = 130.0; $SIZE = 280
$DARK = @(24, 20, 32)

function C([double[]]$rgb, [int]$a = 255) { [System.Drawing.Color]::FromArgb($a, [int][math]::Round($rgb[0]), [int][math]::Round($rgb[1]), [int][math]::Round($rgb[2])) }
function Mix([double[]]$a, [double[]]$b, [double]$t) { @(($a[0] + ($b[0] - $a[0]) * $t), ($a[1] + ($b[1] - $a[1]) * $t), ($a[2] + ($b[2] - $a[2]) * $t)) }
$WHITE = @(255, 255, 255); $BLACK = @(0, 0, 0)
function P([double]$x, [double]$y) { New-Object System.Drawing.PointF ([single]($CX + $x * $UNIT)), ([single]($CY - $y * $UNIT)) }
function Circle([double]$x, [double]$y, [double]$r) {
    $c = P $x $y; $rp = $r * $UNIT
    $e = New-Object System.Drawing.Drawing2D.GraphicsPath
    $e.AddEllipse([single]($c.X - $rp), [single]($c.Y - $rp), [single]($rp * 2), [single]($rp * 2)); $e
}
function Poly([object[]]$pts) { $p = New-Object System.Drawing.Drawing2D.GraphicsPath; $p.AddPolygon([System.Drawing.PointF[]]$pts); $p }
function Bounds($path) { $r = $path.GetBounds(); $r.Inflate(1, 1); $r }
function VGrad([System.Drawing.RectangleF]$r, $colors, [single[]]$stops) {
    $b = New-Object System.Drawing.Drawing2D.LinearGradientBrush ($r, $colors[0], $colors[-1], [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
    $blend = New-Object System.Drawing.Drawing2D.ColorBlend $colors.Count
    $blend.Colors = $colors; $blend.Positions = $stops
    $b.InterpolationColors = $blend; $b
}
function Pen([double[]]$rgb, [int]$a, [double]$w) { New-Object System.Drawing.Pen ((C $rgb $a), [single]$w) }
function Sphere($g, [double]$x, [double]$y, [double]$r, [double[]]$col) {
    $c = P $x $y; $rp = $r * $UNIT
    $e = Circle $x $y $r
    $b = New-Object System.Drawing.Drawing2D.PathGradientBrush $e
    $b.CenterPoint = New-Object System.Drawing.PointF ([single]($c.X - $rp * .35)), ([single]($c.Y - $rp * .35))
    $b.CenterColor = C (Mix $col $WHITE .85)
    $b.SurroundColors = @(C (Mix $col $BLACK .35))
    $g.FillPath($b, $e)
    $g.DrawPath((Pen (Mix $col $BLACK .65) 210 2), $e)
}

function Medal([int]$rarity, [switch]$Locked) {
    $col = [double[]]$COLORS[$rarity]
    # Locked: every color pulled toward the dark.
    $sh = { param([double[]]$c) if ($Locked) { Mix $c $DARK .68 } else { $c } }
    $base = & $sh $col
    $light = & $sh (Mix $col $WHITE .5); $dark = & $sh (Mix $col $BLACK .5)
    $bmp = New-Object System.Drawing.Bitmap $SIZE, $SIZE, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $g.CompositingQuality = 'HighQuality'

    # Sunburst behind the disc (Legendary): long and short points.
    if ($rarity -ge 3) {
        $pts = @()
        $n = 16
        for ($i = 0; $i -lt $n * 2; $i++) {
            $a = [math]::PI / 2 + [math]::PI * $i / $n
            $r = if ($i % 2) { 1.0 } elseif ($i % 4) { 1.17 } else { 1.27 }
            $pts += P ([math]::Cos($a) * $r) ([math]::Sin($a) * $r)
        }
        $burst = Poly $pts
        $bc = & $sh (Mix $col $WHITE .2)
        $g.FillPath((VGrad (Bounds $burst) @((C (Mix $bc $WHITE .4)), (C $bc), (C (Mix $bc $BLACK .45))) @(0, .5, 1)), $burst)
        $g.DrawPath((Pen (& $sh (Mix $col $BLACK .7)) 220 2.2), $burst)
    }

    # Ribbon: two tails from behind the disc, notched at the end, a light stripe down the middle.
    $rib = & $sh (Mix $col $BLACK .2)
    foreach ($side in -1, 1) {
        $s = [double]$side
        $tail = Poly @((P ($s * .05) -0.2), (P ($s * .62) -0.35), (P ($s * .82) -1.38), (P ($s * .6) -1.18), (P ($s * .38) -1.4), (P ($s * .08) -1.1))
        $g.FillPath((VGrad (Bounds $tail) @((C (Mix $rib $BLACK .35)), (C $rib), (C (Mix $rib $BLACK .3))) @(0, .55, 1)), $tail)
        $stripe = Poly @((P ($s * .3) -0.3), (P ($s * .42) -0.33), (P ($s * .6) -1.18), (P ($s * .5) -1.27), (P ($s * .45) -1.22))
        $g.FillPath((New-Object System.Drawing.SolidBrush (C (& $sh (Mix $col $WHITE .55)) 200)), $stripe)
        $g.DrawPath((Pen (& $sh (Mix $col $BLACK .7)) 230 2.4), $tail)
    }

    # Soft drop shadow, then outline, rim, milled edge, face.
    if (-not $Locked) {
        for ($k = 6; $k -ge 1; $k--) {
            $g.FillPath((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(16, 0, 0, 0))), (Circle 0 -0.04 (1.02 + $k * .018)))
        }
    }
    $g.FillPath((New-Object System.Drawing.SolidBrush (C (& $sh (Mix $col $BLACK .82)))), (Circle 0 0 1.05))
    $rim = Circle 0 0 1.0
    $g.FillPath((VGrad (Bounds $rim) @((C (& $sh (Mix $col $WHITE .75))), (C (& $sh (Mix $col $WHITE .15))), (C $dark)) @(0, .45, 1)), $rim)
    # Milled edge: fine notches around the rim.
    $notch = Pen (& $sh (Mix $col $BLACK .45)) 120 2
    for ($i = 0; $i -lt 48; $i++) {
        $a = 2 * [math]::PI * $i / 48
        $g.DrawLine($notch, (P ([math]::Cos($a) * .9) ([math]::Sin($a) * .9)), (P ([math]::Cos($a) * .98) ([math]::Sin($a) * .98)))
    }
    # Inner ring, then the recessed face: darker at the top (in shadow), lighter at the bottom.
    $ring = Circle 0 0 .86
    $g.FillPath((VGrad (Bounds $ring) @((C $dark), (C (& $sh (Mix $col $WHITE .4)))) ([single[]]@(0, 1))), $ring)
    $face = Circle 0 0 .8
    $g.FillPath((VGrad (Bounds $face) @((C (& $sh (Mix $col $BLACK .12))), (C (& $sh (Mix $col $WHITE .35))), (C (& $sh (Mix $col $WHITE .55)))) @(0, .55, 1)), $face)
    # A soft light in the middle of the face, where the icon sits.
    $glowPath = Circle 0 .02 .62
    $gb = New-Object System.Drawing.Drawing2D.PathGradientBrush $glowPath
    $gb.CenterColor = C (& $sh (Mix $col $WHITE .75)) 140
    $gb.SurroundColors = @(C (& $sh (Mix $col $WHITE .75)) 0)
    $g.FillPath($gb, $glowPath)

    # Beaded ring (Rare+).
    if ($rarity -ge 1) {
        for ($i = 0; $i -lt 24; $i++) {
            $a = 2 * [math]::PI * $i / 24
            $bead = Circle ([math]::Cos($a) * .73) ([math]::Sin($a) * .73) .028
            $g.FillPath((New-Object System.Drawing.SolidBrush (C (& $sh (Mix $col $WHITE .8)) 190)), $bead)
        }
    }
    # Gloss: a soft light over the top of the disc.
    $state = $g.Save(); $g.SetClip($rim)
    $gloss = New-Object System.Drawing.RectangleF ([single]($CX - $UNIT)), ([single]($CY - $UNIT)), ([single](2 * $UNIT)), ([single](.9 * $UNIT))
    $glb = New-Object System.Drawing.Drawing2D.LinearGradientBrush ($gloss, [System.Drawing.Color]::FromArgb($(if ($Locked) { 18 } else { 60 }), 255, 255, 255), [System.Drawing.Color]::FromArgb(0, 255, 255, 255), [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
    $g.FillRectangle($glb, $gloss)
    $g.Restore($state)

    # Rim gems (Epic+): four at the diagonals.
    if ($rarity -ge 2) {
        $gem = if ($rarity -eq 2) { @(255, 120, 230) } else { @(255, 70, 90) }
        foreach ($a in 45, 135, 225, 315) {
            $rad = $a * [math]::PI / 180
            Sphere $g ([math]::Cos($rad) * .94) ([math]::Sin($rad) * .94) .085 (& $sh $gem)
        }
    }
    $g.Dispose()
    $bmp
}

$sheet = $null
if ($Preview) {
    $sheet = New-Object System.Drawing.Bitmap (4 * 150 + 20), 340
    $sg = [System.Drawing.Graphics]::FromImage($sheet); $sg.Clear([System.Drawing.Color]::FromArgb(255, 30, 34, 52)); $sg.InterpolationMode = 'HighQualityBicubic'
}
for ($r = 0; $r -le 3; $r++) {
    $b = Medal $r
    $b.Save((Join-Path $OutDir "medal-$r.png"), [System.Drawing.Imaging.ImageFormat]::Png)
    if ($sheet) { $sg.DrawImage($b, 10 + $r * 150, 10, 140, 140); $sg.DrawImage($b, 10 + $r * 150 + 50, 152, 40, 40) }
    $b.Dispose()
    $l = Medal $r -Locked
    $l.Save((Join-Path $OutDir "medal-$r-locked.png"), [System.Drawing.Imaging.ImageFormat]::Png)
    if ($sheet) { $sg.DrawImage($l, 10 + $r * 150, 195, 140, 140) }
    $l.Dispose()
}
if ($sheet) { $sheet.Save($Preview, [System.Drawing.Imaging.ImageFormat]::Png); $sg.Dispose(); "preview: $Preview" }
"wrote medal-0..3.png to $OutDir"
