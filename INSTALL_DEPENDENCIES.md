# Install Dependencies - Collectibles ESP

## Critical: DirectX 9.0c Required

The CollectiblesESP_Kiero.asi requires **DirectX 9.0c** to be installed. If you don't have it, the DLL will fail to load silently.

### Symptoms of Missing DirectX:
- TestASI_Simple.asi works (shows MessageBox)
- CollectiblesESP_Kiero.asi loads but no MessageBox appears
- No log file created
- No error messages

### Solution: Install DirectX 9.0c

#### Method 1: Direct Download (Recommended)
1. Download DirectX End-User Runtime from Microsoft:
   https://www.microsoft.com/en-us/download/details.aspx?id=35

2. Run `dxwebsetup.exe` or `directx_Jun2010_redist.exe`

3. Follow the installation wizard

4. Restart your computer

5. Try the mod again

#### Method 2: Install via Windows Update
1. Open Windows Update
2. Check for optional updates
3. Install any DirectX updates available

### Required DLLs

The mod needs these DLLs (checked automatically):
- **d3dx9_43.dll** - DirectX 9 June 2010 (CRITICAL)
- **d3d9.dll** - DirectX 9 (usually pre-installed)
- dwmapi.dll - Desktop Window Manager (pre-installed)
- kernel32.dll, user32.dll, gdi32.dll - Windows system (pre-installed)

### How to Check if DirectX is Installed

**Method 1: Check System32**
```cmd
dir C:\Windows\System32\d3dx9_43.dll
```

If the file exists, DirectX 9.0c is installed.

**Method 2: Run dxdiag**
1. Press `Win + R`
2. Type `dxdiag`
3. Press Enter
4. Check "DirectX Version" on System tab
5. Should say "DirectX 12" or "DirectX 11" (but d3dx9_43.dll might still be missing)

### Manual DLL Copy (Not Recommended)

If you can't install DirectX, you can manually copy d3dx9_43.dll:

1. Download d3dx9_43.dll from a trusted source
   - **WARNING**: Only download from trusted sites!
   - dll-files.com (requires account)
   - Or extract from DirectX redistributable

2. Copy to one of these locations:
   - `C:\Windows\System32\` (for 64-bit Windows)
   - `C:\Windows\SysWOW64\` (for 32-bit DLLs on 64-bit Windows)
   - GTA San Andreas directory (same folder as gta_sa.exe)

3. Reboot

### Verify Installation

After installing DirectX:

1. Check if d3dx9_43.dll exists:
   ```cmd
   dir C:\Windows\System32\d3dx9_43.dll
   dir C:\Windows\SysWOW64\d3dx9_43.dll
   ```

2. Test CollectiblesESP_Kiero.asi again

3. You should now see the MessageBox "DLL Loaded!"

## Other Dependencies

### Visual C++ Redistributable (Usually Not Required)

The mod is statically linked, so Visual C++ Runtime is NOT required.

If you get errors about missing VCRUNTIME140.dll or similar:
1. Download Visual C++ Redistributable 2015-2022 (x86):
   https://aka.ms/vs/17/release/vc_redist.x86.exe

2. Install it

3. Restart

### ASI Loader (Required - Should Already Be Installed)

You need an ASI Loader. If TestASI_Simple works, this is already installed.

**Ultimate ASI Loader (Recommended):**
1. Download from: https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases
2. Download `Ultimate-ASI-Loader.zip`
3. Extract `d3d9.dll` or `vorbisFile.dll`
4. Copy to GTA San Andreas directory
5. Launch game

**Silent's ASI Loader:**
1. Download from: https://github.com/CookiePLMonster/SilentPatchSA
2. Includes ASI Loader

## Troubleshooting After Installing Dependencies

### Still No MessageBox After Installing DirectX

1. **Verify d3dx9_43.dll is installed:**
   ```cmd
   dir C:\Windows\SysWOW64\d3dx9_43.dll
   ```
   
2. **Copy d3dx9_43.dll to GTA SA directory:**
   ```cmd
   copy C:\Windows\SysWOW64\d3dx9_43.dll "C:\Program Files (x86)\GTA San Andreas\"
   ```

3. **Check ASI Loader log:**
   - Open `asiloader.log` in GTA SA directory
   - Look for errors loading CollectiblesESP_Kiero.asi
   - Common errors:
     - `Error 126`: Missing DLL dependency
     - `Error 193`: Wrong architecture (64-bit DLL in 32-bit game)

4. **Use Dependency Walker:**
   - Download: http://www.dependencywalker.com/
   - Open CollectiblesESP_Kiero.asi
   - Red DLLs = missing dependencies
   - Install missing DLLs

### Game Crashes After Installing

1. **Remove CollectiblesESP_Kiero.asi temporarily**

2. **Test with TestASI_Simple.asi only**

3. **If TestASI works but CollectiblesESP crashes:**
   - Might be a game version incompatibility
   - Try on GTA SA v1.0 (most compatible)
   - Check if other mods conflict

4. **If game crashes immediately:**
   - Conflict with another ASI
   - Remove other ASIs and test one by one

## Success Checklist

After installing all dependencies, you should see:

1. ✓ TestASI_Simple.asi shows MessageBox
2. ✓ TestASI_Simple.txt created in Documents
3. ✓ CollectiblesESP_Kiero.asi shows "DLL Loaded!" MessageBox
4. ✓ Second MessageBox shows log file location
5. ✓ Log file exists at shown location
6. ✓ Log file contains initialization messages
7. ✓ Game doesn't crash
8. ✓ Can toggle ESP with cheat codes

## Quick Test Script

Save this as `check_dependencies.bat` and run it:

```batch
@echo off
echo Checking DirectX Dependencies...
echo.

if exist "C:\Windows\SysWOW64\d3dx9_43.dll" (
    echo [OK] d3dx9_43.dll found in SysWOW64
) else if exist "C:\Windows\System32\d3dx9_43.dll" (
    echo [OK] d3dx9_43.dll found in System32
) else (
    echo [MISSING] d3dx9_43.dll NOT FOUND!
    echo.
    echo You need to install DirectX 9.0c
    echo Download from: https://www.microsoft.com/en-us/download/details.aspx?id=35
)

echo.
echo Checking ASI Loader...
if exist "d3d9.dll" (
    echo [OK] ASI Loader (d3d9.dll) found
) else if exist "vorbisFile.dll" (
    echo [OK] ASI Loader (vorbisFile.dll) found
) else (
    echo [MISSING] ASI Loader NOT FOUND!
    echo.
    echo You need to install Ultimate ASI Loader
    echo Download from: https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases
)

echo.
pause
```

## Need More Help?

If you've installed all dependencies and it still doesn't work:

1. Run the check_dependencies.bat script
2. Check asiloader.log
3. Try TestASI_Simple.asi
4. Report exact error messages
5. Mention your Windows version and GTA SA version
