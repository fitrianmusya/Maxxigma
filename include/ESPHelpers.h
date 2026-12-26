#pragma once
#include "plugin.h"
#include "CVector.h"
#include "CCamera.h"
#include "CSprite.h"
#include "imgui.h"
#include <d3d9.h>

// Helper functions for ESP rendering with higher accuracy

namespace ESPHelpers {

// Screen dimensions
constexpr float SCREEN_WIDTH = 1920.0f;  // Adjust according to resolution
constexpr float SCREEN_HEIGHT = 1080.0f;

// ============================================================================
// World to Screen Conversion (Method 1 - Manual Matrix)
// ============================================================================
bool WorldToScreen_Matrix(const CVector& worldPos, float& screenX, float& screenY) {
    // Get view & projection matrices
    D3DXMATRIX viewMatrix, projMatrix;
    
    // From RenderWare camera
    RwCamera* camera = (RwCamera*)TheCamera.m_pRwCamera;
    if (!camera) return false;
    
    // Manual matrix calculation
    CVector camPos = TheCamera.GetPosition();
    CVector delta = worldPos - camPos;
    
    // Get camera vectors
    CVector* front = TheCamera.GetForward();
    CVector* right = TheCamera.GetRight();
    CVector* up = TheCamera.GetUp();
    
    if (!front || !right || !up) return false;
    
    // Transform to view space
    float viewX = DotProduct(delta, *right);
    float viewY = DotProduct(delta, *up);
    float viewZ = DotProduct(delta, *front);
    
    // Behind camera check
    if (viewZ < 0.1f) return false;
    
    // Project to screen
    float fov = TheCamera.m_fFOV;
    float aspect = SCREEN_WIDTH / SCREEN_HEIGHT;
    
    float screenXNorm = (viewX / viewZ) / (fov * aspect);
    float screenYNorm = (viewY / viewZ) / fov;
    
    // Convert to screen coordinates
    screenX = (screenXNorm * 0.5f + 0.5f) * SCREEN_WIDTH;
    screenY = (1.0f - (screenYNorm * 0.5f + 0.5f)) * SCREEN_HEIGHT;
    
    // Screen bounds check
    return (screenX >= 0 && screenX <= SCREEN_WIDTH &&
            screenY >= 0 && screenY <= SCREEN_HEIGHT);
}

// ============================================================================
// World to Screen Conversion (Method 2 - Using CSprite)
// ============================================================================
bool WorldToScreen_Sprite(const CVector& worldPos, float& screenX, float& screenY) {
    CVector screen;
    float w, h;
    
    // CSprite::CalcScreenCoors
    if (!CSprite::CalcScreenCoors(worldPos, &screen, &w, &h, true, true)) {
        return false;
    }
    
    // Check if position is valid
    if (screen.z < 1.0f) {
        return false; // Behind camera
    }
    
    screenX = screen.x;
    screenY = screen.y;
    
    return true;
}

// ============================================================================
// Distance Calculation with optimasi
// ============================================================================
inline float FastDistance(const CVector& a, const CVector& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

inline float FastDistance2D(const CVector& a, const CVector& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

inline float DistanceSquared(const CVector& a, const CVector& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// ============================================================================
// Enhanced Drawing Functions
// ============================================================================

// Draw 3D Box around collectible
void DrawBox3D(const CVector& center, float size, const ImVec4& color) {
    float halfSize = size * 0.5f;
    
    // Define 8 corners of box
    CVector corners[8] = {
        {center.x - halfSize, center.y - halfSize, center.z - halfSize},
        {center.x + halfSize, center.y - halfSize, center.z - halfSize},
        {center.x + halfSize, center.y + halfSize, center.z - halfSize},
        {center.x - halfSize, center.y + halfSize, center.z - halfSize},
        {center.x - halfSize, center.y - halfSize, center.z + halfSize},
        {center.x + halfSize, center.y - halfSize, center.z + halfSize},
        {center.x + halfSize, center.y + halfSize, center.z + halfSize},
        {center.x - halfSize, center.y + halfSize, center.z + halfSize}
    };
    
    // Convert to screen space
    float screenPos[8][2];
    bool visible[8];
    
    for (int i = 0; i < 8; i++) {
        visible[i] = WorldToScreen_Sprite(corners[i], screenPos[i][0], screenPos[i][1]);
    }
    
    // Draw edges
    ImU32 col = ImGui::ColorConvertFloat4ToU32(color);
    auto* drawList = ImGui::GetBackgroundDrawList();
    
    // Bottom face
    if (visible[0] && visible[1]) drawList->AddLine(
        ImVec2(screenPos[0][0], screenPos[0][1]),
        ImVec2(screenPos[1][0], screenPos[1][1]), col, 2.0f);
    if (visible[1] && visible[2]) drawList->AddLine(
        ImVec2(screenPos[1][0], screenPos[1][1]),
        ImVec2(screenPos[2][0], screenPos[2][1]), col, 2.0f);
    if (visible[2] && visible[3]) drawList->AddLine(
        ImVec2(screenPos[2][0], screenPos[2][1]),
        ImVec2(screenPos[3][0], screenPos[3][1]), col, 2.0f);
    if (visible[3] && visible[0]) drawList->AddLine(
        ImVec2(screenPos[3][0], screenPos[3][1]),
        ImVec2(screenPos[0][0], screenPos[0][1]), col, 2.0f);
    
    // Top face
    if (visible[4] && visible[5]) drawList->AddLine(
        ImVec2(screenPos[4][0], screenPos[4][1]),
        ImVec2(screenPos[5][0], screenPos[5][1]), col, 2.0f);
    if (visible[5] && visible[6]) drawList->AddLine(
        ImVec2(screenPos[5][0], screenPos[5][1]),
        ImVec2(screenPos[6][0], screenPos[6][1]), col, 2.0f);
    if (visible[6] && visible[7]) drawList->AddLine(
        ImVec2(screenPos[6][0], screenPos[6][1]),
        ImVec2(screenPos[7][0], screenPos[7][1]), col, 2.0f);
    if (visible[7] && visible[4]) drawList->AddLine(
        ImVec2(screenPos[7][0], screenPos[7][1]),
        ImVec2(screenPos[4][0], screenPos[4][1]), col, 2.0f);
    
    // Vertical edges
    if (visible[0] && visible[4]) drawList->AddLine(
        ImVec2(screenPos[0][0], screenPos[0][1]),
        ImVec2(screenPos[4][0], screenPos[4][1]), col, 2.0f);
    if (visible[1] && visible[5]) drawList->AddLine(
        ImVec2(screenPos[1][0], screenPos[1][1]),
        ImVec2(screenPos[5][0], screenPos[5][1]), col, 2.0f);
    if (visible[2] && visible[6]) drawList->AddLine(
        ImVec2(screenPos[2][0], screenPos[2][1]),
        ImVec2(screenPos[6][0], screenPos[6][1]), col, 2.0f);
    if (visible[3] && visible[7]) drawList->AddLine(
        ImVec2(screenPos[3][0], screenPos[3][1]),
        ImVec2(screenPos[7][0], screenPos[7][1]), col, 2.0f);
}

// Draw circle indicator at position
void DrawCircle3D(const CVector& center, float radius, const ImVec4& color) {
    constexpr int segments = 32;
    float angleStep = (2.0f * 3.14159f) / segments;
    
    CVector prevPoint = center;
    prevPoint.x += radius;
    
    float prevScreenX, prevScreenY;
    bool prevVisible = WorldToScreen_Sprite(prevPoint, prevScreenX, prevScreenY);
    
    ImU32 col = ImGui::ColorConvertFloat4ToU32(color);
    auto* drawList = ImGui::GetBackgroundDrawList();
    
    for (int i = 1; i <= segments; i++) {
        float angle = angleStep * i;
        CVector point = center;
        point.x += cosf(angle) * radius;
        point.y += sinf(angle) * radius;
        
        float screenX, screenY;
        bool visible = WorldToScreen_Sprite(point, screenX, screenY);
        
        if (prevVisible && visible) {
            drawList->AddLine(
                ImVec2(prevScreenX, prevScreenY),
                ImVec2(screenX, screenY), col, 2.0f);
        }
        
        prevPoint = point;
        prevScreenX = screenX;
        prevScreenY = screenY;
        prevVisible = visible;
    }
}

// Draw text with background
void DrawTextWithBackground(float x, float y, const char* text, 
                          const ImVec4& textColor, const ImVec4& bgColor) {
    auto* drawList = ImGui::GetBackgroundDrawList();
    
    ImVec2 textSize = ImGui::CalcTextSize(text);
    ImVec2 pos(x, y);
    
    // Background
    ImVec2 padding(4.0f, 2.0f);
    drawList->AddRectFilled(
        ImVec2(pos.x - padding.x, pos.y - padding.y),
        ImVec2(pos.x + textSize.x + padding.x, pos.y + textSize.y + padding.y),
        ImGui::ColorConvertFloat4ToU32(bgColor),
        3.0f
    );
    
    // Border
    drawList->AddRect(
        ImVec2(pos.x - padding.x, pos.y - padding.y),
        ImVec2(pos.x + textSize.x + padding.x, pos.y + textSize.y + padding.y),
        ImGui::ColorConvertFloat4ToU32(textColor),
        3.0f, 0, 1.5f
    );
    
    // Text
    drawList->AddText(pos, ImGui::ColorConvertFloat4ToU32(textColor), text);
}

// Draw directional arrow
void DrawArrow2D(float x1, float y1, float x2, float y2, 
                const ImVec4& color, float thickness = 2.0f) {
    auto* drawList = ImGui::GetBackgroundDrawList();
    ImU32 col = ImGui::ColorConvertFloat4ToU32(color);
    
    // Main line
    drawList->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), col, thickness);
    
    // Arrow head
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = sqrtf(dx * dx + dy * dy);
    
    if (len > 0) {
        dx /= len;
        dy /= len;
        
        float arrowSize = 10.0f;
        float arrowAngle = 0.5f;
        
        float ax1 = x2 - (dx * cosf(arrowAngle) - dy * sinf(arrowAngle)) * arrowSize;
        float ay1 = y2 - (dy * cosf(arrowAngle) + dx * sinf(arrowAngle)) * arrowSize;
        
        float ax2 = x2 - (dx * cosf(-arrowAngle) - dy * sinf(-arrowAngle)) * arrowSize;
        float ay2 = y2 - (dy * cosf(-arrowAngle) + dx * sinf(-arrowAngle)) * arrowSize;
        
        drawList->AddLine(ImVec2(x2, y2), ImVec2(ax1, ay1), col, thickness);
        drawList->AddLine(ImVec2(x2, y2), ImVec2(ax2, ay2), col, thickness);
    }
}

// Check if position is on screen
bool IsOnScreen(float x, float y) {
    return (x >= 0 && x <= SCREEN_WIDTH && y >= 0 && y <= SCREEN_HEIGHT);
}

// Get color based on distance (gradient from green to red)
ImVec4 GetDistanceColor(float distance, float maxDistance) {
    float ratio = std::min(distance / maxDistance, 1.0f);
    
    // Green -> Yellow -> Red
    if (ratio < 0.5f) {
        // Green to Yellow
        float t = ratio * 2.0f;
        return ImVec4(t, 1.0f, 0.0f, 1.0f);
    } else {
        // Yellow to Red
        float t = (ratio - 0.5f) * 2.0f;
        return ImVec4(1.0f, 1.0f - t, 0.0f, 1.0f);
    }
}

} // namespace ESPHelpers
