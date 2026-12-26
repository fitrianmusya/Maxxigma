# Build Simple ESP (no ImGui)
Write-Host "Building Simple ESP..." -ForegroundColor Cyan

$env:PATH = "C:\msys64\mingw32\bin;$env:PATH"

# Compile
& "C:\msys64\mingw32\bin\g++.exe" `
    -shared `
    -o SimpleESP.asi `
    SimpleESP.cpp `
    -static-libgcc -static-libstdc++ `
    "-Wl,--subsystem,windows" `
    -O2

if ($LASTEXITCODE -eq 0) {
    Write-Host "[SUCCESS] SimpleESP.asi created!" -ForegroundColor Green
    
    $file = Get-Item "SimpleESP.asi"
    $bytes = [System.IO.File]::ReadAllBytes($file.FullName)
    $pe = $bytes[60] + $bytes[61]*256
    $machine = $bytes[$pe+4] + $bytes[$pe+5]*256
    
    Write-Host "Size: $($file.Length) bytes" -ForegroundColor Gray
    if($machine -eq 0x014c) {
        Write-Host "Architecture: 32-bit ✅" -ForegroundColor Green
    }
    
    Write-Host ""
    Write-Host "INSTALL:" -ForegroundColor Yellow
    Write-Host 'Remove TestASI.asi first, then:' -ForegroundColor Gray
    Write-Host 'Copy-Item SimpleESP.asi "C:\Program Files (x86)\GTAind Naufal\GTA Clean Indonesia v1\SimpleESP.asi" -Force' -ForegroundColor Cyan
} else {
    Write-Host "[FAILED] Compilation error" -ForegroundColor Red
}
