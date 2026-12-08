param([string]$Out = "$PSScriptRoot\..\resources\campaign-star.png")
# Generates resources/campaign-star.png: GD's big star (GJ_bigStar_001, the Featured star)
# recolored violet, so campaign stars don't read as GD's own level stars. Each pixel keeps its
# brightness: dark parts go from black to the violet, bright parts from the violet to white, so
# the bevel, shine and outline stay smooth. Same canvas as GD's frame (uhd, untrimmed), so it can
# replace GJ_bigStar_001 one for one.
Add-Type -AssemblyName System.Drawing

$res = "C:\Program Files (x86)\Steam\steamapps\common\Geometry Dash\Resources"
$violet = @(160, 85, 255)
$mid = 0.72   # brightness that maps exactly onto the violet

$sheet = [System.Drawing.Bitmap]::FromFile("$res\GJ_GameSheet03-uhd.png")
# GJ_bigStar_001.png in GJ_GameSheet03-uhd.plist: rect {0,2999} 182x186, rotated,
# source size 184x198, offset {0,-4}.
$star = $sheet.Clone((New-Object System.Drawing.Rectangle 0, 2999, 186, 182), [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$star.RotateFlip([System.Drawing.RotateFlipType]::Rotate270FlipNone)

$bmp = New-Object System.Drawing.Bitmap 184, 198
$ox = 1; $oy = 6 + 4   # centered, then the frame's offset (-4 = 4 px lower)
for ($y = 0; $y -lt $star.Height; $y++) {
    for ($x = 0; $x -lt $star.Width; $x++) {
        $p = $star.GetPixel($x, $y)
        if ($p.A -eq 0) { continue }
        $l = (0.299 * $p.R + 0.587 * $p.G + 0.114 * $p.B) / 255
        $c = if ($l -le $mid) {
            $t = $l / $mid; @(($violet[0] * $t), ($violet[1] * $t), ($violet[2] * $t))
        } else {
            $t = ($l - $mid) / (1 - $mid); @(0..2 | ForEach-Object { $violet[$_] + (255 - $violet[$_]) * $t })
        }
        $bmp.SetPixel($x + $ox, $y + $oy, [System.Drawing.Color]::FromArgb($p.A,
            [int][math]::Min(255, $c[0]), [int][math]::Min(255, $c[1]), [int][math]::Min(255, $c[2])))
    }
}
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
"wrote $Out"
