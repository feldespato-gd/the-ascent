param([string]$OutDir = "$PSScriptRoot\..\resources", [string]$Preview = "")
# Generates resources/rank-0.png ... rank-11.png, the rank emblems (one per title), and
# rank-1-locked.png ... rank-11-locked.png (the dark shape with a muted rim, for titles not
# reached yet on the profile ladder). Drawn with System.Drawing (anti-aliased curves, gradients,
# soft shadow) like the mastery badges (make-crests-<campaign>.ps1).
# The division numeral (III, II, I), the breathing glow and the turning rays stay live in game.
# Every title adds one ornament, so each looks grander than the last:
#   0 Initiate: hexagon        1 Wanderer: corner gems     2 Climber: banner tails
#   3 Challenger: crossed blades   4 Veteran: wings        5 Elite: bigger wings + top gem
#   6 Master: crown            7 Grandmaster: jeweled crown (5 spikes)
#   8 Legend: (rays + glow live)   9 Mythic: obsidian body + flame ring
#   10 Ascended: halo + great wings   11 Transcendent: (prismatic rays live)
# Canvas 288x288, the hexagon centered, one unit (the hexagon radius) = 80 px.
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'

$COLORS = @(
    @(96, 104, 122), @(205, 127, 50), @(205, 216, 232), @(255, 200, 60),
    @(60, 220, 130), @(70, 140, 255), @(175, 95, 255), @(255, 55, 85),
    @(120, 240, 255), @(255, 125, 35), @(255, 240, 190), @(255, 120, 220)
)
$UNIT = 80.0; $CX = 144.0; $CY = 144.0; $SIZE = 288
$WHITE = @(255, 255, 255); $BLACK = @(0, 0, 0)

function C([double[]]$rgb, [int]$a = 255) { [System.Drawing.Color]::FromArgb([math]::Max(0, [math]::Min(255, $a)), [int][math]::Round($rgb[0]), [int][math]::Round($rgb[1]), [int][math]::Round($rgb[2])) }
function Mix([double[]]$a, [double[]]$b, [double]$t) { @(($a[0] + ($b[0] - $a[0]) * $t), ($a[1] + ($b[1] - $a[1]) * $t), ($a[2] + ($b[2] - $a[2]) * $t)) }
function P([double]$x, [double]$y) { New-Object System.Drawing.PointF ([single]($CX + $x * $UNIT)), ([single]($CY - $y * $UNIT)) }
function Path([System.Drawing.PointF[]]$pts) { $p = New-Object System.Drawing.Drawing2D.GraphicsPath; $p.AddPolygon($pts); $p }
function Pen($color, [double]$w) { $p = New-Object System.Drawing.Pen ($color, [single]$w); $p.LineJoin = 'Round'; $p }
function Brush($color) { New-Object System.Drawing.SolidBrush $color }
function Bounds($path) { $r = $path.GetBounds(); $r.Inflate(1, 1); $r }
function VGrad([System.Drawing.RectangleF]$r, $colors, [single[]]$stops) {
    $b = New-Object System.Drawing.Drawing2D.LinearGradientBrush ($r, $colors[0], $colors[-1], [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
    $blend = New-Object System.Drawing.Drawing2D.ColorBlend $colors.Count
    $blend.Colors = $colors; $blend.Positions = $stops
    $b.InterpolationColors = $blend; $b
}
function Metal($path, [double[]]$col, [double]$top = .7, [double]$bottom = .5) {
    VGrad (Bounds $path) @((C (Mix $col $WHITE $top)), (C $col), (C (Mix $col $BLACK $bottom))) @(0, .5, 1)
}

function Hex([double]$s, [double]$dy = 0) {
    $pts = @(); for ($i = 0; $i -lt 6; $i++) { $a = [math]::PI / 2 + [math]::PI * $i / 3; $pts += P ([math]::Cos($a) * $s) ([math]::Sin($a) * $s + $dy) }
    Path $pts
}
function Corners([double]$s) { $out = @(); for ($i = 0; $i -lt 6; $i++) { $a = [math]::PI / 2 + [math]::PI * $i / 3; $out += , @(([math]::Cos($a) * $s), ([math]::Sin($a) * $s)) }; $out }

function Sphere($g, [double]$x, [double]$y, [double]$r, [double[]]$col) {
    $c = P $x $y; $rp = $r * $UNIT
    $e = New-Object System.Drawing.Drawing2D.GraphicsPath
    $e.AddEllipse([single]($c.X - $rp), [single]($c.Y - $rp), [single]($rp * 2), [single]($rp * 2))
    $b = New-Object System.Drawing.Drawing2D.PathGradientBrush $e
    $b.CenterPoint = New-Object System.Drawing.PointF ([single]($c.X - $rp * .35)), ([single]($c.Y - $rp * .35))
    $b.CenterColor = C (Mix $col $WHITE .85); $b.SurroundColors = @(C (Mix $col $BLACK .35))
    $g.FillPath($b, $e); $g.DrawPath((Pen (C (Mix $col $BLACK .6) 210) 1.8), $e)
}
# A faceted gem (a diamond with a lit upper-left facet).
function Gem($g, [double]$x, [double]$y, [double]$r, [double[]]$col, [double]$tall = 1.0) {
    $top = P $x ($y + $r * $tall); $rt = P ($x + $r) $y; $bot = P $x ($y - $r * $tall); $lf = P ($x - $r) $y; $mid = P $x $y
    $d = Path @($top, $rt, $bot, $lf)
    $g.FillPath((VGrad (Bounds $d) @((C (Mix $col $WHITE .75)), (C $col), (C (Mix $col $BLACK .4))) @(0, .5, 1)), $d)
    $g.FillPath((Brush (C $WHITE 90)), (Path @($top, $mid, $lf)))
    $g.FillPath((Brush (C $BLACK 50)), (Path @($mid, $rt, $bot)))
    $g.DrawPath((Pen (C (Mix $col $BLACK .7) 230) 1.8), $d)
}

function Emblem([int]$tier, [switch]$NoShadow) {
    $col = [double[]]$COLORS[$tier]
    $obsidian = $tier -eq 9
    $face = if ($obsidian) { @(40, 30, 38) } else { $col }
    $dark = if ($obsidian) { @(12, 8, 12) } else { Mix $col $BLACK .55 }
    $light = if ($obsidian) { @(255, 150, 60) } else { Mix $col $WHITE .45 }
    $gemCol = if ($obsidian) { @(255, 170, 80) } else { Mix $col $WHITE .35 }
    $edge = C (Mix $dark $BLACK .5) 235
    $bmp = New-Object System.Drawing.Bitmap $SIZE, $SIZE, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $g.CompositingQuality = 'HighQuality'

    # Flame ring (Mythic): tongues of fire all around, behind everything.
    if ($tier -ge 9) {
        $n = 16
        for ($i = 0; $i -lt $n; $i++) {
            $a = 2 * [math]::PI * ($i + .5) / $n
            $len = if ($i % 2) { 1.3 } else { 1.45 }
            $ca = [math]::Cos($a); $sa = [math]::Sin($a); $px = -$sa; $py = $ca
            $f = New-Object System.Drawing.Drawing2D.GraphicsPath
            $b0 = P ($ca * .85 + $px * .17) ($sa * .85 + $py * .17); $b1 = P ($ca * .85 - $px * .17) ($sa * .85 - $py * .17)
            $tip = P ($ca * $len + $px * .06) ($sa * $len + $py * .06)
            $f.AddBezier($b0, (P ($ca * 1.12 + $px * .2) ($sa * 1.12 + $py * .2)), (P ($ca * ($len - .12) + $px * .02) ($sa * ($len - .12) + $py * .02)), $tip)
            $f.AddBezier($tip, (P ($ca * 1.1 - $px * .02) ($sa * 1.1 - $py * .02)), (P ($ca * 1.0 - $px * .2) ($sa * 1.0 - $py * .2)), $b1)
            $f.CloseFigure()
            $fb = New-Object System.Drawing.Drawing2D.PathGradientBrush $f
            $fb.CenterPoint = P ($ca * .95) ($sa * .95); $fb.CenterColor = C @(255, 235, 150)
            $fb.SurroundColors = @(C @(235, 70, 15))
            $g.FillPath($fb, $f); $g.DrawPath((Pen (C @(90, 20, 5) 200) 1.5), $f)
        }
    }
    # Crossed blades (Challenger+), tips past the upper corners.
    if ($tier -ge 3) {
        foreach ($side in -1, 1) {
            $dx = $side * .7071; $dy = .7071; $px = -$dy; $py = $dx
            $bx = -$dx * 1.0; $by = -$dy * 1.0; $tx = $dx * 1.58; $ty = $dy * 1.58; $w = .11
            $blade = Path @((P ($bx + $px * $w) ($by + $py * $w)), (P ($tx - $dx * .22 + $px * $w) ($ty - $dy * .22 + $py * $w)), (P $tx $ty), (P ($tx - $dx * .22 - $px * $w) ($ty - $dy * .22 - $py * $w)), (P ($bx - $px * $w) ($by - $py * $w)))
            $steel = if ($obsidian) { @(150, 140, 150) } else { Mix $light $WHITE .45 }
            $g.FillPath((Metal $blade $steel .8 .35), $blade)
            $g.DrawLine((Pen (C (Mix $steel $WHITE .8) 170) 1.6), (P ($bx * .6) ($by * .6)), (P ($tx - $dx * .25) ($ty - $dy * .25)))
            $g.DrawPath((Pen $edge 2), $blade)
            # Crossguard, grip and pommel.
            $gx = -$dx * 1.02; $gy = -$dy * 1.02; $gw = .28; $gh = .07
            $guard = Path @((P ($gx + $px * $gw + $dx * $gh) ($gy + $py * $gw + $dy * $gh)), (P ($gx - $px * $gw + $dx * $gh) ($gy - $py * $gw + $dy * $gh)), (P ($gx - $px * $gw - $dx * $gh) ($gy - $py * $gw - $dy * $gh)), (P ($gx + $px * $gw - $dx * $gh) ($gy + $py * $gw - $dy * $gh)))
            $g.FillPath((Metal $guard (Mix $col $BLACK .3) .5 .5), $guard); $g.DrawPath((Pen $edge 1.8), $guard)
            $grip = Path @((P (-$dx * 1.06 + $px * .05) (-$dy * 1.06 + $py * .05)), (P (-$dx * 1.27 + $px * .05) (-$dy * 1.27 + $py * .05)), (P (-$dx * 1.27 - $px * .05) (-$dy * 1.27 - $py * .05)), (P (-$dx * 1.06 - $px * .05) (-$dy * 1.06 - $py * .05)))
            $g.FillPath((Brush (C (Mix $col $BLACK .7))), $grip); $g.DrawPath((Pen $edge 1.5), $grip)
            Sphere $g (-$dx * 1.33) (-$dy * 1.33) .075 (Mix $col $WHITE .2)
        }
    }
    # Banner tails (Climber+), hanging from the bottom, V-notched, with a fold.
    if ($tier -ge 2) {
        foreach ($side in -1, 1) {
            $t = Path @((P ($side * .08) -0.6), (P ($side * .52) -0.45), (P ($side * .68) -1.42), (P ($side * .43) -1.2), (P ($side * .2) -1.45))
            $cloth = if ($obsidian) { @(120, 40, 20) } else { Mix $col $BLACK .25 }
            $g.FillPath((VGrad (Bounds $t) @((C (Mix $cloth $WHITE .15)), (C $cloth), (C (Mix $cloth $BLACK .45))) @(0, .4, 1)), $t)
            $g.DrawLine((Pen (C (Mix $cloth $BLACK .5) 140) 1.5), (P ($side * .3) -0.6), (P ($side * .4) -1.27))
            $g.DrawPath((Pen $edge 2), $t)
        }
    }
    # Wings (Veteran+): 2 feathers, 3 from Elite, 4 from Ascended, curved and layered.
    if ($tier -ge 4) {
        $feathers = if ($tier -ge 10) { 4 } elseif ($tier -ge 5) { 3 } else { 2 }
        foreach ($side in -1, 1) {
            for ($f = $feathers - 1; $f -ge 0; $f--) {
                $y = .34 - $f * .25
                $len = $(if ($tier -ge 10) { 1.8 } else { 1.6 }) - $f * .2
                $w = New-Object System.Drawing.Drawing2D.GraphicsPath
                $root1 = P ($side * .5) ($y + .2); $root2 = P ($side * .5) ($y - .17)
                $tip = P ($side * $len) ($y + .1 - $f * .06)
                $w.AddBezier($root1, (P ($side * ($len * .6)) ($y + .32)), (P ($side * ($len * .9)) ($y + .24)), $tip)
                $w.AddBezier($tip, (P ($side * ($len * .85)) ($y - .02)), (P ($side * ($len * .6)) ($y - .16)), $root2)
                $w.CloseFigure()
                $fc = if ($f -eq 0) { $light } else { Mix $col $light .3 }
                if ($obsidian) { $fc = if ($f -eq 0) { @(255, 170, 80) } else { @(200, 90, 30) } }
                $g.FillPath((VGrad (Bounds $w) @((C (Mix $fc $WHITE .45)), (C $fc), (C (Mix $fc $BLACK .3))) @(0, .5, 1)), $w)
                $g.DrawPath((Pen $edge 1.8), $w)
            }
        }
    }
    # Top gem (Elite only; the crown takes its place from Master).
    if ($tier -eq 5) { Gem $g 0 1.13 .2 $gemCol 1.25 }
    # Crown (Master+): 3 spikes, 5 with jewels from Grandmaster.
    if ($tier -ge 6) {
        $spikes = if ($tier -ge 7) { 5 } else { 3 }
        $spread = if ($tier -ge 7) { .3 } else { .38 }
        $gold = if ($obsidian) { @(255, 170, 70) } elseif ($tier -ge 10) { Mix $col @(255, 215, 120) .4 } else { Mix $light @(255, 215, 90) .35 }
        $pts = @((P -0.62 0.68))
        for ($s = 0; $s -lt $spikes; $s++) {
            $k = $s - ($spikes - 1) / 2
            $x = $k * $spread; $h = 1.42 - [math]::Abs($k) * $(if ($tier -ge 7) { .1 } else { .2 })
            $wd = if ($tier -ge 7) { .13 } else { .18 }
            $pts += P ($x - $wd) 0.86; $pts += P $x $h; $pts += P ($x + $wd) 0.86
        }
        $pts += P 0.62 0.68
        $crown = Path $pts
        $g.FillPath((Metal $crown $gold .65 .45), $crown); $g.DrawPath((Pen $edge 2), $crown)
        if ($tier -ge 7) {
            for ($s = 0; $s -lt $spikes; $s++) {
                $k = $s - ($spikes - 1) / 2
                Sphere $g ($k * $spread) (1.42 - [math]::Abs($k) * .1) .075 $(if ($obsidian) { @(255, 220, 120) } else { $gemCol })
            }
        }
    }
    # Halo (Ascended+), floating over the crown.
    if ($tier -ge 10) {
        $hr = New-Object System.Drawing.RectangleF ([single]($CX - .56 * $UNIT)), ([single]($CY - (1.62 + .14) * $UNIT)), ([single](1.12 * $UNIT)), ([single](.28 * $UNIT))
        $g.DrawEllipse((Pen (C (Mix $col $WHITE .6) 70) 9), $hr)
        $g.DrawEllipse((Pen (C (Mix $col $WHITE .85) 255) 3.5), $hr)
    }

    # Body: soft shadow, outline, metal rim, face, gloss, inner line.
    if (-not $NoShadow) { for ($k = 6; $k -ge 1; $k--) { $g.FillPath((Brush ([System.Drawing.Color]::FromArgb(14, 0, 0, 0))), (Hex (1.0 + $k * .02) (-.05))) } }
    $g.FillPath((Brush (C (Mix $dark $BLACK .6))), (Hex 1.03))
    $rim = Hex .96
    $rimCol = if ($obsidian) { @(255, 120, 40) } else { $col }
    $g.FillPath((Metal $rim $rimCol .75 .55), $rim)
    $faceP = Hex .76
    $faceCols = if ($obsidian) { @((C @(62, 48, 58)), (C @(34, 24, 32)), (C @(14, 10, 14))) } else { @((C (Mix $face $WHITE .3)), (C $face), (C (Mix $face $BLACK .35))) }
    $g.FillPath((VGrad (Bounds $faceP) $faceCols @(0, .5, 1)), $faceP)
    $state = $g.Save(); $g.SetClip($faceP)
    if ($obsidian) {
        # Molten cracks glowing through the black stone.
        foreach ($i in 0, 1, 2) {
            $a = [math]::PI / 2 + $i * 2 * [math]::PI / 3 + .4
            $p0 = P ([math]::Cos($a) * .18) ([math]::Sin($a) * .18); $p1 = P ([math]::Cos($a + .2) * .45) ([math]::Sin($a + .2) * .45); $p2 = P ([math]::Cos($a + .35) * .8) ([math]::Sin($a + .35) * .8)
            $g.DrawLines((Pen (C @(255, 110, 30) 90) 6), [System.Drawing.PointF[]]@($p0, $p1, $p2))
            $g.DrawLines((Pen (C @(255, 200, 110) 255) 1.8), [System.Drawing.PointF[]]@($p0, $p1, $p2))
        }
    }
    else {
        $gl = New-Object System.Drawing.RectangleF ([single]($CX - $UNIT)), ([single]($CY - .8 * $UNIT)), ([single](2 * $UNIT)), ([single](.75 * $UNIT))
        $g.FillRectangle((New-Object System.Drawing.Drawing2D.LinearGradientBrush ($gl, [System.Drawing.Color]::FromArgb(75, 255, 255, 255), [System.Drawing.Color]::FromArgb(0, 255, 255, 255), [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)), $gl)
    }
    $g.Restore($state)
    $g.DrawPath((Pen (C (Mix $dark $BLACK .3) 190) 3), $faceP)

    # Gems on the six corners (Wanderer+).
    if ($tier -ge 1) { foreach ($p in (Corners .87)) { Gem $g $p[0] $p[1] .12 $gemCol } }
    $g.Dispose()
    $bmp
}

# Static faint rays for a locked Legend+ title (live rays in game once reached).
function LockedRays($g, [int]$tier, $color) {
    if ($tier -lt 8) { return }
    $sets = @(@(12, .7, 1.45, .09))
    if ($tier -ge 11) { $sets += , @(9, .7, 1.6, .12) }
    foreach ($s in $sets) {
        for ($i = 0; $i -lt $s[0]; $i++) {
            $a = 2 * [math]::PI * $i / $s[0] + $(if ($s[0] -eq 9) { .17 } else { 0 })
            $tri = Path @((P ([math]::Cos($a - $s[3]) * $s[1] * .94) ([math]::Sin($a - $s[3]) * $s[1] * .94)), (P ([math]::Cos($a) * $s[2] * .94) ([math]::Sin($a) * $s[2] * .94)), (P ([math]::Cos($a + $s[3]) * $s[1] * .94) ([math]::Sin($a + $s[3]) * $s[1] * .94)))
            $g.FillPath((Brush ([System.Drawing.Color]::FromArgb(110, $color.R, $color.G, $color.B))), $tri)
        }
    }
}

$LOCKED_SCALE = .94
function TintAttrs([double[]]$rgb) {
    $m = New-Object System.Drawing.Imaging.ColorMatrix
    $m.Matrix00 = 0; $m.Matrix11 = 0; $m.Matrix22 = 0
    $m.Matrix40 = [single]($rgb[0] / 255); $m.Matrix41 = [single]($rgb[1] / 255); $m.Matrix42 = [single]($rgb[2] / 255)
    $a = New-Object System.Drawing.Imaging.ImageAttributes; $a.SetColorMatrix($m); $a
}
function Locked([int]$tier) {
    $art = Emblem $tier -NoShadow
    $bmp = New-Object System.Drawing.Bitmap $SIZE, $SIZE, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'; $g.InterpolationMode = 'HighQualityBicubic'; $g.PixelOffsetMode = 'HighQuality'
    $rimRgb = Mix ([double[]]$COLORS[$tier]) @(70, 64, 92) .55
    LockedRays $g $tier (C $rimRgb)
    $w = $SIZE * $LOCKED_SCALE; $o = ($SIZE - $w) / 2
    $rimAttrs = TintAttrs $rimRgb
    for ($i = 0; $i -lt 24; $i++) {
        $a = 2 * [math]::PI * $i / 24
        $dest = New-Object System.Drawing.Rectangle ([int][math]::Round($o + [math]::Cos($a) * 6)), ([int][math]::Round($o + [math]::Sin($a) * 6)), ([int][math]::Round($w)), ([int][math]::Round($w))
        $g.DrawImage($art, $dest, 0, 0, $SIZE, $SIZE, [System.Drawing.GraphicsUnit]::Pixel, $rimAttrs)
    }
    $dest = New-Object System.Drawing.Rectangle ([int][math]::Round($o)), ([int][math]::Round($o)), ([int][math]::Round($w)), ([int][math]::Round($w))
    $g.DrawImage($art, $dest, 0, 0, $SIZE, $SIZE, [System.Drawing.GraphicsUnit]::Pixel, (TintAttrs @(22, 20, 34)))
    $g.Dispose(); $art.Dispose()
    $bmp
}

$sheet = $null
if ($Preview) {
    $sheet = New-Object System.Drawing.Bitmap (6 * 150 + 20), (4 * 150 + 20)
    $sg = [System.Drawing.Graphics]::FromImage($sheet); $sg.Clear([System.Drawing.Color]::FromArgb(255, 26, 24, 44)); $sg.InterpolationMode = 'HighQualityBicubic'
}
for ($t = 0; $t -le 11; $t++) {
    $b = Emblem $t
    $b.Save((Join-Path $OutDir "rank-$t.png"), [System.Drawing.Imaging.ImageFormat]::Png)
    $col = $t % 6; $row = [math]::Floor($t / 6) * 2
    if ($sheet) { $sg.DrawImage($b, 10 + $col * 150, 10 + $row * 150, 140, 140) }
    $b.Dispose()
    if ($t -ge 1) {
        $l = Locked $t
        $l.Save((Join-Path $OutDir "rank-$t-locked.png"), [System.Drawing.Imaging.ImageFormat]::Png)
        if ($sheet) { $sg.DrawImage($l, 10 + $col * 150, 10 + ($row + 1) * 150, 140, 140) }
        $l.Dispose()
    }
}
if ($sheet) { $sheet.Save($Preview, [System.Drawing.Imaging.ImageFormat]::Png); $sg.Dispose(); "preview: $Preview" }
"wrote rank-0..11.png and rank-1..11-locked.png to $OutDir"
