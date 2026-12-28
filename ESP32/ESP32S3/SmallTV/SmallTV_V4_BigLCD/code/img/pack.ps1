# PowerShell 7 on Windows. Run from code/ after changing the PNGs or sprite.
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$dir=$PSScriptRoot
$imgs=foreach($i in 0..9){
    [Drawing.Bitmap]::new(("$dir/astronaut/{0:d2}.jpg" -f $i))
}
if($imgs.Count -ne 10){throw "Expected ten frames"}
$buf=[IO.MemoryStream]::new()
function Write-Image565([Drawing.Bitmap]$image) {
    for($y=0;$y -lt $image.Height;$y++){
        for($x=0;$x -lt $image.Width;$x++){
            $c=$image.GetPixel($x,$y)
            $buf.WriteByte(($c.R -band 248) -bor ($c.G -shr 5))
            $buf.WriteByte((([int]$c.G -band 28) -shl 3) -bor ($c.B -shr 3))
        }
    }
}
foreach($name in 'pond_bg','tide_bg','bird_bg','orbit'){
    $bg=[Drawing.Bitmap]::new("$dir/$name.png")
    if($bg.Width -ne 320 -or $bg.Height -ne 240){throw "Wrong size: $name"}
    Write-Image565 $bg
    if($name -ne 'orbit'){$bg.Dispose()}
}
# Blend the scanned line art with the matching sky patch. The full patch
# is pushed on each frame, so the previous pose is erased in the same write.
foreach($sprite in $imgs){
    if($sprite.Width -ne 70 -or $sprite.Height -ne 70){throw 'Wrong frame dimensions'}
    for($y=0;$y -lt 70;$y++){
        for($x=0;$x -lt 70;$x++){
            $sky=$bg.GetPixel((218+$x),(91+$y))
            $shade=[Math]::Min(1.0,([int]$sprite.GetPixel($x,$y).G / 239.0))
            $sprite.SetPixel($x,$y,[Drawing.Color]::FromArgb(
                [int](13+($sky.R-13)*$shade),
                [int](38+($sky.G-38)*$shade),
                [int](68+($sky.B-68)*$shade)))
        }
    }
    Write-Image565 $sprite
    $sprite.Dispose()
}
$bg.Dispose()
if($buf.Length -ne 712400){throw "Unexpected byte count $($buf.Length)"}
[IO.File]::WriteAllBytes("$dir/../src/Clock/assets/faces.bin",$buf.ToArray())
$buf.Dispose()