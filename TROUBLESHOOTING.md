# Troubleshooting Guide - Collectibles ESP

## Problem: No Log File Created

If you don't see any log files, follow these steps:

### Step 1: Verify ASI Loader is Installed

1. Check if `d3d9.dll` or `vorbisFile.dll` exists in GTA SA directory
2. These are ASI Loaders (Ultimate ASI Loader or Silent's ASI Loader)
3. Download from: https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases

### Step 2: Test with Simple ASI

We've included a minimal test ASI to verify your setup:

1. Build the project (creates `TestASI_Simple.asi`)
2. Copy `build/bin/TestASI_Simple.asi` to GTA SA directory
3. Launch GTA SA
4. If ASI Loader works, you'll see a MessageBox immediately
5. It will also create `TestASI_Simple.txt` in your Documents folder

**If you DON'T see the MessageBox:**
- ASI Loader is not installed or not working
- Install Ultimate ASI Loader
- Make sure you're using the correct version for your game

**If you DO see the MessageBox:**
- ASI Loader works!
- The problem is with CollectiblesESP_Kiero.asi
- Continue to Step 3

### Step 3: Check MessageBox Notifications

The main ESP now shows MessageBox notifications:

1. **First MessageBox** - "DLL Loaded!" 
   - If you see this, the DLL is loading
   
2. **Second MessageBox** - Shows log file location
   - This tells you exactly where the log file is
   - Example: `C:\Users\YourName\Documents\CollectiblesESP_Kiero.log`

3. **If you see BOTH MessageBoxes but no log file:**
   - Check the exact path shown in the MessageBox
   - Look in that directory
   - Check folder permissions

### Step 4: Check Common Issues

#### Issue: Game Crashes Immediately
**Cause:** Missing dependencies (DirectX, Visual C++ Runtime)

**Solution:**
- Install DirectX 9.0c: https://www.microsoft.com/en-us/download/details.aspx?id=8109
- Install Visual C++ Redistributables: https://aka.ms/vs/17/release/vc_redist.x86.exe

#### Issue: MessageBox Shows "Logging Failed"
**Cause:** Permission issues or invalid path

**Solution:**
1. Check MessageBox error message for attempted path
2. Try running GTA SA as Administrator
3. Check Documents folder permissions
4. The mod will still work, just without logs

#### Issue: No MessageBox at All
**Cause:** DLL not loading or crash before DllMain

**Solution:**
1. Verify ASI file is in GTA SA directory (not subdirectory)
2. File must be named `CollectiblesESP_Kiero.asi`
3. Check ASI Loader log (usually `asiloader.log`)
4. Try the TestASI_Simple.asi first

### Step 5: Check ASI Loader Log

Most ASI Loaders create their own log:

1. Look for `asiloader.log` in GTA SA directory
2. Open it and check for errors
3. Look for lines mentioning `CollectiblesESP_Kiero.asi`

**Good log entry:**
```
Loading plugin: CollectiblesESP_Kiero.asi
Plugin loaded successfully
```

**Bad log entry:**
```
Failed to load: CollectiblesESP_Kiero.asi
Error: 126 (The specified module could not be found)
```

If error 126: Missing dependency DLL (d3dx9_43.dll, VCRUNTIME140.dll, etc.)

### Step 6: Verify Build Output

Check that the ASI file was built correctly:

1. Navigate to `build/bin/`
2. Check file size of `CollectiblesESP_Kiero.asi`
3. Should be around 500KB - 2MB
4. If it's very small (< 100KB), build may have failed

### Step 7: Manual Debug with Dependency Walker

Advanced troubleshooting:

1. Download Dependency Walker: http://www.dependencywalker.com/
2. Open `CollectiblesESP_Kiero.asi` in Dependency Walker
3. Check for missing DLLs (shown in red)
4. Install any missing dependencies

## Expected File Locations

### Log Files
Primary location: `C:\Users\<YourName>\Documents\CollectiblesESP_Kiero.log`

Fallback locations (checked in order):
1. Documents folder
2. GTA SA directory
3. Windows Temp folder (`%TEMP%`)

### Test Files
- `TestASI_Simple.txt` in Documents folder (if TestASI_Simple.asi is used)

## Debugging Steps Summary

1. Install ASI Loader (Ultimate ASI Loader recommended)
2. Test with TestASI_Simple.asi first
3. If test works, copy CollectiblesESP_Kiero.asi
4. Watch for MessageBox notifications
5. Check log file at location shown in MessageBox
6. If no MessageBox, check asiloader.log
7. If game crashes, install DirectX and VC++ Runtime

## Common Error Messages

### "Failed to create log file"
- Check folder permissions
- Try running as Administrator
- Check if disk is full

### "Failed to initialize Kiero"
- DirectX 9 not available
- Game not using D3D9
- Another mod already hooked D3D9

### "Keyboard hook failed"
- Another program blocking hooks
- Anti-cheat software interfering
- Try disabling other overlays

## Getting Help

If nothing works:

1. Run TestASI_Simple.asi and report results
2. Check all MessageBox messages
3. Provide asiloader.log contents
4. Provide game version (1.0, Steam, etc.)
5. List other mods installed

## Clean Install Steps

If all else fails, try clean install:

1. Remove all ASI files from GTA SA directory
2. Remove ASI Loader (d3d9.dll)
3. Install Ultimate ASI Loader fresh
4. Copy ONLY TestASI_Simple.asi
5. Test
6. If works, add CollectiblesESP_Kiero.asi

## Success Indicators

You'll know everything works when:

1. You see "DLL Loaded!" MessageBox on game start
2. You see log file location MessageBox
3. Log file exists at the shown location
4. Log file contains initialization messages
5. You can toggle ESP with cheat codes
6. No crashes or freezes

## Still Not Working?

Create an issue on GitHub with:
- Windows version
- GTA SA version
- ASI Loader version
- Contents of asiloader.log
- Any MessageBox text you saw
- TestASI_Simple.asi test results
