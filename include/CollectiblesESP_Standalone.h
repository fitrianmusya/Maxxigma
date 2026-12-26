#pragma once
#include <vector>
#include <string>
#include <windows.h>

// Simple CVector for standalone
struct CVector {
    float x, y, z;
    CVector() : x(0), y(0), z(0) {}
    CVector(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
};

// Structure for collectible data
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
        
        // Colors (RGBA 0-1)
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

    // Accessor for data
    std::vector<Collectible>& GetHorseshoes() { return horseshoes; }
    std::vector<Collectible>& GetSprayTags() { return sprayTags; }
    std::vector<Collectible>& GetOysters() { return oysters; }
    std::vector<Collectible>& GetSnapshots() { return snapshots; }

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
    void DrawLine2D(float x1, float y1, float x2, float y2, float* color);
    void DrawText(float x, float y, const char* text, float* color);
    
    // Helper: Get player position (will diisi from game)
    CVector GetPlayerPosition();
    float CalculateDistance(const CVector& a, const CVector& b);
};
