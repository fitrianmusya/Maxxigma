# Script untuk check ASI Loader installation
Write-Host "=== GTA SA ASI Loader Check ===" -ForegroundColor Cyan
Write-Host ""

# Tanya lokasi GTA SA
$defaultPath = "C:\Program Files (x86)\Rockstar Games\GTA San Andreas"
$gtaPath = Read-Host "Enter GTA SA folder path (default: $defaultPath)"

if ([string]::IsNullOrWhiteSpace($gtaPath)) {
    $gtaPath = $defaultPath
}

if (-not (Test-Path $gtaPath)) {
    Write-Host "ERROR: Folder tidak ditemukan: $gtaPath" -ForegroundColor Red
    Read-Host "Press Enter to exit"
    exit
}

Write-Host "Checking: $gtaPath" -ForegroundColor Yellow
Write-Host ""

# Check ASI Loader
Write-Host "1. Checking ASI Loader..." -ForegroundColor Cyan
$asiLoaders = @("dinput8.dll", "d3d9.dll", "vorbisFile.dll", "dsound.dll")
$foundLoader = $false

foreach ($loader in $asiLoaders) {
    $path = Join-Path $gtaPath $loader
    if (Test-Path $path) {
        Write-Host "   [OK] Found: $loader" -ForegroundColor Green
        $foundLoader = $true
    }
}

if (-not $foundLoader) {
    Write-Host "   [ERROR] No ASI Loader found!" -ForegroundColor Red
    Write-Host "   Download from: https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases" -ForegroundColor Yellow
    Write-Host ""
}

# Check gta_sa.exe
Write-Host "2. Checking GTA SA executable..." -ForegroundColor Cyan
$exePath = Join-Path $gtaPath "gta_sa.exe"
if (Test-Path $exePath) {
    $exeInfo = Get-Item $exePath
    Write-Host "   [OK] gta_sa.exe found" -ForegroundColor Green
    Write-Host "   Size: $($exeInfo.Length) bytes" -ForegroundColor Gray
} else {
    Write-Host "   [ERROR] gta_sa.exe not found!" -ForegroundColor Red
}

# Check existing ASI files
Write-Host ""
Write-Host "3. Checking existing ASI files..." -ForegroundColor Cyan
$asiFiles = Get-ChildItem -Path $gtaPath -Filter "*.asi" -ErrorAction SilentlyContinue

if ($asiFiles.Count -eq 0) {
    Write-Host "   [INFO] No ASI files found" -ForegroundColor Yellow
} else {
    Write-Host "   Found $($asiFiles.Count) ASI file(s):" -ForegroundColor Green
    foreach ($asi in $asiFiles) {
        Write-Host "   - $($asi.Name) ($($asi.Length) bytes)" -ForegroundColor Gray
    }
}

# Check our ESP ASI
Write-Host ""
Write-Host "4. Checking Collectibles ESP..." -ForegroundColor Cyan
$espPath = Join-Path $gtaPath "libCollectiblesESP.asi"
if (Test-Path $espPath) {
    Write-Host "   [OK] libCollectiblesESP.asi found!" -ForegroundColor Green
    $espInfo = Get-Item $espPath
    Write-Host "   Size: $($espInfo.Length) bytes" -ForegroundColor Gray
    Write-Host "   Modified: $($espInfo.LastWriteTime)" -ForegroundColor Gray
} else {
    Write-Host "   [WARNING] libCollectiblesESP.asi NOT found in GTA folder" -ForegroundColor Yellow
    Write-Host "   Need to copy from: build\bin\libCollectiblesESP.asi" -ForegroundColor Yellow
}

# Check asiloader.log
Write-Host ""
Write-Host "5. Checking ASI Loader log..." -ForegroundColor Cyan
$logPath = Join-Path $gtaPath "asiloader.log"
if (Test-Path $logPath) {
    Write-Host "   [OK] asiloader.log found" -ForegroundColor Green
    Write-Host ""
    Write-Host "   Last 20 lines of log:" -ForegroundColor Gray
    Get-Content $logPath -Tail 20 | ForEach-Object {
        Write-Host "   $_" -ForegroundColor DarkGray
    }
} else {
    Write-Host "   [INFO] No asiloader.log yet (will be created after game runs)" -ForegroundColor Yellow
}

Write-Host ""
Write-Host "=== Summary ===" -ForegroundColor Cyan
if ($foundLoader) {
    Write-Host "[OK] ASI Loader installed" -ForegroundColor Green
} else {
    Write-Host "[FAIL] Need to install ASI Loader" -ForegroundColor Red
}

if (Test-Path $espPath) {
    Write-Host "[OK] ESP ASI in place" -ForegroundColor Green
} else {
    Write-Host "[FAIL] Need to copy ESP ASI to GTA folder" -ForegroundColor Red
    Write-Host ""
    Write-Host "Copy command:" -ForegroundColor Yellow
    $source = "C:\Users\Fitrian Musya\Documents\Mod Menu GTA SA\build\bin\libCollectiblesESP.asi"
    Write-Host "Copy-Item '$source' '$gtaPath'" -ForegroundColor Cyan
}

Write-Host ""
Read-Host "Press Enter to exit"
