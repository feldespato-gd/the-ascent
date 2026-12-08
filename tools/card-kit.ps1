# Shared pieces for the pre-drawn card frames (tools/make-card-<id>.ps1, dot-sourced by them).
# A frame is 616 x 816 px: the 150 x 200 point card plus its 2-point rim, at 4 px per point. Card
# point (x, y) (origin bottom-left, as in createCard) = px ((x + 2) * 4, (202 - y) * 4). The banner
# window (x 4-146, y 92-196, radius 7) is cut out; the game puts the frame over the banner and the
# live content over the frame. Layout to keep clear: title y ~184, goal face y ~136, "ROAD TO" 84,
# goal name 69, demons bar 46-52 (x 12-138), chapters line 35.5, footer plate up to y 25 with the
# mastery badge at (17, 14) and the stars on the right.
# Mind PowerShell's case-insensitive names: never use $px, $card_w... for locals (see the constants).
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'

$PXS = 4.0                                      # px per point
$CARD_W = 154; $CARD_H = 204                    # the card plus its rim, points
$BX0 = 4; $BX1 = 146; $BY0 = 92; $BY1 = 196     # the banner window

function P([double]$x, [double]$y) { New-Object System.Drawing.PointF ([single](($x + 2) * $PXS)), ([single]((202 - $y) * $PXS)) }
function C([double[]]$rgb, [int]$a = 255) { [System.Drawing.Color]::FromArgb([math]::Min(255, [math]::Max(0, $a)), [int][math]::Round([math]::Min(255, [math]::Max(0, $rgb[0]))), [int][math]::Round([math]::Min(255, [math]::Max(0, $rgb[1]))), [int][math]::Round([math]::Min(255, [math]::Max(0, $rgb[2])))) }
function Mix([double[]]$a, [double[]]$b, [double]$t) { @(($a[0] + ($b[0] - $a[0]) * $t), ($a[1] + ($b[1] - $a[1]) * $t), ($a[2] + ($b[2] - $a[2]) * $t)) }
function Brush([double[]]$rgb, [int]$a = 255) { New-Object System.Drawing.SolidBrush (C $rgb $a) }
function Pen([double[]]$rgb, [int]$a, [double]$width) { $p = New-Object System.Drawing.Pen ((C $rgb $a), [single]($width * $PXS)); $p.LineJoin = 'Round'; $p.StartCap = 'Round'; $p.EndCap = 'Round'; $p }
function RRect([double]$x0, [double]$y0, [double]$x1, [double]$y1, [double]$r) {
    $tl = P $x0 $y1; $br = P $x1 $y0; $d = $r * 2 * $PXS
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddArc($tl.X, $tl.Y, $d, $d, 180, 90)
    $p.AddArc($br.X - $d, $tl.Y, $d, $d, 270, 90)
    $p.AddArc($br.X - $d, $br.Y - $d, $d, $d, 0, 90)
    $p.AddArc($tl.X, $br.Y - $d, $d, $d, 90, 90)
    $p.CloseFigure(); $p
}
# A polygon from a flat list of card points: x0, y0, x1, y1, ...
function Poly([double[]]$xy) {
    $pts = for ($i = 0; $i -lt $xy.Count; $i += 2) { P $xy[$i] $xy[$i + 1] }
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddPolygon([System.Drawing.PointF[]]$pts); $p
}
function Pts([double[]]$xy) { [System.Drawing.PointF[]]$(for ($i = 0; $i -lt $xy.Count; $i += 2) { P $xy[$i] $xy[$i + 1] }) }
function VGrad($path, $colors, [single[]]$stops) {
    $r = $path.GetBounds(); $r.Inflate(1, 1)
    $b = New-Object System.Drawing.Drawing2D.LinearGradientBrush ($r, $colors[0], $colors[-1], [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
    $blend = New-Object System.Drawing.Drawing2D.ColorBlend $colors.Count
    $blend.Colors = $colors; $blend.Positions = $stops
    $b.InterpolationColors = $blend; $b
}
function Fill3($path, [double[]]$top, [double[]]$mid, [double[]]$bottom) { $g.FillPath((VGrad $path @((C $top), (C $mid), (C $bottom)) @(0, .5, 1)), $path) }
function Glow([double]$x, [double]$y, [double]$r, [double[]]$col, [int]$a, [double]$sy = 1) {
    $c = P $x $y; $rx = $r * $PXS; $ry = $r * $PXS * $sy
    $e = New-Object System.Drawing.Drawing2D.GraphicsPath
    $e.AddEllipse([single]($c.X - $rx), [single]($c.Y - $ry), [single]($rx * 2), [single]($ry * 2))
    $b = New-Object System.Drawing.Drawing2D.PathGradientBrush $e
    $b.CenterColor = C $col $a; $b.SurroundColors = @(C $col 0)
    $g.FillPath($b, $e)
}
function Disc([double]$x, [double]$y, [double]$r, $brush) {
    $c = P $x $y; $rp = $r * $PXS
    $g.FillEllipse($brush, [single]($c.X - $rp), [single]($c.Y - $rp), [single]($rp * 2), [single]($rp * 2))
}
function Ring([double]$x, [double]$y, [double]$r, $pen) {
    $c = P $x $y; $rp = $r * $PXS
    $g.DrawEllipse($pen, [single]($c.X - $rp), [single]($c.Y - $rp), [single]($rp * 2), [single]($rp * 2))
}
# A glowing line: a wide faint glow, then the core.
function GlowLine([double[]]$xy, [double[]]$glow, [double[]]$core, [double]$width = .4, [int]$ga = 80) {
    $pts = Pts $xy
    $g.DrawLines((Pen $glow $ga ($width * 4)), $pts)
    $g.DrawLines((Pen $core 230 $width), $pts)
}

function New-Card([int]$seed) {
    $script:rnd = New-Object System.Random $seed
    $script:bmp = New-Object System.Drawing.Bitmap ([int]($CARD_W * $PXS)), ([int]($CARD_H * $PXS)), ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $script:g = [System.Drawing.Graphics]::FromImage($script:bmp)
    $script:g.SmoothingMode = 'AntiAlias'; $script:g.PixelOffsetMode = 'HighQuality'; $script:g.InterpolationMode = 'HighQualityBicubic'
    $script:outer = RRect -2 -2 152 202 11
    $script:inner = RRect 2.5 2.5 147.5 197.5 7.5
    $script:window = RRect $BX0 $BY0 $BX1 $BY1 7
}
# The rim: lit a little on top, dark at the bottom, a black outline and a faint highlight.
function Draw-Rim([double[]]$hi, [double[]]$mid, [double[]]$lo, [double[]]$bottom) {
    $g.FillPath((VGrad $outer @((C $hi), (C $mid), (C $lo), (C $bottom)) @(0, .08, .6, 1)), $outer)
    $g.DrawPath((Pen @(0, 0, 0) 255 1.1), $outer)
    $g.DrawPath((Pen (Mix $hi @(255, 255, 255) .2) 70 .4), (RRect -1.2 -1.2 151.2 201.2 10.2))
}
# The body: a vertical gradient with grain (light and dark specks).
function Draw-Body([double[]]$top, [double[]]$mid, [double[]]$bottom, [double[]]$speck, [int]$grain = 2600) {
    $g.FillPath((VGrad $inner @((C $top), (C $mid), (C $bottom)) @(0, .55, 1)), $inner)
    $g.SetClip($inner)
    for ($i = 0; $i -lt $grain; $i++) {
        $x = $rnd.NextDouble() * 150; $y = $rnd.NextDouble() * 200
        $dot = .25 + $rnd.NextDouble() * .7
        $col = if ($rnd.NextDouble() -lt .45) { $speck } else { @(0, 0, 0) }
        Disc $x $y $dot (Brush $col ($rnd.Next(14, 46)))
    }
    $g.ResetClip()
}
# The seam between the rim and the body: a glow, a dark groove, a thin light line.
function Draw-Seam([double[]]$glow, [double[]]$dark, [double[]]$line, [int]$la = 200) {
    $g.DrawPath((Pen $glow 70 2.4), $inner)
    $g.DrawPath((Pen $dark 255 1.0), $inner)
    $g.DrawPath((Pen $line $la .4), (RRect 2.1 2.1 147.9 197.9 7.9))
}
# The footer plate behind the mastery row (up to y 25), with a line on top unless -NoLine.
function Draw-Footer([double[]]$top, [double[]]$mid, [double[]]$bottom, [double[]]$glow, [double[]]$dark, [double[]]$line, [switch]$NoLine) {
    $foot = RRect 2.5 2.5 147.5 25 7.5
    $g.SetClip($inner)
    $g.FillPath((VGrad $foot @((C $top), (C $mid), (C $bottom)) @(0, .4, 1)), $foot)
    $g.ResetClip()
    if ($NoLine) { return }
    $g.DrawLine((Pen $glow 60 2), (P 6 25), (P 144 25))
    $g.DrawLine((Pen $dark 255 .9), (P 6 25), (P 144 25))
    $g.DrawLine((Pen $line 170 .35), (P 10 25.25), (P 140 25.25))
}
function Rivet([double]$x, [double]$y, [double[]]$dark, [double[]]$light, [double]$r = 1.3) {
    Disc $x $y $r (Brush $dark)
    Disc ($x - .2) ($y + .2) ($r * .7) (Brush $light)
}
# The banner window: a frame around it, then the hole, then a thin line just inside its edge.
function Cut-Window([double[]]$frameDark, [double[]]$frame, [double[]]$glow, [double[]]$line, [int]$la = 230) {
    $g.FillPath((Brush $frameDark), (RRect ($BX0 - 1.6) ($BY0 - 1.6) ($BX1 + 1.6) ($BY1 + 1.6) 8.4))
    $g.FillPath((Brush $frame), (RRect ($BX0 - 1.0) ($BY0 - 1.0) ($BX1 + 1.0) ($BY1 + 1.0) 7.8))
    $g.CompositingMode = 'SourceCopy'
    $g.FillPath((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::Transparent)), $window)
    $g.CompositingMode = 'SourceOver'
    $edge = RRect ($BX0 + .3) ($BY0 + .3) ($BX1 - .3) ($BY1 - .3) 6.7
    $g.DrawPath((Pen $glow 90 1.6), $edge)
    $g.DrawPath((Pen $line $la .45), $edge)
}
# Corner pieces are clipped to the rounded outline; call
# End-Corners after them to restore the outline.
function Begin-Corners { $g.SetClip($outer) }
function End-Corners { $g.ResetClip(); $g.DrawPath((Pen @(0, 0, 0) 255 1.1), $outer) }
# The L-shaped corner plate of the four corners (sx, sy = which way is inward).
function CornerPlate([double]$x, [double]$y, [int]$sx, [int]$sy, [double]$len, [double]$thick, [double[]]$hi, [double[]]$mid, [double[]]$lo) {
    $pl = Poly @($x, $y, ($x + $sx * $len), $y, ($x + $sx * ($len - $thick)), ($y + $sy * $thick), ($x + $sx * ($thick + 4)), ($y + $sy * $thick), ($x + $sx * $thick), ($y + $sy * ($thick + 4)), ($x + $sx * $thick), ($y + $sy * ($len - $thick)), $x, ($y + $sy * $len))
    Fill3 $pl $hi $mid $lo
    $g.DrawPath((Pen @(0, 0, 0) 255 .55), $pl)
}
$CORNERS = @(@(-2, 202, 1, -1), @(152, 202, -1, -1), @(-2, -2, 1, 1), @(152, -2, -1, 1))

function Save-Card([string]$out) {
    $g.Dispose()
    $bmp.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
    "wrote $out"
}
# A mockup at half size: the banner's background tinted behind the window, stand-in texts.
function Save-Preview([string]$file, [int]$bgId, [double[]]$bgTint, [string]$title, [string]$goal, [double[]]$titleCol, [double[]]$barCol) {
    if (-not $file) { return }
    $k = 2.0; $sc = $PXS / $k
    $pv = New-Object System.Drawing.Bitmap ([int](($CARD_W + 20) * $sc)), ([int](($CARD_H + 20) * $sc))
    $pg = [System.Drawing.Graphics]::FromImage($pv)
    $pg.SmoothingMode = 'AntiAlias'; $pg.InterpolationMode = 'HighQualityBicubic'
    $pg.Clear((C @(40, 30, 60)))
    $ox = 10 * $sc; $oy = 10 * $sc
    $bg = [System.Drawing.Bitmap]::FromFile("C:\Program Files (x86)\Steam\steamapps\common\Geometry Dash\Resources\game_bg_{0:00}_001-uhd.png" -f $bgId)
    $wx = ($BX0 + 2) * $sc + $ox; $wy = (202 - $BY1) * $sc + $oy
    $ww = ($BX1 - $BX0) * $sc; $wh = ($BY1 - $BY0) * $sc
    $ia = New-Object System.Drawing.Imaging.ImageAttributes
    $cm = New-Object System.Drawing.Imaging.ColorMatrix
    $cm.Matrix00 = $bgTint[0] / 255 * .8; $cm.Matrix11 = $bgTint[1] / 255 * .8; $cm.Matrix22 = $bgTint[2] / 255 * .8
    $ia.SetColorMatrix($cm)
    $pg.DrawImage($bg, (New-Object System.Drawing.Rectangle ([int]$wx), ([int]$wy), ([int]$ww), ([int]$wh)), 0, 0, [int]($bg.Width * .4), [int]($bg.Width * .4 * $wh / $ww), [System.Drawing.GraphicsUnit]::Pixel, $ia)
    $bg.Dispose()
    $pg.DrawImage($bmp, [single]$ox, [single]$oy, [single]($CARD_W * $sc), [single]($CARD_H * $sc))
    $text = {
        param([string]$txt, [double]$x, [double]$y, [double]$size, $col)
        $f = New-Object System.Drawing.Font ("Arial Black", [single]($size * $sc), [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Pixel)
        $sz = $pg.MeasureString($txt, $f)
        $pg.DrawString($txt, $f, (New-Object System.Drawing.SolidBrush $col), [single](($x + 2) * $sc + $ox - $sz.Width / 2), [single]((202 - $y) * $sc + $oy - $sz.Height / 2))
    }
    & $text $title 75 184 11 (C $titleCol)
    & $text "ROAD TO" 75 84 5 (C @(200, 200, 200) 150)
    & $text $goal 75 69 10 (C @(255, 210, 90))
    $pg.FillRectangle((Brush @(0, 0, 0) 140), [single](14 * $sc + $ox), [single]((202 - 52) * $sc + $oy), [single](126 * $sc), [single](6 * $sc))
    $pg.FillRectangle((Brush $barCol), [single](14 * $sc + $ox), [single]((202 - 51) * $sc + $oy), [single](40 * $sc), [single](4 * $sc))
    & $text "3 / 8 chapters" 75 35.5 5 (C @(185, 185, 200))
    & $text "Unranked" 42 12 6 (C @(150, 150, 165))
    & $text "12 / 72" 125 12 6 (C @(255, 255, 255))
    $pg.Dispose()
    $pv.Save($file, [System.Drawing.Imaging.ImageFormat]::Png)
    "wrote $file"
}
