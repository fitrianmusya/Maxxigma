@echo off
REM Build & Install script for Maxxigma (GTA San Andreas ASI Mod)
setlocal

set "GTA_SA_DIR=C:\Program Files (x86)\GTAind Naufal\GTA Clean Indonesia v1"
set "VS_DIR=%LOCALAPPDATA%\VirtualStore\Program Files (x86)\GTAind Naufal\GTA Clean Indonesia v1"
set "OUT_ASI=build\bin\Maxxigma.asi"

echo === Maxxigma Build Script ===
echo.

REM Set PATH to include MSYS2 MinGW32 binaries (32-bit x86 for GTA SA)
set "PATH=C:\msys64\mingw32\bin;C:\msys64\usr\bin;%PATH%"

where i686-w64-mingw32-g++.exe >nul 2>&1
if %errorlevel% neq 0 (
    echo Error: MinGW32 compiler not found in PATH.
    echo Please ensure MSYS2/MinGW32 is installed at C:\msys64.
    exit /b 1
)

REM Configure CMake if build directory does not exist
if not exist "build" (
    echo Build directory not found. Running CMake configure...
    cmake -S . -B build -G Ninja "-DCMAKE_TOOLCHAIN_FILE=mingw32-toolchain.cmake"
    if %errorlevel% neq 0 (
        echo CMake configuration failed!
        exit /b 1
    )
    echo.
)

REM Build project
echo Building Maxxigma...
cmake --build build 2>&1
if %errorlevel% neq 0 (
    echo.
    echo === Build Failed! ===
    echo Check the error messages above.
    exit /b 1
)

echo.
echo === Build Successful! ===
echo Output: %OUT_ASI%
if exist "%OUT_ASI%" (
    for %%F in ("%OUT_ASI%") do echo File size: %%~zF bytes
)

REM Clean up leftover legacy CollectiblesESP_Kiero files in VirtualStore
if exist "%VS_DIR%" (
    echo.
    echo Cleaning old VirtualStore files...
    del /f /q "%VS_DIR%\Maxxigma.asi" >nul 2>&1
    del /f /q "%VS_DIR%\CollectiblesESP_Kiero.asi" >nul 2>&1
    del /f /q "%VS_DIR%\CollectiblesESP_Kiero.log" >nul 2>&1
    del /f /q "%VS_DIR%\SimpleESP.log" >nul 2>&1
    del /f /q "%VS_DIR%\TestASI_Loaded.txt" >nul 2>&1
)

REM Copy Maxxigma.asi to GTA SA directory
echo.
if exist "%GTA_SA_DIR%" (
    echo Installing Maxxigma.asi to "%GTA_SA_DIR%"...
    copy /y "%OUT_ASI%" "%GTA_SA_DIR%\Maxxigma.asi" >nul
    if %errorlevel% equ 0 (
        echo Installed successfully!
    ) else (
        echo Warning: Failed to copy Maxxigma.asi.
        echo Close gta_sa.exe and run build.bat as Administrator.
    )
) else (
    echo Warning: GTA SA directory not found: "%GTA_SA_DIR%"
    echo Please update GTA_SA_DIR in build.bat if your game is in another folder.
)

echo.
echo Done!
endlocal