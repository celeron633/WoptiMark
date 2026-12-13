# Compile the supplied texture into the executable, without a runtime file dependency.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$image = [Drawing.Bitmap]::new((Join-Path $PSScriptRoot '..\src\resources\LIGHTMAP.PNG'))
try {
    if ($image.Width -ne 128 -or $image.Height -ne 128) { throw 'Unexpected light map size' }
    $rows = for ($y=0; $y -lt 128; $y++) {
        $row = for ($x=0; $x -lt 128; $x++) { '0x{0:x8}u' -f $image.GetPixel($x,$y).ToArgb() }
        ($row -join ',') + ','
    }
    Set-Content -LiteralPath (Join-Path $PSScriptRoot '..\src\resources\lightmap.inc') -Value $rows -Encoding Ascii
} finally { $image.Dispose() }
