@echo off
REM Build script for Collectibles ESP (Windows)
REM Automatically sets up environment and builds the project

setlocal

echo === Collectibles ESP Build Script ===
echo.

REM Set PATH to include MinGW32 binaries
set "PATH=C:\msys64\mingw32\bin;C:\msys64\usr\bin;%PATH%"

REM Check if MinGW32 compiler exists
where i686-w64-mingw32-g++.exe >nul 2>&1
if %errorlevel% neq 0 (
    echo Error: MinGW32 compiler not found in PATH
    echo Please ensure MSYS2/MinGW32 is installed at C:\msys64
    exit /b 1
)

REM Check if build directory exists
if not exist "build" (
    echo Build directory not found. Running CMake configure...
    cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=mingw32-toolchain.cmake
    
    if %errorlevel% neq 0 (
        echo CMake configuration failed!
        exit /b 1
    )
    echo.
)

REM Build the project
echo Building project...
cmake --build build 2>&1

if %errorlevel% equ 0 (
    echo.
    echo === Build Successful! ===
    echo Output: build\bin\CollectiblesESP_Kiero.asi
    
    if exist "build\bin\CollectiblesESP_Kiero.asi" (
        for %%F in ("build\bin\CollectiblesESP_Kiero.asi") do echo File size: %%~zF bytes
    )
) else (
    echo.
    echo === Build Failed! ===
    echo Check the error messages above
    exit /b 1
)

endlocal
