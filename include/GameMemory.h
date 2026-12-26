#pragma once
#include "CollectiblesESP_Standalone.h"
#include <windows.h>
#include <cmath>

// GTA San Andreas Memory Addresses (v1.0 US)
namespace GTAMemory {
    // Player coordinates
    constexpr DWORD PLAYER_X = 0xB6F2E4;
    constexpr DWORD PLAYER_Y = 0xB6F2E8;
    constexpr DWORD PLAYER_Z = 0xB6F2EC;
    
    // Collectibles collected counts
    constexpr DWORD HORSESHOES_COLLECTED = 0xA4A708;
    constexpr DWORD SPRAYTAGS_COLLECTED = 0xA4A6F8;
    constexpr DWORD OYSTERS_COLLECTED = 0xA4A718;
    constexpr DWORD SNAPSHOTS_COLLECTED = 0xA4A728;
    
    // Collectibles flags (bitfields)
    constexpr DWORD HORSESHOES_FLAGS = 0xA4A6F0;
    constexpr DWORD SPRAYTAGS_FLAGS = 0xA4A6E0;
    constexpr DWORD OYSTERS_FLAGS = 0xA4A700;
    constexpr DWORD SNAPSHOTS_FLAGS = 0xA4A710;
    
    // Camera
    constexpr DWORD CAMERA_BASE = 0xB6F028;
    constexpr DWORD CAMERA_MATRIX = 0xB6FA2C;
    
    // Screen resolution
    constexpr DWORD SCREEN_WIDTH_ADDR = 0xC17044;
    constexpr DWORD SCREEN_HEIGHT_ADDR = 0xC17048;
}

class GameMemory {
public:
    // Safe memory read (without SEH for GCC)
    template<typename T>
    static T Read(DWORD address) {
        // Simple version tanpa exception handling for GCC/MinGW
        if (IsBadReadPtr((void*)address, sizeof(T))) {
            return T();
        }
        return *(T*)address;
    }
    
    // Get player position
    static CVector GetPlayerPosition() {
        return CVector(
            Read<float>(GTAMemory::PLAYER_X),
            Read<float>(GTAMemory::PLAYER_Y),
            Read<float>(GTAMemory::PLAYER_Z)
        );
    }
    
    // Get collected counts
    static int GetHorseshoesCollected() {
        return Read<int>(GTAMemory::HORSESHOES_COLLECTED);
    }
    
    static int GetSprayTagsCollected() {
        return Read<int>(GTAMemory::SPRAYTAGS_COLLECTED);
    }
    
    static int GetOystersCollected() {
        return Read<int>(GTAMemory::OYSTERS_COLLECTED);
    }
    
    static int GetSnapshotsCollected() {
        return Read<int>(GTAMemory::SNAPSHOTS_COLLECTED);
    }
    
    // Check if specific collectible is collected
    static bool IsCollectibleCollected(DWORD flagAddress, int index) {
        BYTE flags = Read<BYTE>(flagAddress + (index / 8));
        return (flags & (1 << (index % 8))) != 0;
    }
    
    // Get screen resolution
    static void GetScreenResolution(float& width, float& height) {
        width = (float)Read<int>(GTAMemory::SCREEN_WIDTH_ADDR);
        height = (float)Read<int>(GTAMemory::SCREEN_HEIGHT_ADDR);
        
        // Fallback if gagal baca
        if (width < 640.0f || width > 7680.0f) width = 1920.0f;
        if (height < 480.0f || height > 4320.0f) height = 1080.0f;
    }
    
    // Simple WorldToScreen using camera matrix
    static bool WorldToScreen(const CVector& worldPos, float& screenX, float& screenY) {
        // Get player position for relative calculation
        CVector playerPos = GetPlayerPosition();
        
        // Simple 2D projection for testing
        // TODO: Implement proper 3D to 2D projection with camera matrix
        
        float screenWidth, screenHeight;
        GetScreenResolution(screenWidth, screenHeight);
        
        // Calculate relative position
        float dx = worldPos.x - playerPos.x;
        float dy = worldPos.y - playerPos.y;
        
        // Simple distance-based positioning (placeholder)
        float distance = std::sqrt(dx * dx + dy * dy);
        
        if (distance < 1.0f) return false;
        
        // Map to screen space (very simplified)
        float angle = std::atan2(dy, dx);
        float radius = std::fmin(distance * 2.0f, 200.0f);
        
        screenX = (screenWidth / 2.0f) + std::cos(angle) * radius;
        screenY = (screenHeight / 2.0f) + std::sin(angle) * radius;
        
        // Check if on screen
        if (screenX < 0 || screenX > screenWidth) return false;
        if (screenY < 0 || screenY > screenHeight) return false;
        
        return true;
    }
};
