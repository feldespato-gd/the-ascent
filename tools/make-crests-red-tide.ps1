param([string]$OutDir = "$PSScriptRoot\..\resources", [string]$Preview = "")
# Generates resources/mastery-red-tide-0.png ... -7.png: Red Tide's own mastery badges (one set per campaign;
# a campaign without its own borrows Altitude's). A drop of blood, black
# and red like the road to Bloodbath; each tier adds one thing:
#  1 Scratched: claw marks   2 Wounded: falling droplets   3 Bloodied: a black iron rim
#  4 Bloodhound: drips running off   5 Ravager: black spikes behind (like the map's pool)
#  6 Bloodborn: a demon star replaces the claw marks   7 Bloodlord: horns and embers
# Same canvas and unit as the other sets (280x280, one unit = 100 px, center (140, 145)), so
# the game places them the same way. Also mastery-red-tide-1..7-locked.png (see Locked).
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'

$COLORS = @(
    @(70, 58, 62), @(125, 48, 48), @(155, 38, 42), @(185, 32, 42),
    @(210, 30, 45), @(228, 34, 50), @(242, 44, 60), @(255, 62, 72)
)
$U = 100.0; $CX = 140.0; $CY = 145.0; $SIZE = 280

function C([double[]]$rgb, [int]$a = 255) { [System.Drawing.Color]::FromArgb($a, [int][math]::Round($rgb[0]), [int][math]::Round($rgb[1]), [int][math]::Round($rgb[2])) }
function Mix([double[]]$a, [double[]]$b, [double]$t) { @(($a[0] + ($b[0] - $a[0]) * $t), ($a[1] + ($b[1] - $a[1]) * $t), ($a[2] + ($b[2] - $a[2]) * $t)) }
$WHITE = @(255, 255, 255); $BLACK = @(0, 0, 0); $BONE = @(238, 228, 208)
function P([double]$x, [double]$y) { New-Object System.Drawing.PointF ([single]($CX + $x * $U)), ([single]($CY - $y * $U)) }
function Poly([object[]]$pts) { $p = New-Object System.Drawing.Drawing2D.GraphicsPath; $p.AddPolygon([System.Drawing.PointF[]]$pts); $p }
function Bounds($path) { $r = $path.GetBounds(); $r.Inflate(1, 1); $r }
function VGrad([System.Drawing.RectangleF]$r, $colors, [single[]]$stops) {
    $b = New-Object System.Drawing.Drawing2D.LinearGradientBrush ($r, $colors[0], $colors[-1], [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
    $blend = New-Object System.Drawing.Drawing2D.ColorBlend $colors.Count
    $blend.Colors = $colors; $blend.Positions = $stops
    $b.InterpolationColors = $blend; $b
}
function Pen([double[]]$rgb, [int]$a, [double]$w) { $p = New-Object System.Drawing.Pen ((C $rgb $a), [single]$w); $p.LineJoin = 'Round'; $p }
function Brush([double[]]$rgb, [int]$a = 255) { New-Object System.Drawing.SolidBrush (C $rgb $a) }

# A drop of blood: pointed top, round bottom. s = scale around (dx, dy).
function DropPath([double]$s, [double]$dx = 0, [double]$dy = 0) {
    $pt = { param([double]$x, [double]$y) P ($x * $s + $dx) ($y * $s + $dy) }
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddBezier((& $pt 0 0.98), (& $pt 0.12 0.78), (& $pt 0.72 0.22), (& $pt 0.72 -0.38))
    $c = & $pt 0 -0.38; $r = .72 * $s * $U
    $p.AddArc([single]($c.X - $r), [single]($c.Y - $r), [single]($r * 2), [single]($r * 2), 0, 180)
    $p.AddBezier((& $pt -0.72 -0.38), (& $pt -0.72 0.22), (& $pt -0.12 0.78), (& $pt 0 0.98))
    $p.CloseFigure(); $p
}

function Spark($g, [double]$x, [double]$y, [double]$r, [double[]]$col) {
    $c = P $x $y; $R = $r * $U; $k = $R * .22
    $pts = @(
        (New-Object System.Drawing.PointF $c.X, ([single]($c.Y - $R))), (New-Object System.Drawing.PointF ([single]($c.X + $k)), ([single]($c.Y - $k))),
        (New-Object System.Drawing.PointF ([single]($c.X + $R)), $c.Y), (New-Object System.Drawing.PointF ([single]($c.X + $k)), ([single]($c.Y + $k))),
        (New-Object System.Drawing.PointF $c.X, ([single]($c.Y + $R))), (New-Object System.Drawing.PointF ([single]($c.X - $k)), ([single]($c.Y + $k))),
        (New-Object System.Drawing.PointF ([single]($c.X - $R)), $c.Y), (New-Object System.Drawing.PointF ([single]($c.X - $k)), ([single]($c.Y - $k)))
    )
    $g.FillPolygon((Brush $col 230), [System.Drawing.PointF[]]$pts)
}

function Badge([int]$tier, [switch]$NoShadow) {
    $col = [double[]]$COLORS[$tier]
    $unranked = $tier -eq 0
    $bmp = New-Object System.Drawing.Bitmap $SIZE, $SIZE, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'HighQuality'; $g.CompositingQuality = 'HighQuality'
    $ink = Mix $col $BLACK .85

    # Spikes behind (5+): black, red-rimmed, fanning out from behind the drop.
    if ($tier -ge 5) {
        foreach ($deg in 58, 92, 126) {
            foreach ($side in -1, 1) {
                $a = (90 - $side * $deg) * [math]::PI / 180
                $ox = 0; $oy = -0.3
                $len = if ($deg -eq 92) { 1.28 } else { 1.12 }
                $w = .2
                $tip = P ($ox + [math]::Cos($a) * $len) ($oy + [math]::Sin($a) * $len)
                $nx = -[math]::Sin($a); $ny = [math]::Cos($a)
                $b1 = P ($ox + [math]::Cos($a) * .45 + $nx * $w) ($oy + [math]::Sin($a) * .45 + $ny * $w)
                $b2 = P ($ox + [math]::Cos($a) * .45 - $nx * $w) ($oy + [math]::Sin($a) * .45 - $ny * $w)
                $sp = Poly @($b1, $tip, $b2)
                $g.FillPath((Brush @(14, 10, 12)), $sp)
                $g.DrawPath((Pen (Mix $col $WHITE .1) 230 2.6), $sp)
            }
        }
    }
    # Horns (7): curving out and up from the drop's shoulders.
    if ($tier -ge 7) {
        foreach ($side in -1, 1) {
            $s = [double]$side
            $h = New-Object System.Drawing.Drawing2D.GraphicsPath
            $h.AddBezier((P ($s * .22) 0.55), (P ($s * .55) 0.95), (P ($s * .95) 1.0), (P ($s * 1.02) 1.32))
            $h.AddBezier((P ($s * 1.02) 1.32), (P ($s * 0.78) 0.82), (P ($s * .6) 0.62), (P ($s * .5) 0.2))
            $h.CloseFigure()
            $g.FillPath((VGrad (Bounds $h) @((C (Mix $col $WHITE .25)), (C (Mix $col $BLACK .45)), (C @(18, 10, 12))) @(0, .35, 1)), $h)
            $g.DrawPath((Pen $ink 240 2.6), $h)
        }
    }

    # Drips (4+): blood running off the bottom of the drop, behind its outline.
    if ($tier -ge 4) {
        foreach ($d in @(@(-0.5, -1.27, .075), @(0.06, -1.3, .065), @(0.47, -1.16, .06))) {
            $x = $d[0]; $y1 = $d[1]; $w = $d[2]
            $dp = New-Object System.Drawing.Drawing2D.GraphicsPath
            $top = P ($x - $w * .7) -0.6; $c = P $x $y1; $rp = $w * $U
            $dp.AddLine($top, (P ($x - $w) $y1))
            $dp.AddArc([single]($c.X - $rp), [single]($c.Y - $rp), [single]($rp * 2), [single]($rp * 2), 180, -180)
            $dp.AddLine((P ($x + $w) $y1), (P ($x + $w * .7) -0.6))
            $dp.CloseFigure()
            $g.FillPath((VGrad (Bounds $dp) @((C (Mix $col $BLACK .45)), (C $col), (C (Mix $col $WHITE .2))) @(0, .6, 1)), $dp)
            $g.DrawPath((Pen $ink 240 2.4), $dp)
            $hl = P ($x - $w * .35) ($y1 + $w * .1); $hr = $w * .3 * $U
            $g.FillEllipse((Brush $WHITE 120), [single]($hl.X - $hr), [single]($hl.Y - $hr), [single]($hr * 2), [single]($hr * 2))
        }
    }
    # Soft drop shadow, then outline, rim, face.
    for ($k = 6; $k -ge 1 -and -not $NoShadow; $k--) {
        $g.FillPath((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(16, 0, 0, 0))), (DropPath (1.02 + $k * .018) 0 -0.04))
    }
    $g.FillPath((Brush $ink), (DropPath 1.07))
    $rim = DropPath 1.0
    if ($tier -ge 3) {
        # Black iron rim with a red sheen at the top.
        $g.FillPath((VGrad (Bounds $rim) @((C (Mix $col @(90, 84, 92) .55)), (C @(52, 48, 56)), (C @(20, 18, 22))) @(0, .45, 1)), $rim)
    }
    else {
        $g.FillPath((VGrad (Bounds $rim) @((C (Mix $col $WHITE .35)), (C $col), (C (Mix $col $BLACK .5))) @(0, .45, 1)), $rim)
    }
    $face = DropPath .84 0 -0.06
    $faceCols = if ($unranked) { @((C (Mix $col $BLACK .2)), (C (Mix $col $BLACK .35)), (C (Mix $col $BLACK .5))) } else { @((C (Mix $col $WHITE .12)), (C $col), (C (Mix $col $BLACK .55))) }
    $g.FillPath((VGrad (Bounds $face) $faceCols @(0, .45, 1)), $face)
    $g.DrawPath((Pen (Mix $col $BLACK .65) 170 3), $face)

    $state = $g.Save(); $g.SetClip($face)
    if ($tier -ge 1 -and $tier -le 5) {
        # Claw marks: three tapered slashes, dark with a light lower lip.
        foreach ($i in -1, 0, 1) {
            $x = $i * .2
            $cut = Poly @((P ($x + .3) (.25 - $i * .02)), (P ($x + .04) -0.28), (P ($x - .25) (-0.85 + $i * .03)), (P ($x - .05) -0.34))
            $g.FillPath((Brush (Mix $col $BLACK .8) 245), $cut)
            $g.DrawLine((Pen (Mix $col $WHITE .5) 170 2), (P ($x + .3) (.25 - $i * .02)), (P ($x - .25) (-0.85 + $i * .03)))
        }
    }
    if ($tier -ge 6) {
        # Demon star in a ring, glowing.
        $px = 0; $py = -0.42; $r = .4
        $glowPath = New-Object System.Drawing.Drawing2D.GraphicsPath
        $gc = P $px $py; $gr = .62 * $U
        $glowPath.AddEllipse([single]($gc.X - $gr), [single]($gc.Y - $gr), [single]($gr * 2), [single]($gr * 2))
        $gb = New-Object System.Drawing.Drawing2D.PathGradientBrush $glowPath
        $gb.CenterColor = C (Mix $col $WHITE .5) 150; $gb.SurroundColors = @(C $col 0)
        $g.FillPath($gb, $glowPath)
        $line = Pen (Mix $col $WHITE .7) 235 4.2
        $rp = $r * $U
        $g.DrawEllipse($line, [single]($gc.X - $rp), [single]($gc.Y - $rp), [single]($rp * 2), [single]($rp * 2))
        $pts = @()
        for ($i = 0; $i -lt 5; $i++) {
            $a = [math]::PI / 2 + 2 * [math]::PI * ($i * 2) / 5
            $pts += P ($px + [math]::Cos($a) * $r * .94) ($py + [math]::Sin($a) * $r * .94)
        }
        $g.DrawPolygon($line, [System.Drawing.PointF[]]$pts)
    }
    # Gloss: a curved light on the upper left, like light on liquid.
    if (-not $unranked) {
        $gl = New-Object System.Drawing.Drawing2D.GraphicsPath
        $gl.AddBezier((P -0.12 0.68), (P -0.42 0.35), (P -0.58 0.0), (P -0.55 -0.42))
        $gl.AddBezier((P -0.55 -0.42), (P -0.42 -0.05), (P -0.28 0.3), (P -0.12 0.68))
        $gl.CloseFigure()
        $g.FillPath((VGrad (Bounds $gl) @((C $WHITE 170), (C $WHITE 20)) ([single[]]@(0, 1))), $gl)
        $dot = P -0.36 -0.62; $dr = .06 * $U
        $g.FillEllipse((Brush $WHITE 120), [single]($dot.X - $dr), [single]($dot.Y - $dr), [single]($dr * 2), [single]($dr * 2))
    }
    $g.Restore($state)

    # Falling droplets (2+).
    if ($tier -ge 2) {
        foreach ($d in @(@(-0.98, -0.45, .2), @(0.95, -0.85, .16), @(0.98, 0.15, .12))) {
            $dp = DropPath $d[2] $d[0] $d[1]
            $g.FillPath((VGrad (Bounds $dp) @((C (Mix $col $WHITE .3)), (C (Mix $col $BLACK .35))) ([single[]]@(0, 1))), $dp)
            $g.DrawPath((Pen $ink 230 2), $dp)
        }
    }
    # Embers (7).
    if ($tier -ge 7) {
        $ember = Mix $col @(255, 200, 120) .5
        Spark $g -1.08 0.62 .1 $ember; Spark $g 1.12 -0.25 .09 $ember; Spark $g -0.72 -1.12 .08 $ember; Spark $g 0.62 1.15 .07 $ember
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
    $b.Save((Join-Path $OutDir "mastery-red-tide-$t.png"), [System.Drawing.Imaging.ImageFormat]::Png)
    if ($sheet) { $sg.DrawImage($b, 10 + $t * 150, 10, 140, 140); $sg.DrawImage($b, 10 + $t * 150 + 50, 152, 34, 34) }
    $b.Dispose()
    if ($t -ge 1) {
        $l = Locked $t
        $l.Save((Join-Path $OutDir "mastery-red-tide-$t-locked.png"), [System.Drawing.Imaging.ImageFormat]::Png)
        if ($sheet) { $sg.DrawImage($l, 10 + $t * 150, 195, 140, 140) }
        $l.Dispose()
    }
}
if ($sheet) { $sheet.Save($Preview, [System.Drawing.Imaging.ImageFormat]::Png); $sg.Dispose(); "preview: $Preview" }
"wrote mastery-red-tide-0..7.png to $OutDir"
