# Build minimal test ASI
Write-Host "Building minimal test ASI..." -ForegroundColor Cyan

$env:PATH = "C:\msys64\mingw32\bin;$env:PATH"

# Compile
& "C:\msys64\mingw32\bin\g++.exe" -shared -o TestASI.asi TestASI.cpp -static-libgcc -static-libstdc++ "-Wl,--subsystem,windows"

if ($LASTEXITCODE -eq 0) {
    Write-Host "[SUCCESS] TestASI.asi created!" -ForegroundColor Green
    
    # Check architecture
    $file = Get-Item "TestASI.asi"
    $bytes = [System.IO.File]::ReadAllBytes($file.FullName)
    $pe = $bytes[60] + $bytes[61]*256
    $machine = $bytes[$pe+4] + $bytes[$pe+5]*256
    
    Write-Host "Size: $($file.Length) bytes" -ForegroundColor Gray
    if($machine -eq 0x014c) {
        Write-Host "Architecture: 32-bit ✅" -ForegroundColor Green
    } else {
        Write-Host "Architecture: NOT 32-bit ❌" -ForegroundColor Red
    }
    
    Write-Host ""
    Write-Host "Copy to GTA folder:" -ForegroundColor Yellow
    Write-Host 'Copy-Item TestASI.asi "C:\Program Files (x86)\GTAind Naufal\GTA Clean Indonesia v1\TestASI.asi" -Force' -ForegroundColor Cyan
} else {
    Write-Host "[FAILED] Compilation error" -ForegroundColor Red
}
