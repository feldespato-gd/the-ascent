param([string]$Out = "$PSScriptRoot\..\logo.png")
# Generates logo.png: a dark mountain at night with a road of GD map dots climbing it, and GD's
# extreme demon face wearing the daily crown (the in-game entry button) burning on the summit.
# "Roadmaps to legendary demons." Sprites come from the installed game's sheets.
Add-Type -AssemblyName System.Drawing

$res = "C:\Program Files (x86)\Steam\steamapps\common\Geometry Dash\Resources"
$size = 336
$bmp = New-Object System.Drawing.Bitmap $size, $size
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
# A sprite cut from a GD sheet (uhd). Rotated frames are stored turned 90 degrees clockwise.
$sheets = @{}
function Sprite([string]$sheet, [int]$x, [int]$y, [int]$w, [int]$h, [bool]$rotated) {
    if (-not $sheets[$sheet]) { $sheets[$sheet] = [System.Drawing.Bitmap]::FromFile("$res\$sheet") }
    $rw = if ($rotated) { $h } else { $w }; $rh = if ($rotated) { $w } else { $h }
    $crop = $sheets[$sheet].Clone((New-Object System.Drawing.Rectangle $x, $y, $rw, $rh), [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    if ($rotated) { $crop.RotateFlip([System.Drawing.RotateFlipType]::Rotate270FlipNone) }
    return $crop
}
# A soft radial glow.
function Glow([float]$x, [float]$y, [float]$r, $color, [int]$alpha) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddEllipse($x - $r, $y - $r, 2 * $r, 2 * $r)
    $b = New-Object System.Drawing.Drawing2D.PathGradientBrush $p
    $b.CenterColor = [System.Drawing.Color]::FromArgb($alpha, $color)
    $b.SurroundColors = @([System.Drawing.Color]::FromArgb(0, $color))
    $g.FillPath($b, $p)
}
$black = Col 6 2 8

# Block: near-black night, a deep red sky glowing behind the summit.
$m = 22
$block = RoundRect $m $m ($size - 2*$m) ($size - 2*$m) 44
$rect = New-Object System.Drawing.RectangleF $m, $m, ($size - 2*$m), ($size - 2*$m)
$g.FillPath((New-Object System.Drawing.Drawing2D.LinearGradientBrush $rect, (Col 70 8 14), (Col 14 4 18), 90), $block)
$g.SetClip($block)
Glow 168 120 150 (Col 255 40 20) 150
Glow 168 110 80 (Col 255 120 40) 90

# Faint stars in the upper corners.
$rnd = New-Object System.Random 7
for ($i = 0; $i -lt 26; $i++) {
    $x = $rnd.Next(30, 306); $y = $rnd.Next(30, 170)
    if ([math]::Abs($x - 168) -lt 80 -and $y -gt 40) { continue }
    $s = 1 + $rnd.NextDouble() * 1.6
    $g.FillEllipse((Brush (Col 255 220 210 ($rnd.Next(60, 160)))), $x, $y, $s, $s)
}

# Far ranges, then the main mountain: sharp black peaks rising to the summit in the middle.
$far = [System.Drawing.PointF[]]@((Pt 0 236), (Pt 40 204), (Pt 70 222), (Pt 104 182), (Pt 128 200), (Pt 168 168), (Pt 210 196), (Pt 236 178), (Pt 270 210), (Pt 300 190), (Pt 336 224), (Pt 336 336), (Pt 0 336))
$g.FillPolygon((Brush (Col 48 10 22)), $far)
$peak = [System.Drawing.PointF[]]@((Pt 0 292), (Pt 46 262), (Pt 70 270), (Pt 112 214), (Pt 128 222), (Pt 168 150), (Pt 206 214), (Pt 222 206), (Pt 262 258), (Pt 288 250), (Pt 336 290), (Pt 336 336), (Pt 0 336))
$g.FillPolygon((Brush $black), $peak)

# The road: GD map dots switchbacking up to the summit, lit red where traveled, pale ahead.
$dot = Sprite "GJ_GameSheet03-uhd.png" 4015 330 30 32 $false
$path = New-Object System.Drawing.Drawing2D.GraphicsPath
$path.AddCurve([System.Drawing.PointF[]]@((Pt 60 330), (Pt 120 300), (Pt 236 286), (Pt 206 252), (Pt 128 240), (Pt 150 206), (Pt 168 178)), 0.5)
$path.Flatten((New-Object System.Drawing.Drawing2D.Matrix), 0.25)
$pts = $path.PathPoints
$len = 0.0; $acc = @(0.0)
for ($i = 1; $i -lt $pts.Length; $i++) { $len += [math]::Sqrt([math]::Pow($pts[$i].X - $pts[$i-1].X, 2) + [math]::Pow($pts[$i].Y - $pts[$i-1].Y, 2)); $acc += $len }
$step = 13.0; $k = 0
for ($d = 0.0; $d -le $len; $d += $step) {
    while ($k -lt $acc.Length - 2 -and $acc[$k + 1] -lt $d) { $k++ }
    $t = if ($acc[$k + 1] -gt $acc[$k]) { ($d - $acc[$k]) / ($acc[$k + 1] - $acc[$k]) } else { 0 }
    $x = $pts[$k].X + ($pts[$k + 1].X - $pts[$k].X) * $t
    $y = $pts[$k].Y + ($pts[$k + 1].Y - $pts[$k].Y) * $t
    $traveled = $d -lt $len * .55
    $s = if ($traveled) { 9.0 } else { 7.5 }
    $tint = New-Object System.Drawing.Imaging.ColorMatrix
    if ($traveled) { $tint.Matrix00 = 1.0; $tint.Matrix11 = .35; $tint.Matrix22 = .2 } else { $tint.Matrix00 = 1.0; $tint.Matrix11 = .9; $tint.Matrix22 = .85; $tint.Matrix33 = .85 }
    $attr = New-Object System.Drawing.Imaging.ImageAttributes
    $attr.SetColorMatrix($tint)
    if ($traveled) { Glow $x $y 9 (Col 255 60 30) 70 }
    $dst = New-Object System.Drawing.Rectangle ([int]($x - $s / 2)), ([int]($y - $s / 2)), ([int]$s), ([int]$s)
    $g.DrawImage($dot, $dst, 0, 0, $dot.Width, $dot.Height, [System.Drawing.GraphicsUnit]::Pixel, $attr)
}

# Embers rising from the summit.
for ($i = 0; $i -lt 22; $i++) {
    $x = 168 + ($rnd.NextDouble() - .5) * 220; $y = 40 + $rnd.NextDouble() * 170
    $s = 1.5 + $rnd.NextDouble() * 2.5
    $g.FillEllipse((Brush (Col 255 (120 + $rnd.Next(0, 90)) 40 ($rnd.Next(90, 220)))), $x, $y, $s, $s)
}
$g.ResetClip()

# The goal: GD's extreme demon face with the daily crown, a hot glow behind it.
Glow 168 112 74 (Col 255 70 30) 200
$face = Sprite "GJ_GameSheet03-uhd.png" 3655 902 160 134 $true
$crown = Sprite "GJ_GameSheet04-uhd.png" 1820 76 327 218 $true
$fw = 142.0; $fh = $fw * $face.Height / $face.Width
$fx = 168 - $fw / 2; $fy = 122 - $fh / 2
$g.DrawImage($face, [float]$fx, [float]$fy, [float]$fw, [float]$fh)
$cw = 76.0; $ch = $cw * $crown.Height / $crown.Width
$g.DrawImage($crown, [float](168 - $cw / 2), [float]($fy - $ch * .5), [float]$cw, [float]$ch)

# Outline: black, with a thin red edge inside.
$g.DrawPath((New-Object System.Drawing.Pen $black, 14), $block)
$inner = RoundRect ($m + 6) ($m + 6) ($size - 2*$m - 12) ($size - 2*$m - 12) 38
$g.DrawPath((New-Object System.Drawing.Pen (Col 150 25 25 180), 2), $inner)

$g.Dispose()
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
foreach ($s in $sheets.Values) { $s.Dispose() }
"saved $Out"
