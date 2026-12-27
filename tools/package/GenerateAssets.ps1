$ErrorActionPreference = "Stop"

Add-Type -AssemblyName System.Drawing

$assets = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot "..\..\src\SteamBox.App\Assets"))
New-Item -ItemType Directory -Force -Path $assets | Out-Null

function New-SteamBoxLogo {
    param(
        [Parameter(Mandatory = $true)][string]$Path,
        [Parameter(Mandatory = $true)][int]$Size
    )

    $bitmap = [System.Drawing.Bitmap]::new(
        $Size, $Size, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $background = [System.Drawing.SolidBrush]::new(
        [System.Drawing.Color]::FromArgb(12, 18, 30))
    $accent = [System.Drawing.SolidBrush]::new(
        [System.Drawing.Color]::FromArgb(48, 190, 112))
    $font = [System.Drawing.Font]::new(
        "Segoe UI", [single]($Size * 0.40),
        [System.Drawing.FontStyle]::Bold,
        [System.Drawing.GraphicsUnit]::Pixel)
    $format = [System.Drawing.StringFormat]::new()
    $format.Alignment = [System.Drawing.StringAlignment]::Center
    $format.LineAlignment = [System.Drawing.StringAlignment]::Center

    try {
        $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
        $graphics.Clear([System.Drawing.Color]::FromArgb(12, 18, 30))
        $margin = [single]($Size * 0.10)
        $graphics.FillEllipse($accent, $margin, $margin,
            [single]($Size - 2 * $margin), [single]($Size - 2 * $margin))
        $graphics.DrawString("SB", $font,
            [System.Drawing.Brushes]::White,
            [System.Drawing.RectangleF]::new(0, 0, $Size, $Size), $format)
        $bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    }
    finally {
        $format.Dispose()
        $font.Dispose()
        $accent.Dispose()
        $background.Dispose()
        $graphics.Dispose()
        $bitmap.Dispose()
    }
}

New-SteamBoxLogo -Path (Join-Path $assets "StoreLogo.png") -Size 50
New-SteamBoxLogo -Path (Join-Path $assets "Square150x150Logo.png") -Size 150
New-SteamBoxLogo -Path (Join-Path $assets "Square44x44Logo.png") -Size 44
Write-Host "Generated SteamBox package logos in $assets"
