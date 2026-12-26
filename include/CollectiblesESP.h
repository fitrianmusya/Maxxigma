#pragma once
#include "plugin_sa.h"
#include "game_sa/CVector.h"
#include <vector>
#include <string>

// Struktur for data collectible
struct Collectible {
    CVector position;
    std::string name;
    int type; // 0=Horseshoe, 1=SprayTag, 2=Oyster, 3=Snapshot
    bool collected;
    float distance;
    
    Collectible(float x, float y, float z, std::string n, int t) 
        : position(x, y, z), name(n), type(t), collected(false), distance(0.0f) {}
};

class CollectiblesESP {
public:
    // Singleton
    static CollectiblesESP& Instance() {
        static CollectiblesESP instance;
        return instance;
    }

    void Initialize();
    void Update();
    void Render();
    void RenderImGuiMenu();
    
    // Settings
    struct Settings {
        bool enabled = true;
        bool showHorseshoes = true;
        bool showSprayTags = true;
        bool showOysters = true;
        bool showSnapshots = true;
        bool showDistance = true;
        bool showOnlyUncollected = true;
        float maxDistance = 150.0f;
        float espLineThickness = 2.0f;
        float textSize = 1.0f;
        
        // Colors (RGB 0-255)
        float horseshoeColor[4] = {1.0f, 0.84f, 0.0f, 1.0f}; // Gold
        float sprayTagColor[4] = {1.0f, 0.0f, 0.0f, 1.0f};    // Red
        float oysterColor[4] = {0.0f, 1.0f, 1.0f, 1.0f};      // Cyan
        float snapshotColor[4] = {0.0f, 1.0f, 0.0f, 1.0f};    // Green
        
        bool showMenu = true;
    } settings;

    // Stats
    struct Stats {
        int totalHorseshoes = 50;
        int collectedHorseshoes = 0;
        int totalSprayTags = 100;
        int collectedSprayTags = 0;
        int totalOysters = 50;
        int collectedOysters = 0;
        int totalSnapshots = 50;
        int collectedSnapshots = 0;
    } stats;

private:
    CollectiblesESP() = default;
    ~CollectiblesESP() = default;
    CollectiblesESP(const CollectiblesESP&) = delete;
    CollectiblesESP& operator=(const CollectiblesESP&) = delete;

    std::vector<Collectible> horseshoes;
    std::vector<Collectible> sprayTags;
    std::vector<Collectible> oysters;
    std::vector<Collectible> snapshots;

    void InitializeHorseshoes();
    void InitializeSprayTags();
    void InitializeOysters();
    void InitializeSnapshots();
    
    void UpdateCollectibleStatus();
    void RenderCollectibleESP(std::vector<Collectible>& collectibles, float* color, bool enabled);
    bool WorldToScreen(CVector worldPos, float& screenX, float& screenY);
    void DrawLine3D(CVector from, CVector to, float* color);
    void DrawText(float x, float y, const char* text, float* color);
};
