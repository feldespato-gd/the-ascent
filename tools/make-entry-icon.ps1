param([string]$Out = "$PSScriptRoot\..\resources\entry-icon.png")
# Generates resources/entry-icon.png: the Create-menu button (createEntryIcon in src/main.cpp) as
# an image, for the mod page (about.md shows it inline where it says where to find the mod).
# Same geometry and colors as the game: a pointy-top hexagon of radius 20 points with a dark
# outline, a gold gradient rim and a dark red inside, a soft drop shadow, and GD's extreme face
# (cut from the installed game's sheet). Drawn at 6 px per point. Keep it in step with main.cpp.
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'

$res = "C:\Program Files (x86)\Steam\steamapps\common\Geometry Dash\Resources"
$S = 6.0                       # px per point
$R = 20.0                      # outer radius, points
$box = $R * 2 + 4              # the button's size, points
$SIZE = [int]($box * $S)
$cx = ($box / 2 + .5); $cy = ($box / 2 + 1)   # center, points, y up

function Px([double]$x, [double]$y) { New-Object System.Drawing.PointF ([single]($x * $S)), ([single](($box - $y) * $S)) }
function Hex([double]$x, [double]$y, [double]$r) {
    $pts = for ($i = 0; $i -lt 6; $i++) { $a = [math]::PI / 3 * $i + [math]::PI / 2; Px ($x + [math]::Cos($a) * $r) ($y + [math]::Sin($a) * $r) }
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath; $p.AddPolygon([System.Drawing.PointF[]]$pts); $p
}
function Fill($g, $path, [int[]]$bottom, [int[]]$top, [int]$a = 255) {
    $r = $path.GetBounds(); $r.Inflate(1, 1)
    $b = New-Object System.Drawing.Drawing2D.LinearGradientBrush ($r, [System.Drawing.Color]::FromArgb($a, $top[0], $top[1], $top[2]), [System.Drawing.Color]::FromArgb($a, $bottom[0], $bottom[1], $bottom[2]), [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
    $g.FillPath($b, $path)
}

$bmp = New-Object System.Drawing.Bitmap $SIZE, $SIZE, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = 'AntiAlias'; $g.InterpolationMode = 'HighQualityBicubic'; $g.PixelOffsetMode = 'HighQuality'

Fill $g (Hex ($cx + .8) ($cy - 1.6) $R) @(0, 0, 0) @(0, 0, 0) 115      # the drop shadow
Fill $g (Hex $cx $cy $R) @(20, 10, 4) @(20, 10, 4)                     # outline
Fill $g (Hex $cx $cy ($R * .93)) @(185, 115, 25) @(255, 225, 125)      # gold rim
Fill $g (Hex $cx $cy ($R * .78)) @(30, 4, 10) @(110, 14, 22)           # inside

# GD's extreme face (diffIcon_10_btn_001.png: uhd, 160x134 trimmed from 160x144, offset (0, 5),
# stored rotated), R * 1.33 points wide, centered 0.4 points below the hexagon's center.
$sheet = [System.Drawing.Bitmap]::FromFile("$res\GJ_GameSheet03-uhd.png")
$face = $sheet.Clone((New-Object System.Drawing.Rectangle 3655, 902, 134, 160), [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$face.RotateFlip([System.Drawing.RotateFlipType]::Rotate270FlipNone)
$sheet.Dispose()
$k = $R * 1.33 * $S / 160      # px per source px
$fc = Px $cx ($cy - .4)
$w = 160 * $k; $h = 134 * $k
$g.DrawImage($face, [single]($fc.X - $w / 2), [single]($fc.Y - 5 * $k - $h / 2), [single]$w, [single]$h)

$g.Dispose()
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
"wrote $Out"
