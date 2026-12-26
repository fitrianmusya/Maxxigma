#include "CollectiblesESP_Standalone.h"
#include "CollectiblesData.h"
#include "GameMemory.h"
#include "imgui.h"
#include <cmath>
#include <algorithm>

// Screen dimensions (will be obtained from game)
float SCREEN_WIDTH = 1920.0f;
float SCREEN_HEIGHT = 1080.0f;

void CollectiblesESP::Initialize() {
    InitializeHorseshoes();
    InitializeSprayTags();
    InitializeOysters();
    InitializeSnapshots();
    
    // QUICK FIX: Force enable ESP for testing
    // Later can be toggled manually via config or hotkey
    settings.enabled = true;
    settings.showMenu = true;
    settings.showHorseshoes = true;
    settings.showSprayTags = false;  // Disable others first for testing
    settings.showOysters = false;
    settings.showSnapshots = false;
    settings.maxDistance = 300.0f;  // Large distance for easy testing
    settings.showDistance = true;
    settings.showOnlyUncollected = true;
}

void CollectiblesESP::InitializeHorseshoes() {
    horseshoes.clear();
    
    // Load from CollectiblesData.h
    for (int i = 0; i < 50; i++) {
        char name[32];
        sprintf(name, "Horseshoe #%d", i + 1);
        horseshoes.emplace_back(
            CollectiblesData::HORSESHOES[i][0],
            CollectiblesData::HORSESHOES[i][1],
            CollectiblesData::HORSESHOES[i][2],
            name,
            0
        );
    }
}

void CollectiblesESP::InitializeSprayTags() {
    sprayTags.clear();
    
    // Load from CollectiblesData.h
    for (int i = 0; i < 100; i++) {
        char name[32];
        sprintf(name, "Tag #%d", i + 1);
        sprayTags.emplace_back(
            CollectiblesData::SPRAY_TAGS[i][0],
            CollectiblesData::SPRAY_TAGS[i][1],
            CollectiblesData::SPRAY_TAGS[i][2],
            name,
            1
        );
    }
}

void CollectiblesESP::InitializeOysters() {
    oysters.clear();
    
    // Load from CollectiblesData.h
    for (int i = 0; i < 50; i++) {
        char name[32];
        sprintf(name, "Oyster #%d", i + 1);
        oysters.emplace_back(
            CollectiblesData::OYSTERS[i][0],
            CollectiblesData::OYSTERS[i][1],
            CollectiblesData::OYSTERS[i][2],
            name,
            2
        );
    }
}

void CollectiblesESP::InitializeSnapshots() {
    snapshots.clear();
    
    // Load from CollectiblesData.h
    for (int i = 0; i < 50; i++) {
        char name[32];
        sprintf(name, "Snapshot #%d", i + 1);
        snapshots.emplace_back(
            CollectiblesData::SNAPSHOTS[i][0],
            CollectiblesData::SNAPSHOTS[i][1],
            CollectiblesData::SNAPSHOTS[i][2],
            name,
            3
        );
    }
}

void CollectiblesESP::Update() {
    if (!settings.enabled) return;
    
    UpdateCollectibleStatus();
}

void CollectiblesESP::UpdateCollectibleStatus() {
    CVector playerPos = GetPlayerPosition();
    
    // Update screen resolution
    GameMemory::GetScreenResolution(SCREEN_WIDTH, SCREEN_HEIGHT);
    
    // Update collected counts from game memory
    stats.collectedHorseshoes = GameMemory::GetHorseshoesCollected();
    stats.collectedSprayTags = GameMemory::GetSprayTagsCollected();
    stats.collectedOysters = GameMemory::GetOystersCollected();
    stats.collectedSnapshots = GameMemory::GetSnapshotsCollected();
    
    // Update status and distance for each collectible
    auto updateList = [&](std::vector<Collectible>& list, DWORD flagAddress) {
        for (size_t i = 0; i < list.size(); i++) {
            auto& item = list[i];
            
            // Calculate distance to player
            item.distance = CalculateDistance(playerPos, item.position);
            
            // Check if already collected from game memory
            item.collected = GameMemory::IsCollectibleCollected(flagAddress, (int)i);
        }
    };
    
    updateList(horseshoes, GTAMemory::HORSESHOES_FLAGS);
    updateList(sprayTags, GTAMemory::SPRAYTAGS_FLAGS);
    updateList(oysters, GTAMemory::OYSTERS_FLAGS);
    updateList(snapshots, GTAMemory::SNAPSHOTS_FLAGS);
}

void CollectiblesESP::Render() {
    if (!settings.enabled) return;
    
    // Render ESP for each collectible type
    if (settings.showHorseshoes) {
        RenderCollectibleESP(horseshoes, settings.horseshoeColor, true);
    }
    if (settings.showSprayTags) {
        RenderCollectibleESP(sprayTags, settings.sprayTagColor, true);
    }
    if (settings.showOysters) {
        RenderCollectibleESP(oysters, settings.oysterColor, true);
    }
    if (settings.showSnapshots) {
        RenderCollectibleESP(snapshots, settings.snapshotColor, true);
    }
}

void CollectiblesESP::RenderCollectibleESP(std::vector<Collectible>& collectibles, float* color, bool enabled) {
    if (!enabled) return;
    
    CVector playerPos = GetPlayerPosition();
    float centerX = SCREEN_WIDTH / 2.0f;
    float bottomY = SCREEN_HEIGHT - 50.0f;
    
    for (auto& item : collectibles) {
        // Skip if already collected and setting only show uncollected
        if (item.collected && settings.showOnlyUncollected) {
            continue;
        }
        
        // Skip if too far
        if (item.distance > settings.maxDistance) {
            continue;
        }
        
        float screenX, screenY;
        if (WorldToScreen(item.position, screenX, screenY)) {
            // Draw line from bottom center screen to collectible
            DrawLine2D(centerX, bottomY, screenX, screenY, color);
            
            // Draw text info
            if (settings.showDistance) {
                char text[128];
                sprintf(text, "%s [%.1fm]", item.name.c_str(), item.distance);
                DrawText(screenX, screenY, text, color);
            } else {
                DrawText(screenX, screenY, item.name.c_str(), color);
            }
        }
    }
}

bool CollectiblesESP::WorldToScreen(CVector worldPos, float& screenX, float& screenY) {
    // Gunakan GameMemory for proper conversion
    return GameMemory::WorldToScreen(worldPos, screenX, screenY);
}

void CollectiblesESP::DrawLine2D(float x1, float y1, float x2, float y2, float* color) {
    // use ImGui draw list for render line
    ImGui::GetBackgroundDrawList()->AddLine(
        ImVec2(x1, y1),
        ImVec2(x2, y2),
        ImColor(color[0], color[1], color[2], color[3]),
        settings.espLineThickness
    );
}

void CollectiblesESP::DrawText(float x, float y, const char* text, float* color) {
    // Draw text using ImGui with background
    auto* drawList = ImGui::GetBackgroundDrawList();
    ImVec2 textSize = ImGui::CalcTextSize(text);
    ImVec2 pos(x - textSize.x / 2.0f, y - textSize.y - 5.0f);
    
    // Background
    ImVec2 padding(4.0f, 2.0f);
    drawList->AddRectFilled(
        ImVec2(pos.x - padding.x, pos.y - padding.y),
        ImVec2(pos.x + textSize.x + padding.x, pos.y + textSize.y + padding.y),
        ImColor(0.0f, 0.0f, 0.0f, 0.7f),
        3.0f
    );
    
    // Text
    drawList->AddText(pos, ImColor(color[0], color[1], color[2], color[3]), text);
}

CVector CollectiblesESP::GetPlayerPosition() {
    // Use GameMemory to read player position
    return GameMemory::GetPlayerPosition();
}

float CollectiblesESP::CalculateDistance(const CVector& a, const CVector& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

void CollectiblesESP::RenderImGuiMenu() {
    if (!settings.showMenu) return;
    
    ImGui::SetNextWindowSize(ImVec2(400, 500), ImGuiCond_FirstUseEver);
    ImGui::Begin("Collectibles ESP", &settings.showMenu);
    
    ImGui::Checkbox("Enable ESP", &settings.enabled);
    ImGui::Separator();
    
    // Collectible toggles
    ImGui::Text("Show Collectibles:");
    ImGui::Checkbox("Horseshoes", &settings.showHorseshoes);
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "(%d/%d)", stats.collectedHorseshoes, stats.totalHorseshoes);
    
    ImGui::Checkbox("Spray Tags", &settings.showSprayTags);
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "(%d/%d)", stats.collectedSprayTags, stats.totalSprayTags);
    
    ImGui::Checkbox("Oysters", &settings.showOysters);
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "(%d/%d)", stats.collectedOysters, stats.totalOysters);
    
    ImGui::Checkbox("Snapshots", &settings.showSnapshots);
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "(%d/%d)", stats.collectedSnapshots, stats.totalSnapshots);
    
    ImGui::Separator();
    
    // Settings
    ImGui::Text("ESP Settings:");
    ImGui::Checkbox("Show Distance", &settings.showDistance);
    ImGui::Checkbox("Only Uncollected", &settings.showOnlyUncollected);
    ImGui::SliderFloat("Max Distance", &settings.maxDistance, 10.0f, 500.0f, "%.0f m");
    ImGui::SliderFloat("Line Thickness", &settings.espLineThickness, 1.0f, 5.0f, "%.1f");
    
    ImGui::Separator();
    
    // Colors
    if (ImGui::CollapsingHeader("Colors")) {
        ImGui::ColorEdit4("Horseshoes", settings.horseshoeColor);
        ImGui::ColorEdit4("Spray Tags", settings.sprayTagColor);
        ImGui::ColorEdit4("Oysters", settings.oysterColor);
        ImGui::ColorEdit4("Snapshots", settings.snapshotColor);
    }
    
    ImGui::Separator();
    
    // Statistics
    if (ImGui::CollapsingHeader("Statistics", ImGuiTreeNodeFlags_DefaultOpen)) {
        int total = stats.collectedHorseshoes + stats.collectedSprayTags + 
                    stats.collectedOysters + stats.collectedSnapshots;
        int maxTotal = stats.totalHorseshoes + stats.totalSprayTags + 
                       stats.totalOysters + stats.totalSnapshots;
        
        ImGui::Text("Total Progress: %d/%d (%.1f%%)", total, maxTotal, (total * 100.0f) / maxTotal);
        ImGui::ProgressBar((float)total / maxTotal);
    }
    
    ImGui::End();
}
