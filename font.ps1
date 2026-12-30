Add-Type -AssemblyName System.Drawing
$bmp=[System.Drawing.Bitmap]::new(14,24)
$g=[System.Drawing.Graphics]::FromImage($bmp)
$font=[System.Drawing.Font]::new("Consolas",18,[System.Drawing.FontStyle]::Bold,[System.Drawing.GraphicsUnit]::Pixel)
$bytes=[System.Collections.Generic.List[byte]]::new()
foreach($i in 32..126){
 $g.Clear([System.Drawing.Color]::Black)
 $g.DrawString([string][char]$i,$font,[System.Drawing.Brushes]::White,-2,0)
 foreach($y in 0..23){foreach($x in 0..13){$bytes.Add([byte]($bmp.GetPixel($x,$y).R -gt 85))}}
}
[IO.File]::WriteAllBytes((Join-Path $pwd 'font.bin'),$bytes.ToArray())
$g.Dispose()
$bmp.Dispose()
$font.Dispose()
