# Auto-install script untuk Collectibles ESP
Write-Host "=== Collectibles ESP Auto Installer ===" -ForegroundColor Cyan
Write-Host ""

# Possible GTA SA locations
$possiblePaths = @(
    "C:\Program Files (x86)\Rockstar Games\GTA San Andreas",
    "C:\Program Files\Rockstar Games\GTA San Andreas",
    "D:\Games\GTA San Andreas",
    "C:\Games\GTA San Andreas",
    "$env:ProgramFiles\Rockstar Games\GTA San Andreas",
    "${env:ProgramFiles(x86)}\Rockstar Games\GTA San Andreas"
)

# Find GTA SA
$gtaPath = $null
foreach ($path in $possiblePaths) {
    if (Test-Path $path) {
        $exePath = Join-Path $path "gta_sa.exe"
        if (Test-Path $exePath) {
            $gtaPath = $path
            break
        }
    }
}

if (-not $gtaPath) {
    Write-Host "[ERROR] GTA San Andreas not found!" -ForegroundColor Red
    Write-Host "Please manually specify the path." -ForegroundColor Yellow
    Write-Host ""
    Read-Host "Press Enter to exit"
    exit
}

Write-Host "[FOUND] GTA SA: $gtaPath" -ForegroundColor Green
Write-Host ""

# Check ASI Loader
Write-Host "Checking ASI Loader..." -ForegroundColor Cyan
$asiLoaders = @("dinput8.dll", "d3d9.dll", "vorbisFile.dll", "dsound.dll")
$foundLoader = $false

foreach ($loader in $asiLoaders) {
    $loaderPath = Join-Path $gtaPath $loader
    if (Test-Path $loaderPath) {
        Write-Host "  [OK] ASI Loader found: $loader" -ForegroundColor Green
        $foundLoader = $true
        break
    }
}

if (-not $foundLoader) {
    Write-Host "  [WARNING] No ASI Loader detected!" -ForegroundColor Yellow
    Write-Host "  Download from: https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases" -ForegroundColor Yellow
    Write-Host "  Extract dinput8.dll to: $gtaPath" -ForegroundColor Yellow
    Write-Host ""
}

# Copy ESP ASI
Write-Host "Installing Collectibles ESP..." -ForegroundColor Cyan
$source = "C:\Users\Fitrian Musya\Documents\Mod Menu GTA SA\build\bin\libCollectiblesESP.asi"
$dest = Join-Path $gtaPath "libCollectiblesESP.asi"

if (-not (Test-Path $source)) {
    Write-Host "  [ERROR] Source ASI not found: $source" -ForegroundColor Red
    Write-Host "  Build the project first!" -ForegroundColor Yellow
    Write-Host ""
    Read-Host "Press Enter to exit"
    exit
}

try {
    Copy-Item $source $dest -Force
    Write-Host "  [OK] Copied libCollectiblesESP.asi" -ForegroundColor Green
    
    $destInfo = Get-Item $dest
    Write-Host "  Size: $($destInfo.Length) bytes" -ForegroundColor Gray
    Write-Host "  Location: $dest" -ForegroundColor Gray
} catch {
    Write-Host "  [ERROR] Failed to copy: $_" -ForegroundColor Red
    Read-Host "Press Enter to exit"
    exit
}

Write-Host ""
Write-Host "=== Installation Complete ===" -ForegroundColor Green
Write-Host ""
Write-Host "Next steps:" -ForegroundColor Cyan
Write-Host "1. Launch GTA San Andreas" -ForegroundColor White
Write-Host "2. Wait for MessageBox 'Collectibles ESP v2.0 Loaded!'" -ForegroundColor White
Write-Host "3. Click OK and load a save" -ForegroundColor White
Write-Host "4. Type cheat code: DRAW" -ForegroundColor Yellow
Write-Host ""
Write-Host "Cheat Codes:" -ForegroundColor Cyan
Write-Host "  DRAW = Toggle ESP" -ForegroundColor White
Write-Host "  ESPHORSE = Horseshoes only" -ForegroundColor White
Write-Host "  ESPTAGS = Spray tags only" -ForegroundColor White
Write-Host "  ESPALL = Enable all" -ForegroundColor White
Write-Host ""

if (-not $foundLoader) {
    Write-Host "WARNING: Install ASI Loader first!" -ForegroundColor Red
    Write-Host "Without ASI Loader, the mod will NOT work." -ForegroundColor Yellow
}

Write-Host ""
Read-Host "Press Enter to exit"
