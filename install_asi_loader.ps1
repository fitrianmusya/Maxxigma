# Ultimate ASI Loader Installation Script for GTA SA
# This script installs Ultimate ASI Loader v10.1.4 as vorbisFile.dll

$gtaPath = "C:\Program Files (x86)\GTAind Naufal\GTA Clean Indonesia v1"
$originalPath = "$gtaPath\vorbisFile.dll"
$tempZip = "$env:TEMP\Ultimate-ASI-Loader.zip"

Write-Host "=== Ultimate ASI Loader Installer ===" -ForegroundColor Cyan
Write-Host ""

# Step 1: Backup original vorbisFile.dll
Write-Host "[1/5] Backing up original vorbisFile.dll..." -ForegroundColor Yellow
if (Test-Path $originalPath) {
    $hookedPath = "$gtaPath\vorbisFileHooked.dll"
    if (-not (Test-Path $hookedPath)) {
        Rename-Item $originalPath "vorbisFileHooked.dll" -Force
        Write-Host "  OK: Original backed up as vorbisFileHooked.dll" -ForegroundColor Green
    } else {
        Write-Host "  OK: vorbisFileHooked.dll already exists" -ForegroundColor Green
    }
} else {
    Write-Host "  OK: No original vorbisFile.dll found" -ForegroundColor Gray
}

# Step 2: Download Ultimate ASI Loader
Write-Host "[2/5] Downloading Ultimate ASI Loader v10.1.4..." -ForegroundColor Yellow
$downloadUrl = "https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/v10.1.4/Ultimate-ASI-Loader.zip"
try {
    Invoke-WebRequest -Uri $downloadUrl -OutFile $tempZip -UseBasicParsing
    Write-Host "  OK: Download complete" -ForegroundColor Green
}
catch {
    Write-Host "  ERROR: Download failed - $_" -ForegroundColor Red
    Write-Host ""
    Write-Host "Please download manually from:" -ForegroundColor Yellow
    Write-Host "https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases" -ForegroundColor White
    exit 1
}

# Step 3: Extract vorbisFile.dll
Write-Host "[3/5] Extracting vorbisFile.dll..." -ForegroundColor Yellow
try {
    $extractPath = "$env:TEMP\ASILoader"
    if (Test-Path $extractPath) {
        Remove-Item $extractPath -Recurse -Force
    }
    Expand-Archive -Path $tempZip -DestinationPath $extractPath -Force
    # The zip contains Win32 and x64 folders, we need Win32
    Copy-Item "$extractPath\Win32\vorbisFile.dll" $gtaPath -Force
    Write-Host "  OK: vorbisFile.dll installed (Win32)" -ForegroundColor Green
}
catch {
    Write-Host "  ERROR: Extraction failed - $_" -ForegroundColor Red
    exit 1
}

# Step 4: Copy ASI files
Write-Host "[4/5] Copying CollectiblesESP_Kiero.asi..." -ForegroundColor Yellow
$asiSource = "build\bin\CollectiblesESP_Kiero.asi"
if (Test-Path $asiSource) {
    Copy-Item $asiSource $gtaPath -Force
    Write-Host "  OK: CollectiblesESP_Kiero.asi copied" -ForegroundColor Green
} else {
    Write-Host "  WARNING: ASI file not found at $asiSource" -ForegroundColor Yellow
    Write-Host "  Please run build.bat first!" -ForegroundColor Yellow
}

# Step 5: Cleanup
Write-Host "[5/5] Cleaning up..." -ForegroundColor Yellow
if (Test-Path $tempZip) {
    Remove-Item $tempZip -Force
}
if (Test-Path "$env:TEMP\ASILoader") {
    Remove-Item "$env:TEMP\ASILoader" -Recurse -Force
}
Write-Host "  OK: Cleanup complete" -ForegroundColor Green

Write-Host ""
Write-Host "=== Installation Complete ===" -ForegroundColor Green
Write-Host ""
Write-Host "Files installed:" -ForegroundColor Cyan
Write-Host "  - vorbisFile.dll (Ultimate ASI Loader)" -ForegroundColor White
Write-Host "  - vorbisFileHooked.dll (Original backup)" -ForegroundColor White
Write-Host "  - CollectiblesESP_Kiero.asi (Your mod)" -ForegroundColor White
Write-Host ""
Write-Host "Next steps:" -ForegroundColor Cyan
Write-Host "1. Launch GTA San Andreas" -ForegroundColor White
Write-Host "2. You should see a MessageBox: 'DLL Loaded!'" -ForegroundColor White
Write-Host "3. Check log file at: C:\Users\$env:USERNAME\Documents\CollectiblesESP_Kiero.log" -ForegroundColor White
Write-Host "4. Press INSERT key in-game to toggle the mod menu" -ForegroundColor White
Write-Host ""
$logPath = "$gtaPath\asiloader.log"
Write-Host "If nothing happens, check log at: $logPath" -ForegroundColor Yellow
Write-Host ""
