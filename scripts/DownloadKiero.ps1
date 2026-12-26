# Download Kiero library
Write-Host "Downloading Kiero library..." -ForegroundColor Cyan

$kiero_url = "https://raw.githubusercontent.com/Rebzzel/kiero/master/kiero.h"
$kiero_cpp_url = "https://raw.githubusercontent.com/Rebzzel/kiero/master/kiero.cpp"

try {
    # Download kiero.h
    Write-Host "Downloading kiero.h..." -ForegroundColor Gray
    Invoke-WebRequest -Uri $kiero_url -OutFile "kiero.h"
    Write-Host "[OK] kiero.h downloaded" -ForegroundColor Green
    
    # Download kiero.cpp
    Write-Host "Downloading kiero.cpp..." -ForegroundColor Gray
    Invoke-WebRequest -Uri $kiero_cpp_url -OutFile "kiero.cpp"
    Write-Host "[OK] kiero.cpp downloaded" -ForegroundColor Green
    
    Write-Host ""
    Write-Host "[SUCCESS] Kiero library ready!" -ForegroundColor Green
    Write-Host "Files:" -ForegroundColor Cyan
    Get-Item "kiero.h", "kiero.cpp" | Select-Object Name, Length
    
} catch {
    Write-Host "[ERROR] Download failed: $_" -ForegroundColor Red
    Write-Host ""
    Write-Host "Manual download:" -ForegroundColor Yellow
    Write-Host "1. Go to: https://github.com/Rebzzel/kiero" -ForegroundColor Gray
    Write-Host "2. Download kiero.h and kiero.cpp" -ForegroundColor Gray
    Write-Host "3. Save to project folder" -ForegroundColor Gray
}
