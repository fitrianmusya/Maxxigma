# AGENTS.MD - Project Knowledge Base

## Project Overview

This is a **Collectibles ESP Mod for GTA San Andreas** that displays Extra Sensory Perception (ESP) overlays for all collectible items in the game.

### Project Name
CollectiblesESP

### Target Platform
- GTA San Andreas (PC)
- Windows platform
- ASI plugin format

### Supported Collectible Types
1. **Horseshoes** (50 items) - Located in Las Venturas - Color: Gold
2. **Spray Tags** (100 items) - Located in Los Santos - Color: Red/Magenta
3. **Oysters** (50 items) - Underwater locations - Color: Cyan
4. **Snapshots** (50 items) - Located in San Fierro - Color: Green

## Technical Architecture

### Core Technologies
- **Language**: C++23
- **Build System**: CMake 3.15+
- **Graphics API**: DirectX 9 (D3D9)
- **UI Framework**: ImGui (Dear ImGui)
- **Hooking Library**: Kiero + SafetyHook
- **Plugin Format**: ASI (loaded by ASI Loader)

### Key Dependencies
- `external/imgui/` - ImGui library for in-game UI
- `external/plugin-sdk/` - GTA SA Plugin SDK (includes SafetyHook and Zydis)
- DirectX 9 SDK (d3d9.lib, d3dx9.lib)
- Windows APIs (dwmapi.lib, ntdll.lib)

### Project Structure

```
Mod Menu GTA SA/
├── include/
│   ├── CheatHandler.h           - Cheat code detection system
│   ├── CollectiblesData.h       - All collectible coordinates (250 items)
│   ├── CollectiblesESP.h        - Main ESP class (Plugin SDK version)
│   ├── CollectiblesESP_Standalone.h - Standalone ESP class
│   ├── ESPHelpers.h             - Helper functions for rendering
│   ├── GameMemory.h             - GTA SA memory address definitions
│   └── kiero.h                  - Kiero hooking library header
│
├── src/
│   ├── CheatHandler.cpp         - Cheat code implementation
│   ├── CollectiblesESP.cpp      - ESP implementation (Plugin SDK)
│   ├── CollectiblesESP_Kiero.cpp - Main implementation with D3D9 hook
│   ├── CollectiblesESP_Standalone.cpp - Standalone implementation
│   ├── DllMain.cpp              - DLL entry point
│   ├── ExampleIntegration.cpp   - Integration examples
│   ├── kiero.cpp                - Kiero implementation
│   ├── SimpleESP.cpp            - Simple ESP example
│   └── TestASI.cpp              - Minimal test ASI
│
├── external/
│   ├── imgui/                   - ImGui library
│   └── plugin-sdk/              - GTA SA Plugin SDK
│
├── build/                       - Build output directory
├── scripts/                     - Build and utility scripts
├── CMakeLists.txt              - CMake configuration
├── mingw32-toolchain.cmake     - MinGW toolchain configuration
├── README.md                   - Project documentation
└── AGENTS.MD                   - This file

```

## How The Mod Works

### 1. Initialization Flow
1. DLL is injected into GTA SA process by ASI Loader
2. `DllMain.cpp` entry point is called with `DLL_PROCESS_ATTACH`
3. Init thread is created to avoid blocking the main game thread
4. After 5 second delay (waiting for game to load):
   - Kiero initializes and hooks DirectX 9 `EndScene` function
   - Keyboard hook is installed for cheat code detection
   - WndProc is hooked for window message interception
   - ImGui is initialized for UI rendering
5. All collectible coordinates are loaded from `CollectiblesData.h`

### 2. Main Loop (Every Frame)
1. `EndScene` hook is called by the game
2. D3D9 resources (font, line renderer) are created if needed
3. ImGui frame begins
4. Player position is read from memory (`0xB6F2E4`, `0xB6F2E8`, `0xB6F2EC`)
5. Distance to each collectible is calculated
6. Collected status is checked via memory flags
7. ESP is rendered:
   - Lines from screen center to collectibles
   - Text labels with name and distance
   - Only uncollected items within range are shown
8. ImGui menu is rendered if enabled
9. ImGui frame ends and draw data is submitted

### 3. Cheat Code System
- Keyboard hook captures all key presses
- Last 20 characters are stored in a buffer
- Buffer is checked against known cheat codes:
  - `DRAW` - Toggle ESP on/off
  - `ESPHORSE` - Show only horseshoes
  - `ESPTAGS` - Show only spray tags
  - `ESPOYSTER` - Show only oysters
  - `ESPSNAP` - Show only snapshots
  - `ESPALL` - Enable all types
  - `ESPOFF` - Disable all
  - `ESPMENU` - Toggle ImGui menu
- Cheats are case-insensitive
- Buffer is cleared after successful detection

### 4. Memory Addresses (GTA SA v1.0)

#### Player Position
- X coordinate: `0xB6F2E4`
- Y coordinate: `0xB6F2E8`
- Z coordinate: `0xB6F2EC`

#### Collectible Counts
- Horseshoes: `0xA4A708`
- Spray Tags: `0xA4A6F8`
- Oysters: `0xA4A718`
- Snapshots: `0xA4A728`

#### Collectible Flags (Bitfields)
- Horseshoes: `0xA4A6F0`
- Spray Tags: `0xA4A6E0`
- Oysters: `0xA4A700`
- Snapshots: `0xA4A710`

#### Other Important Addresses
- Pickup Pool: `0x9788C0` (620 pickups max, 0x20 bytes each)
- WorldToScreen function: `0x70CE30` (CSprite::CalcScreenCoors)

### 5. Rendering Pipeline
1. **World to Screen Conversion**
   - Uses GTA SA's `CalcScreenCoors` function at `0x70CE30`
   - Converts 3D world coordinates to 2D screen space
   - Returns false if object is behind camera or off-screen

2. **Line Drawing**
   - Uses ID3DXLine interface from DirectX 9
   - Draws from screen center (640x480 or adjusted resolution)
   - Line thickness controlled by settings (default 2.0f)

3. **Text Rendering**
   - Uses ID3DXFont interface from DirectX 9
   - Font: Arial, 16pt, Bold, Antialiased
   - Shadow effect: Black text offset by 1 pixel
   - Main text drawn in collectible type color

4. **ImGui Overlay**
   - ImGui_Impl_Win32 for window messages
   - ImGui_Impl_DX9 for DirectX 9 rendering
   - Menu toggle with Insert key
   - Settings: ESP on/off, type filters, distance, colors

## Code Style and Conventions

### Code Comments
All comments must be in English. This is a strict requirement for project consistency.

#### Comment Style Guidelines
1. Use `//` for single-line comments
2. Use `/* */` for multi-line comments
3. Function descriptions should explain what, not how
4. Add comments for complex logic or non-obvious code
5. Document memory addresses with their purpose
6. Comment magic numbers with their meaning

#### Examples

**Bad:**
```cpp
// This function gets player position from memory
float GetPlayerX() {
    return *(float*)0xB6F2E4; // Player X address
}
```

**Good:**
```cpp
// Get player X coordinate from game memory
float GetPlayerX() {
    return *(float*)0xB6F2E4; // Player X position address (GTA SA v1.0)
}
```

### Naming Conventions
- **Classes**: PascalCase (e.g., `CollectiblesESP`, `CheatHandler`)
- **Functions**: PascalCase for public methods, camelCase for private
- **Variables**: camelCase (e.g., `playerPos`, `screenX`)
- **Constants**: UPPER_SNAKE_CASE (e.g., `PLAYER_X_ADDR`, `MAX_PICKUPS`)
- **Member variables**: Prefix with `m_` for class members (optional)
- **Global variables**: Prefix with `g_` (e.g., `g_pd3dDevice`)
- **Static variables**: Prefix with `s_` (optional)

### File Organization
1. Include guards in headers: `#pragma once`
2. Includes order: System headers, library headers, project headers
3. Forward declarations before definitions
4. Private members at bottom of class

### C++ Standards
- Use C++23 features where applicable
- Prefer `nullptr` over `NULL`
- Use `auto` for type inference when type is obvious
- Use range-based for loops when possible
- Use smart pointers when ownership is clear
- Avoid raw `new`/`delete`, prefer RAII

## Build Instructions

### Prerequisites
- CMake 3.15 or higher
- Ninja build system
- MinGW-w64 compiler (or MSVC)
- DirectX 9 SDK

### Build Commands

```bash
# Configure
cmake -S . -B build -G Ninja

# Build
cmake --build build

# Output location
# build/bin/CollectiblesESP_Kiero.asi
```

### Installation
1. Build the project
2. Copy `CollectiblesESP_Kiero.asi` from `build/bin/` to GTA San Andreas root directory
3. Ensure ASI Loader is installed (e.g., Ultimate ASI Loader)
4. Launch game

## Testing Procedures

### Manual Testing Checklist
1. Launch game and verify ASI loads (check for MessageBox or log file)
2. Enter a cheat code (e.g., `DRAW`) and verify ESP appears
3. Test each collectible type toggle (`ESPHORSE`, `ESPTAGS`, etc.)
4. Test menu toggle with Insert key
5. Verify ESP lines point to correct locations
6. Verify distance calculations are accurate
7. Test collected/uncollected filtering
8. Verify performance (FPS should not drop significantly)

### Debug Logging
- Log file: `CollectiblesESP_Kiero.log` in GTA SA directory
- Logs initialization steps, hook installation, and cheat activations
- Use `LogMessage()` function for debug output

### Common Issues
1. **ASI doesn't load**: Ensure ASI Loader is installed
2. **No ESP visible**: Check if cheat code was entered correctly
3. **Crashes on startup**: Check DirectX 9 compatibility
4. **Wrong coordinates**: Verify memory addresses for game version
5. **ImGui not showing**: Check if Insert key works, verify ImGui initialization

## Contributing Guidelines

### How to Contribute

#### 1. Code Contributions
- Fork the repository
- Create a feature branch
- Write clear, commented code in English
- Test thoroughly
- Submit pull request with detailed description

#### 2. Adding New Features
Common feature requests:
- Teleport to nearest collectible
- Auto-collect mode
- Route planning (optimal path)
- Mini-map overlay
- Save/load configurations
- Multiple GTA SA version support

#### 3. Bug Fixes
- Document the bug clearly
- Provide reproduction steps
- Include fix with explanation
- Test on clean GTA SA installation

#### 4. Documentation
- Keep README.md updated
- Update this AGENTS.MD with new information
- Document new memory addresses
- Add comments to complex code

### Code Review Standards
Before submitting:
1. All comments must be in English
2. Code must compile without warnings
3. No memory leaks (verify with debugging tools)
4. No game crashes
5. Performance impact should be minimal
6. Follow existing code style

## Advanced Topics

### Memory Scanning
For supporting multiple game versions:
1. Use pattern scanning instead of hardcoded addresses
2. Implement version detection
3. Store multiple address sets
4. Fall back gracefully if pattern not found

### Performance Optimization
Current optimizations:
- Distance check before rendering (max 500 units)
- Only update visible collectibles
- Frustum culling (behind camera check)
- Collected items are skipped

Potential improvements:
- Spatial partitioning (octree/quadtree)
- Level of detail (LOD) system
- Batch rendering
- Threaded calculations

### Hooking Methods

#### Method 1: Kiero (Current)
- Hooks DirectX 9 EndScene via VMT hooking
- Used in `CollectiblesESP_Kiero.cpp`
- Pros: Universal, works with many games
- Cons: May conflict with other hooks

#### Method 2: Plugin SDK
- Uses GTA SA Plugin SDK events
- Used in `CollectiblesESP.cpp`
- Pros: Native integration, stable
- Cons: GTA SA specific

#### Method 3: Manual VMT Hook
- Direct VTable manipulation
- Example in `DllMain.cpp`
- Pros: Full control
- Cons: Requires careful memory management

### SafetyHook Usage
SafetyHook is used for inline hooking:
```cpp
static safetyhook::InlineHook oEndSceneHook;
oEndSceneHook = safetyhook::create_inline(endSceneAddr, (void*)hkEndScene);
oEndScene = (EndScene)oEndSceneHook.original<void*>();
```

Benefits:
- Safe unhooking
- Trampoline generation
- Thread-safe
- Exception handling

## Future Roadmap

### Planned Features
1. **Configuration System**
   - Save/load settings to INI file
   - Per-collectible type settings
   - Hotkey customization

2. **Enhanced UI**
   - Custom themes
   - Resizable windows
   - Statistics overlay
   - Progress tracker

3. **Quality of Life**
   - Teleport commands
   - Waypoint system
   - Sound notifications
   - Achievement tracking

4. **Compatibility**
   - Support for GTA SA v1.01
   - Support for Steam version
   - Support for other locales

5. **Performance**
   - Multi-threaded calculations
   - GPU acceleration
   - Optimized rendering

## Troubleshooting

### Build Issues
- **CMake errors**: Ensure all paths are correct in CMakeLists.txt
- **Linker errors**: Verify DirectX SDK is installed
- **Missing headers**: Check external/ subdirectories exist

### Runtime Issues
- **Crash on load**: Check ASI Loader version compatibility
- **No hooks working**: Verify game version is v1.0
- **ImGui not rendering**: Check D3D9 device creation
- **Memory access violations**: Verify memory addresses

### Performance Issues
- **Low FPS**: Reduce max distance or disable some types
- **Stuttering**: Check if too many collectibles in range
- **High CPU usage**: Profile with performance tools

## References

### Documentation
- [ImGui Documentation](https://github.com/ocornut/imgui)
- [Kiero Documentation](https://github.com/Rebzzel/kiero)
- [GTA Modding Wiki](https://gtamods.com)
- [DirectX 9 SDK](https://docs.microsoft.com/en-us/windows/win32/directx)

### Memory Addresses
- [GTA SA Memory Addresses](https://gtamods.com/wiki/Memory_Addresses_(SA))
- [Collectible Locations](https://gtamods.com/wiki/Collectibles)

### Community
- GTAForums Modding Section
- GTA SA Modding Discord
- GitHub Issues for bug reports

## Version History

### Current Version: 2.0
- Kiero-based D3D9 hooking
- Full cheat code system
- ImGui menu integration
- All 250 collectible coordinates
- Multiple ESP modes

### Previous Versions
- 1.0: Basic ESP with Plugin SDK
- 0.5: Proof of concept

## License

Free for GTA SA modding community use.

## Final Notes for AI Agents

When working on this project:
1. Always read code before modifying
2. Test changes in-game before committing
3. Keep comments in English
4. Document new features in this file
5. Follow existing patterns and conventions
6. Consider backward compatibility
7. Optimize for performance
8. Write safe, crash-free code
9. Log important operations for debugging
10. Respect the community and existing work

This project serves the GTA San Andreas modding community. Maintain high quality standards and clear documentation for future contributors.
