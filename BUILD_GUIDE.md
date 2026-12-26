# Build Guide - Collectibles ESP for GTA San Andreas

## Overview

This project provides multiple build methods to suit different workflows. All methods automatically handle PATH configuration for MinGW32, so you don't need to manually export PATH every time.

## Prerequisites

### Required Software
1. **MSYS2/MinGW32** - Must be installed at `C:\msys64`
   - Install from: https://www.msys2.org/
   - After installation, install MinGW32 toolchain:
     ```bash
     pacman -S mingw-w64-i686-toolchain
     pacman -S mingw-w64-i686-cmake
     pacman -S ninja
     ```

2. **CMake** - Version 3.15 or higher
   - Included in MSYS2, or download from: https://cmake.org/

3. **Ninja Build System**
   - Included in MSYS2, or download from: https://ninja-build.org/

### Optional Software
- **Make** - For using Makefile (included in MSYS2)
- **Git** - For version control

## Build Methods

### Method 1: Bash Script (Recommended for MSYS2/Git Bash)

The simplest method. Just run:

```bash
./build.sh
```

**Features:**
- Automatically sets PATH
- Checks for compiler availability
- Configures CMake if needed
- Builds the project
- Shows colored output
- Reports file size

**When to use:**
- You're using MSYS2 terminal
- You're using Git Bash
- You want a simple one-command build

### Method 2: Windows Batch Script (Recommended for CMD)

For Windows Command Prompt:

```cmd
build.bat
```

**Features:**
- Same as bash script
- Works in Windows CMD
- No MSYS2 terminal needed

**When to use:**
- You prefer Windows Command Prompt
- You're integrating with Windows tools
- You want native Windows script

### Method 3: Makefile (Recommended for experienced users)

Provides multiple build targets:

```bash
make              # Build the project
make configure    # Configure CMake only
make clean        # Remove build files
make rebuild      # Clean and rebuild
make install GTA_SA_DIR="/path/to/gta/sa"  # Install to game directory
make help         # Show all commands
```

**Features:**
- Multiple build targets
- Clean and rebuild options
- Install target for deployment
- Help documentation
- Incremental builds

**When to use:**
- You're familiar with Make
- You need multiple build operations
- You want incremental builds
- You need install functionality

### Method 4: CMake Script

Pure CMake solution:

```bash
cmake -P scripts/build.cmake
```

**Features:**
- Cross-platform
- No external dependencies (only CMake)
- Integrates with CMake ecosystem

**When to use:**
- You want CMake-only workflow
- Cross-platform compatibility is important
- You're integrating with other CMake projects

### Method 5: Manual Build

Full control over build process:

```bash
# Step 1: Set PATH (only needed once per terminal session)
export PATH="/c/msys64/mingw32/bin:/c/msys64/usr/bin:$PATH"

# Step 2: Configure (only needed once or when CMakeLists.txt changes)
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=mingw32-toolchain.cmake

# Step 3: Build
cmake --build build

# Step 4: Rebuild (optional, if you need to clean first)
cmake --build build --clean-first
```

**When to use:**
- You need fine-grained control
- You're debugging build issues
- You want to understand the process
- You're modifying build configuration

## Build Output

Regardless of the method used, the output will be:

```
build/bin/CollectiblesESP_Kiero.asi
```

This is the ASI plugin file that needs to be copied to your GTA San Andreas directory.

## Installation

### Manual Installation
1. Build the project using any method above
2. Copy `build/bin/CollectiblesESP_Kiero.asi` to your GTA SA directory
3. Ensure ASI Loader is installed (e.g., Ultimate ASI Loader)

### Automatic Installation (Using Makefile)
```bash
make install GTA_SA_DIR="/c/Program Files (x86)/GTA San Andreas"
```

This will:
1. Build the project if not already built
2. Copy the ASI file to specified GTA SA directory
3. Confirm installation

## Troubleshooting

### "Compiler not found" Error

**Problem:** MinGW32 compiler is not in PATH

**Solution:**
- Verify MSYS2 is installed at `C:\msys64`
- Install MinGW32 toolchain:
  ```bash
  pacman -S mingw-w64-i686-toolchain
  ```
- Check installation:
  ```bash
  which i686-w64-mingw32-g++
  ```

### "CMake not found" Error

**Problem:** CMake is not installed or not in PATH

**Solution:**
- Install CMake via MSYS2:
  ```bash
  pacman -S mingw-w64-i686-cmake
  ```
- Or download from cmake.org and add to PATH

### "Ninja not found" Error

**Problem:** Ninja build system is not installed

**Solution:**
- Install Ninja:
  ```bash
  pacman -S ninja
  ```
- Or use different generator:
  ```bash
  cmake -S . -B build -G "MinGW Makefiles"
  ```

### Build Fails with Linker Errors

**Problem:** Missing libraries or incompatible toolchain

**Solution:**
- Ensure you're using 32-bit toolchain (i686)
- Check that all dependencies are installed
- Try clean rebuild:
  ```bash
  make rebuild
  # or
  rm -rf build && ./build.sh
  ```

### Permission Denied on Scripts

**Problem:** Scripts are not executable

**Solution:**
```bash
chmod +x build.sh
chmod +x scripts/*.cmake
```

### CRLF vs LF Line Endings

**Problem:** Scripts fail due to line ending issues

**Solution:**
```bash
# Convert to Unix line endings
dos2unix build.sh
# or
sed -i 's/\r$//' build.sh
```

## Development Workflow

### Quick Iteration
For rapid development:
```bash
# First time setup
./build.sh

# Then for each change, just:
make        # Faster than full build.sh

# Or even faster (no checks):
cmake --build build
```

### Clean Builds
When switching branches or major changes:
```bash
make clean
make
# or
make rebuild
```

### Debugging Build Issues
```bash
# Verbose output
cmake --build build --verbose

# Clean configure
rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=mingw32-toolchain.cmake -DCMAKE_VERBOSE_MAKEFILE=ON

# Build with verbose
cmake --build build --verbose
```

## CI/CD Integration

### GitHub Actions Example
```yaml
name: Build

on: [push, pull_request]

jobs:
  build:
    runs-on: windows-latest
    steps:
    - uses: actions/checkout@v2
    
    - name: Setup MSYS2
      uses: msys2/setup-msys2@v2
      with:
        msystem: MINGW32
        install: mingw-w64-i686-toolchain mingw-w64-i686-cmake ninja
    
    - name: Build
      shell: msys2 {0}
      run: ./build.sh
    
    - name: Upload artifact
      uses: actions/upload-artifact@v2
      with:
        name: CollectiblesESP
        path: build/bin/CollectiblesESP_Kiero.asi
```

### Local Automation
```bash
# Watch for changes and rebuild
while inotifywait -e modify src/ include/; do
    make
done
```

## Performance Tips

1. **Use Ninja over Make**
   - Ninja is faster for incremental builds
   - Already configured in provided scripts

2. **Parallel Builds**
   ```bash
   cmake --build build --parallel 8
   # or with make:
   make -j8
   ```

3. **Ccache for Faster Rebuilds**
   ```bash
   pacman -S ccache
   export CC="ccache gcc"
   export CXX="ccache g++"
   ```

4. **Precompiled Headers**
   - Consider adding PCH for large projects
   - Edit CMakeLists.txt to enable

## Customization

### Changing Install Location
Edit `Makefile` and change:
```makefile
GTA_SA_DIR := /c/Program Files (x86)/GTA San Andreas
```

### Changing Build Type
```bash
# Debug build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug

# Release build (default)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release

# Release with debug info
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
```

### Adding Custom Build Flags
Edit `CMakeLists.txt` or `mingw32-toolchain.cmake`:
```cmake
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
```

## Summary

**For quick builds:** Use `./build.sh` or `build.bat`

**For regular development:** Use `make`

**For automation/CI:** Use `cmake -P scripts/build.cmake`

**For debugging:** Use manual build commands

All methods handle PATH automatically - you never need to export PATH manually again.

## Additional Resources

- [CMake Documentation](https://cmake.org/documentation/)
- [Ninja Build System](https://ninja-build.org/)
- [MSYS2 Documentation](https://www.msys2.org/)
- [MinGW-w64 Project](http://mingw-w64.org/)
