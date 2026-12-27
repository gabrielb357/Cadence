# Rebuild the two embedded Nexus toolbar glyphs with PowerShell on Windows.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
function New-CrystalGlyph([bool]$hover){
    $bmp=[Drawing.Bitmap]::new(64,64)
    $g=[Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode='AntiAlias'
    function Add-Facet($color,$coords){
        $brush=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml("#$color"))
        [Drawing.PointF[]]$points=for($i=0;$i -lt $coords.Length;$i+=2){[Drawing.PointF]::new($coords[$i],$coords[$i+1])}
        $g.FillPolygon($brush,$points)
        $brush.Dispose()
    }
    $colors=if($hover){'ffffff','a0faff','46dcff','407bff','724bea','d4eaff'}else{'f3fbff','aee5ff','65b8eb','4278ad','4e5793','d4e6ff'}
    $rim=if($hover){'9bfaff'}else{'152239'}
    Add-Facet $rim @(32,1,53,24,49,41,32,63,15,41,11,24)
    Add-Facet $colors[3] @(32,4,51,25,47,40,32,60,17,40,13,25)
    Add-Facet $colors[1] @(32,4,13,25,25,22)
    Add-Facet $colors[0] @(32,4,25,22,38,22)
    Add-Facet $colors[2] @(32,4,38,22,51,25)
    Add-Facet $colors[5] @(13,25,25,22,17,40)
    Add-Facet $colors[2] @(25,22,38,22,32,60)
    Add-Facet $colors[4] @(38,22,51,25,47,40,32,60)
    Add-Facet $colors[1] @(38,22,51,25,47,40)
    Add-Facet $colors[0] @(13,25,25,20,51,25,25,24)
    Add-Facet $colors[0] @(25,22,29,24,32,60)
    $stream=[IO.MemoryStream]::new()
    $bmp.Save($stream,[Drawing.Imaging.ImageFormat]::Png)
    $bytes=$stream.ToArray()
    $stream.Dispose(); $g.Dispose(); $bmp.Dispose()
    $name=if($hover){'highlight'}else{'normal'}
    "static unsigned char $name[] = {"
    for($i=0;$i -lt $bytes.Length;$i+=24){'    '+($bytes[$i..([Math]::Min($i+23,$bytes.Length-1))] -join ',')+','}
    '};'
}
@(New-CrystalGlyph $false;New-CrystalGlyph $true) | Set-Content "$PSScriptRoot\Icons.inc" -Encoding ascii
