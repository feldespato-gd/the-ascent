param([string]$Out = "$PSScriptRoot\..\resources\banner.png")
# Generates resources/banner.png, the title banner at the top of about.md (shown there as
# "feldespato-gd.the-ascent/banner.png"; packed as a sprite in mod.json). The logo's world made wide: a
# red night over black mountains, a road of GD map dots climbing to GD's extreme face wearing the
# daily crown on the summit, and "The Ascent" in gjFont19 (the in-game title font) with the
# tagline in gjFont41. Drawn at UHD size (Geode's CLI makes the HD and SD copies).
Add-Type -AssemblyName System.Drawing

$res = "C:\Program Files (x86)\Steam\steamapps\common\Geometry Dash\Resources"
$W = 1600; $H = 400
$bmp = New-Object System.Drawing.Bitmap $W, $H
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = 'AntiAlias'
$g.InterpolationMode = 'HighQualityBicubic'
$g.PixelOffsetMode = 'HighQuality'
$g.Clear([System.Drawing.Color]::Transparent)

function Pt([float]$x, [float]$y) { New-Object System.Drawing.PointF $x, $y }
function Col([int]$r, [int]$gr, [int]$b, [int]$a = 255) { [System.Drawing.Color]::FromArgb($a, $r, $gr, $b) }
function Brush($c) { New-Object System.Drawing.SolidBrush $c }
function RoundRect([float]$x, [float]$y, [float]$w, [float]$h, [float]$r) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = $r * 2
    $p.AddArc($x, $y, $d, $d, 180, 90)
    $p.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $p.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $p.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $p.CloseFigure()
    return $p
}
$sheets = @{}
function Sprite([string]$sheet, [int]$x, [int]$y, [int]$w, [int]$h, [bool]$rotated) {
    if (-not $sheets[$sheet]) { $sheets[$sheet] = [System.Drawing.Bitmap]::FromFile("$res\$sheet") }
    $rw = if ($rotated) { $h } else { $w }; $rh = if ($rotated) { $w } else { $h }
    $crop = $sheets[$sheet].Clone((New-Object System.Drawing.Rectangle $x, $y, $rw, $rh), [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    if ($rotated) { $crop.RotateFlip([System.Drawing.RotateFlipType]::Rotate270FlipNone) }
    return $crop
}
function Glow([float]$x, [float]$y, [float]$r, $color, [int]$alpha) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddEllipse($x - $r, $y - $r, 2 * $r, 2 * $r)
    $b = New-Object System.Drawing.Drawing2D.PathGradientBrush $p
    $b.CenterColor = [System.Drawing.Color]::FromArgb($alpha, $color)
    $b.SurroundColors = @([System.Drawing.Color]::FromArgb(0, $color))
    $g.FillPath($b, $p)
}
function Tint([float]$r, [float]$gr, [float]$b, [float]$a = 1.0) {
    $m = New-Object System.Drawing.Imaging.ColorMatrix
    $m.Matrix00 = $r; $m.Matrix11 = $gr; $m.Matrix22 = $b; $m.Matrix33 = $a
    $attr = New-Object System.Drawing.Imaging.ImageAttributes
    $attr.SetColorMatrix($m)
    return $attr
}

# Text in a GD bitmap font (.fnt + sheet): glyphs cut from the sheet, with kerning, scaled to
# `height` = the font's line height, tinted. Returns the width when $draw is false.
$fonts = @{}
function LoadFont([string]$name) {
    if ($fonts[$name]) { return $fonts[$name] }
    $f = @{ chars = @{}; kern = @{}; sheet = [System.Drawing.Bitmap]::FromFile("$res\$name-uhd.png") }
    foreach ($line in Get-Content "$res\$name-uhd.fnt") {
        if ($line -match '^common lineHeight=(\d+) base=(\d+)') { $f.line = [int]$Matches[1]; $f.base = [int]$Matches[2] }
        elseif ($line -match '^char id=(\d+)\s+x=(\d+)\s+y=(\d+)\s+width=(\d+)\s+height=(\d+)\s+xoffset=(-?\d+)\s+yoffset=(-?\d+)\s+xadvance=(-?\d+)') {
            $f.chars[[int]$Matches[1]] = @{ x = [int]$Matches[2]; y = [int]$Matches[3]; w = [int]$Matches[4]; h = [int]$Matches[5]; ox = [int]$Matches[6]; oy = [int]$Matches[7]; adv = [int]$Matches[8] }
        }
        elseif ($line -match '^kerning first=(\d+)\s+second=(\d+)\s+amount=(-?\d+)') { $f.kern["$($Matches[1])-$($Matches[2])"] = [int]$Matches[3] }
    }
    $fonts[$name] = $f
    return $f
}
function Text([string]$font, [string]$text, [float]$x, [float]$y, [float]$height, $attr, [float]$spacing = 0, [bool]$draw = $true) {
    $f = LoadFont $font
    $k = $height / $f.line
    $cx = $x; $prev = 0
    foreach ($ch in $text.ToCharArray()) {
        $id = [int]$ch
        $c = $f.chars[$id]
        if (-not $c) { continue }
        if ($prev -and $f.kern["$prev-$id"]) { $cx += $f.kern["$prev-$id"] * $k }
        if ($draw -and $c.w -gt 0) {
            $dst = New-Object System.Drawing.RectangleF ($cx + $c.ox * $k), ($y + $c.oy * $k), ($c.w * $k), ($c.h * $k)
            $g.DrawImage($f.sheet, [System.Drawing.Rectangle]::Round($dst), $c.x, $c.y, $c.w, $c.h, [System.Drawing.GraphicsUnit]::Pixel, $attr)
        }
        $cx += $c.adv * $k + $spacing
        $prev = $id
    }
    return $cx - $x
}

$black = Col 6 2 8
$m = 10
$block = RoundRect $m $m ($W - 2*$m) ($H - 2*$m) 56
$rect = New-Object System.Drawing.RectangleF $m, $m, ($W - 2*$m), ($H - 2*$m)
$g.FillPath((New-Object System.Drawing.Drawing2D.LinearGradientBrush $rect, (Col 64 8 14), (Col 12 4 16), 90), $block)
$g.SetClip($block)

# The summit on the right, the sky glowing red behind it.
$sx = 1260; $sy = 178
Glow $sx ($sy - 10) 420 (Col 255 40 20) 140
Glow $sx ($sy - 20) 200 (Col 255 120 40) 80

$rnd = New-Object System.Random 11
for ($i = 0; $i -lt 90; $i++) {
    $x = $rnd.Next(30, $W - 30); $y = $rnd.Next(25, 240)
    if ([math]::Abs($x - $sx) -lt 220) { continue }
    $s = 2 + $rnd.NextDouble() * 3.5
    $g.FillEllipse((Brush (Col 255 220 210 ($rnd.Next(50, 150)))), $x, $y, $s, $s)
}

# Far ranges across the whole banner, then the black massif rising to the summit.
$far = [System.Drawing.PointF[]]@((Pt 0 300), (Pt 90 262), (Pt 170 288), (Pt 270 236), (Pt 360 272), (Pt 470 244), (Pt 580 280), (Pt 700 230), (Pt 820 268), (Pt 930 222), (Pt 1040 250), (Pt $sx 196), (Pt 1400 240), (Pt 1490 214), (Pt $W 262), (Pt $W $H), (Pt 0 $H))
$g.FillPolygon((Brush (Col 48 10 22)), $far)
$peak = [System.Drawing.PointF[]]@((Pt 0 352), (Pt 140 322), (Pt 260 340), (Pt 400 300), (Pt 520 326), (Pt 680 290), (Pt 800 318), (Pt 960 262), (Pt 1040 284), (Pt $sx 206), (Pt 1340 260), (Pt 1400 250), (Pt 1490 300), (Pt $W 290), (Pt $W $H), (Pt 0 $H))
$g.FillPolygon((Brush $black), $peak)

# The road: GD map dots from the far left, along the ridges and up to the summit, red where
# traveled, pale ahead.
$dot = Sprite "GJ_GameSheet03-uhd.png" 4015 330 30 32 $false
$path = New-Object System.Drawing.Drawing2D.GraphicsPath
$path.AddCurve([System.Drawing.PointF[]]@((Pt 40 384), (Pt 320 366), (Pt 640 352), (Pt 900 340), (Pt 1110 330), (Pt 1180 286), (Pt 1120 246), (Pt 1200 214), (Pt $sx 224)), 0.5)
$path.Flatten((New-Object System.Drawing.Drawing2D.Matrix), 0.25)
$pts = $path.PathPoints
$len = 0.0; $acc = @(0.0)
for ($i = 1; $i -lt $pts.Length; $i++) { $len += [math]::Sqrt([math]::Pow($pts[$i].X - $pts[$i-1].X, 2) + [math]::Pow($pts[$i].Y - $pts[$i-1].Y, 2)); $acc += $len }
$step = 26.0; $k = 0
$red = Tint 1.0 .35 .2
$pale = Tint 1.0 .9 .85 .85
for ($d = 0.0; $d -le $len; $d += $step) {
    while ($k -lt $acc.Length - 2 -and $acc[$k + 1] -lt $d) { $k++ }
    $t = if ($acc[$k + 1] -gt $acc[$k]) { ($d - $acc[$k]) / ($acc[$k + 1] - $acc[$k]) } else { 0 }
    $x = $pts[$k].X + ($pts[$k + 1].X - $pts[$k].X) * $t
    $y = $pts[$k].Y + ($pts[$k + 1].Y - $pts[$k].Y) * $t
    $traveled = $d -lt $len * .6
    $s = if ($traveled) { 17.0 } else { 14.0 }
    if ($traveled) { Glow $x $y 16 (Col 255 60 30) 70 }
    $dst = New-Object System.Drawing.Rectangle ([int]($x - $s / 2)), ([int]($y - $s / 2)), ([int]$s), ([int]$s)
    $g.DrawImage($dot, $dst, 0, 0, $dot.Width, $dot.Height, [System.Drawing.GraphicsUnit]::Pixel, $(if ($traveled) { $red } else { $pale }))
}

# Embers rising around the summit.
for ($i = 0; $i -lt 40; $i++) {
    $x = $sx + ($rnd.NextDouble() - .5) * 560; $y = 30 + $rnd.NextDouble() * 220
    $s = 3 + $rnd.NextDouble() * 4
    $g.FillEllipse((Brush (Col 255 (120 + $rnd.Next(0, 90)) 40 ($rnd.Next(90, 220)))), $x, $y, $s, $s)
}

# The title on the left: "The Ascent" in gold over a soft dark shadow, the tagline under it.
$tx = 110
$titleH = 190
$tw = Text "gjFont19" "The Ascent" 0 0 $titleH $null 0 $false
Glow ($tx + $tw / 2) 150 ($tw * .62) (Col 0 0 0) 150
Text "gjFont19" "The Ascent" ($tx + 5) 52 $titleH (Tint 0 0 0 .8) | Out-Null
Text "gjFont19" "The Ascent" $tx 46 $titleH (Tint 1.0 .84 .45) | Out-Null
$tagH = 50
$tagW = Text "gjFont41" "ROADMAPS TO LEGENDARY DEMONS" 0 0 $tagH $null 3 $false
$tagX = $tx + ($tw - $tagW) / 2
Text "gjFont41" "ROADMAPS TO LEGENDARY DEMONS" ($tagX + 3) 231 $tagH (Tint 0 0 0 .8) 3 | Out-Null
Text "gjFont41" "ROADMAPS TO LEGENDARY DEMONS" $tagX 228 $tagH (Tint .86 .78 1.0) 3 | Out-Null
# A fading gold line with a diamond between them, like the select screen's header.
$ly = 214; $lx0 = $tx + 20; $lx1 = $tx + $tw - 20
$lineRect = New-Object System.Drawing.RectangleF $lx0, ($ly - 2), ($lx1 - $lx0), 4
$lb = New-Object System.Drawing.Drawing2D.LinearGradientBrush $lineRect, (Col 230 180 90 0), (Col 230 180 90 0), 0
$blend = New-Object System.Drawing.Drawing2D.ColorBlend 3
$blend.Colors = @((Col 230 180 90 0), (Col 230 180 90 220), (Col 230 180 90 0))
$blend.Positions = @(0.0, 0.5, 1.0)
$lb.InterpolationColors = $blend
$g.FillRectangle($lb, $lineRect)
$cx = ($lx0 + $lx1) / 2
$g.FillPolygon((Brush (Col 240 195 100)), [System.Drawing.PointF[]]@((Pt $cx ($ly - 9)), (Pt ($cx + 9) $ly), (Pt $cx ($ly + 9)), (Pt ($cx - 9) $ly)))
$g.ResetClip()

# The goal: GD's extreme demon face with the daily crown, a hot glow behind it.
Glow $sx ($sy - 5) 150 (Col 255 70 30) 200
$face = Sprite "GJ_GameSheet03-uhd.png" 3655 902 160 134 $true
$crown = Sprite "GJ_GameSheet04-uhd.png" 1820 76 327 218 $true
$fw = 200.0; $fh = $fw * $face.Height / $face.Width
$fx = $sx - $fw / 2; $fy = $sy - $fh / 2
$g.DrawImage($face, [float]$fx, [float]$fy, [float]$fw, [float]$fh)
$cw = 108.0; $ch = $cw * $crown.Height / $crown.Width
$g.DrawImage($crown, [float]($sx - $cw / 2), [float]($fy - $ch * .5), [float]$cw, [float]$ch)

# Outline: black, with a thin red edge inside.
$g.DrawPath((New-Object System.Drawing.Pen $black, 16), $block)
$inner = RoundRect ($m + 8) ($m + 8) ($W - 2*$m - 16) ($H - 2*$m - 16) 48
$g.DrawPath((New-Object System.Drawing.Pen (Col 150 25 25 180), 3), $inner)

$g.Dispose()
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
foreach ($s in $sheets.Values) { $s.Dispose() }
foreach ($f in $fonts.Values) { $f.sheet.Dispose() }
"saved $Out"
