# Collectibles ESP for GTA San Andreas

ASI mod that displays ESP for all collectibles (horseshoes, spray tags, oysters, snapshots) in GTA San Andreas.

## Build

### Quick Build (Recommended)

**Option 1: Using build script (Bash/MSYS2)**
```bash
./build.sh
```

**Option 2: Using batch script (Windows CMD)**
```cmd
build.bat
```

**Option 3: Using Makefile**
```bash
make
```

**Option 4: Using CMake script**
```bash
cmake -P scripts/build.cmake
```

### Manual Build
If you prefer manual control:
```bash
# Set PATH first
export PATH="/c/msys64/mingw32/bin:/c/msys64/usr/bin:$PATH"

# Configure
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=mingw32-toolchain.cmake

# Build
cmake --build build
```

### Additional Make Targets
```bash
make configure  # Configure CMake only
make clean      # Clean build files
make rebuild    # Clean and rebuild
make install GTA_SA_DIR="/path/to/gta/sa"  # Install to GTA SA directory
make help       # Show all available commands
```

## Install
Copy `build/bin/CollectiblesESP_Kiero.asi` to GTA San Andreas folder (with ASI Loader installed).

## Usage
- Type `DRAW`, `ESPALL`, `ESPHORSE`, `ESPSPRAY`, `ESPOYSTER`, `ESPSNAP`, `ESPOFF` in-game.
- Press `Insert` to toggle ImGui menu.

## License
Free for GTA SA modding.
