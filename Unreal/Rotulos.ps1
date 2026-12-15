# Original sign layouts rasterized from local Japanese fonts.
Add-Type -AssemblyName System.Drawing
$dir=New-Item -ItemType Directory -Path "$PSScriptRoot/Saved/Rotulos" -Force
function Write-ShotoSign($Name,$Title,$Sub,$Background,$Ink,$Accent,[switch]$Plate) {
    $w=1024
    $h=if($Plate){512}else{256}
    $bmp=[Drawing.Bitmap]::new($w,$h)
    $g=[Drawing.Graphics]::FromImage($bmp)
    $g.TextRenderingHint=[Drawing.Text.TextRenderingHint]::AntiAliasGridFit
    $g.Clear([Drawing.ColorTranslator]::FromHtml($Background))
    $format=[Drawing.StringFormat]::new()
    $format.Alignment=$format.LineAlignment=[Drawing.StringAlignment]::Center
    $a=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($Ink))
    $b=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($Accent))
    $pen=[Drawing.Pen]::new($a,7)
    $g.DrawRectangle($pen,12,12,$w-24,$h-24)
    if($Plate){
        $g.FillEllipse([Drawing.Brushes]::DimGray,145,69,26,26)
        $g.FillEllipse([Drawing.Brushes]::DimGray,853,69,26,26)
        $size=104
        $bottom=274
        $y1=99
        $y2=341
    }else{
        $g.FillRectangle($b,32,36,23,184)
        $size=[Math]::Min(112,[int](838/$Title.Length))
        $bottom=40
        $y1=111
        $y2=201
    }
    $f=[Drawing.Font]::new('Yu Gothic',$size,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
    $f2=[Drawing.Font]::new('Arial',$bottom,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
    $g.DrawString($Title,$f,$a,512, $y1,$format)
    $g.DrawString($Sub,$f2,$b,512, $y2,$format)
    $bmp.Save("$($dir.FullName)/$Name.png",[Drawing.Imaging.ImageFormat]::Png)
    foreach($item in @($f,$f2,$g,$bmp,$a,$b,$format,$pen)){ $item.Dispose() }
}
Write-ShotoSign Kitsune '品川  ３３' '19-96' '#f5f1dc' '#0d4539' '#0d4539' -Plate
Write-ShotoSign Taxi '練馬  ５５' '72-08' '#053c2c' '#fff6df' '#fff6df' -Plate
Write-ShotoSign Kei '足立  ４０' '31-05' '#ffd140' '#191a1d' '#191a1d' -Plate
Write-ShotoSign Saloon '品川  ５３' '86-24' '#eeeede' '#093724' '#093724' -Plate
Write-ShotoSign Diner 'すみれ食堂' 'SUMIRE    /    OPEN  UNTIL  02:00' '#821817' '#ffe2a0' '#ffc067'
Write-ShotoSign Shop '松影商店' 'MATSUKAGE    MART     24 H' '#f6e9cf' '#123739' '#d44623'
Write-ShotoSign Garage '青葉自動車' 'AOBA    MOTOR    SERVICE' '#103859' '#e7f3fe' '#50d9d4'
Write-ShotoSign Karaoke 'カラオケ' 'ECHO    /    MUSIC  BOX' '#470b37' '#ffadcc' '#9be5fa'
Write-ShotoSign Port '木場運輸' 'KIBA    LOGISTICS    09' '#242b38' '#ffcc65' '#f47e36'
Write-ShotoSign Ramen '中華そば' 'RAMEN    /    500  YEN' '#a52016' '#fff6d4' '#ffbf50'
Write-ShotoSign Parking '月極駐車場' 'P    /    MONTHLY    24 H' '#155965' '#eaf5e3' '#a5efb0'
Write-ShotoSign Route '松影    新宿方面' 'C1      MATSUKAGE      /      SHINJUKU' '#004c38' '#fffbea' '#d5f8dd'
Write-ShotoSign Gas 'ひかり石油' 'HIKARI    OIL     /     24 H' '#b42a12' '#fffaf4' '#ffda8e'
