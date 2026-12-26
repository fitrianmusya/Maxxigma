# Manual Installation Guide - Ultimate ASI Loader

Your GTA SA installation uses **modloader.asi** which does NOT load ASI plugins automatically. You need **Ultimate ASI Loader** to make CollectiblesESP_Kiero.asi work.

## Step-by-Step Installation

### 1. Download Ultimate ASI Loader

Go to: https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/tag/v10.1.4

Download one of these files (choose **Win32** version):
- **vorbisFile.zip** (RECOMMENDED - easiest for GTA SA)
- dinput8.zip (alternative)
- d3d9.zip (not recommended - will conflict with Kiero)

### 2. Extract and Install

#### Option A: Using vorbisFile.dll (RECOMMENDED)

1. Extract **vorbisFile.zip**
2. Go to your GTA SA folder: `C:\Program Files (x86)\GTAind Naufal\GTA Clean Indonesia v1\`
3. **IMPORTANT**: Rename the existing `vorbisFile.dll` to `vorbisFileHooked.dll`
4. Copy the NEW `vorbisFile.dll` (from the zip) to GTA SA folder

#### Option B: Using dinput8.dll (Alternative)

1. Extract **dinput8.zip**
2. Copy `dinput8.dll` to your GTA SA folder

### 3. Install Your Mod

Copy `CollectiblesESP_Kiero.asi` from:
```
build\bin\CollectiblesESP_Kiero.asi
```

To:
```
C:\Program Files (x86)\GTAind Naufal\GTA Clean Indonesia v1\
```

### 4. Launch GTA SA

When you start the game, you should see:
1. A **MessageBox** saying "DLL Loaded!"
2. Another **MessageBox** showing the log file location
3. Press **INSERT** key in-game to toggle the mod menu

### 5. Check if It Works

**Log file location:**
```
C:\Users\Fitrian Musya\Documents\CollectiblesESP_Kiero.log
```

**ASI Loader log:**
```
C:\Program Files (x86)\GTAind Naufal\GTA Clean Indonesia v1\asiloader.log
```

## Current Status

✅ **Already done:**
- vorbisFile.dll renamed to vorbisFileHooked.dll
- CollectiblesESP_Kiero.asi copied to GTA SA folder

❌ **Still needed:**
- Download and install Ultimate ASI Loader (vorbisFile.dll)

## Troubleshooting

### MessageBox doesn't appear
- Check `asiloader.log` for errors
- Error 126 = missing DLL dependency
- Make sure vorbisFile.dll (Ultimate ASI Loader) is installed

### No log file created
- If MessageBox appears but no log, check folder permissions
- Try running GTA SA as Administrator

### Game doesn't start
- Remove vorbisFile.dll and restore vorbisFileHooked.dll
- Try using dinput8.dll instead

## Quick Install Script

If you want to automate the copy step, run:
```powershell
Copy-Item "build\bin\CollectiblesESP_Kiero.asi" "C:\Program Files (x86)\GTAind Naufal\GTA Clean Indonesia v1\" -Force
```

## Need Help?

Check these files for more info:
- `BUILD_GUIDE.md` - How to compile the mod
- `TROUBLESHOOTING.md` - Common issues and solutions
- `INSTALL_DEPENDENCIES.md` - Required dependencies

---

**Note:** The backup file `vorbisFileHooked.dll` has already been created, so if anything goes wrong, just rename it back to `vorbisFile.dll` to restore the original.
