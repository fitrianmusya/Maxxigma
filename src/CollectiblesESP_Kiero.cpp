// Collectibles ESP with Kiero D3D9 Hook
#include <windows.h>
#include <shlobj.h>  // For SHGetFolderPath
#include <d3d9.h>
#include <d3dx9.h>
#include <string>
#include <cmath>
#include "kiero.h"
#include "CollectiblesData.h"
#include "safetyhook.hpp"
#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"
#include <setjmp.h>
#include <signal.h>

#pragma comment(lib, "shell32.lib")  // Link shell32 for SHGetFolderPath

// D3D9 function typedef
typedef HRESULT(__stdcall* EndScene)(LPDIRECT3DDEVICE9);
static EndScene oEndScene = NULL;
static safetyhook::InlineHook oEndSceneHook;

typedef BOOL (WINAPI* SetCursorPos_t)(int, int);
static SetCursorPos_t oSetCursorPos = NULL;
static safetyhook::InlineHook oSetCursorPosHook;

typedef BOOL (WINAPI* ClipCursor_t)(const RECT*);
static ClipCursor_t oClipCursor = NULL;
static safetyhook::InlineHook oClipCursorHook;

typedef bool (__cdecl* ProcessLineOfSight_t)(const void*, const void*, void*, void*&, bool, bool, bool, bool, bool, bool, bool, bool);
static ProcessLineOfSight_t oProcessLineOfSight = NULL;
static safetyhook::InlineHook oProcessLineOfSightHook;

// Vehicle noclip (ProcessColModels)
struct ColPoint { float point[3]; float pad; float normal[3]; char rest[0x2C - 0x1C]; };
typedef int (__cdecl* ProcessColModels_t)(const void*, void*, const void*, void*, ColPoint*, ColPoint*, float*, bool);
static ProcessColModels_t oProcessColModels = NULL;
static safetyhook::InlineHook oProcessColModelsHook;

typedef HRESULT(APIENTRY* SetRenderState_t)(IDirect3DDevice9*, D3DRENDERSTATETYPE, DWORD);
static SetRenderState_t oSetRenderState = NULL;
static bool s_renderStateHooked = false;

typedef HRESULT(APIENTRY* DrawIndexedPrimitive_t)(IDirect3DDevice9*, D3DPRIMITIVETYPE, INT, UINT, UINT, UINT, UINT);
static DrawIndexedPrimitive_t oDrawIndexedPrimitive = NULL;
typedef HRESULT(APIENTRY* DrawPrimitive_t)(IDirect3DDevice9*, D3DPRIMITIVETYPE, UINT, UINT);
static DrawPrimitive_t oDrawPrimitive = NULL;
HRESULT APIENTRY hkSetRenderState(IDirect3DDevice9*, D3DRENDERSTATETYPE, DWORD);
HRESULT APIENTRY hkDrawIndexedPrimitive(IDirect3DDevice9*, D3DPRIMITIVETYPE, INT, UINT, UINT, UINT, UINT);
HRESULT APIENTRY hkDrawPrimitive(IDirect3DDevice9*, D3DPRIMITIVETYPE, UINT, UINT);
bool IsCollectibleCollected(int type, int index);
int GetCollectedCount(int type);
void RenderNPCs();
void ToggleModMenu();

// D3D9 objects
static LPDIRECT3DDEVICE9 g_pd3dDevice = NULL;
static ID3DXFont* g_pFont = NULL;
static ID3DXLine* g_pLine = NULL;
static LPDIRECT3DTEXTURE9 g_pBlurTex = NULL;
static LPD3DXSPRITE g_pSprite = NULL;
static int g_blurW = 0;
static int g_blurH = 0;
static bool showMenu = false;
#define TIME_SCALE_ADDR 0xB7CB64
static float g_screenWidth = 640.0f;
static float g_screenHeight = 480.0f;
static HWND g_hWnd = NULL;
static WNDPROC oWndProc = NULL;
static bool imguiInitialized = false;

// Cheat state
static std::string cheatBuffer;
static bool espEnabled = false;
static bool horseshoesEnabled = false;
static bool sprayTagsEnabled = false;
static bool oystersEnabled = false;
static bool snapshotsEnabled = false;
static bool npcEspEnabled = false;
static bool npcSkeletonEnabled = false;
static bool wallhackEnabled = false;
static bool noclipEnabled = false;
static bool bulletPenetrationEnabled = false;
static bool vehicleNoclipEnabled = false;
static bool vehicleHeightLock = false;
static float vehicleLockZ = 0.0f;
static HHOOK keyboardHook = NULL;
static float g_savedTimeScale = 1.0f;
static bool g_menuFrozen = false;

// Log file handle (kept open for reliability)
static FILE* g_LogFile = NULL;
static CRITICAL_SECTION g_LogCS;
static bool g_LogInitialized = false;
static char g_LogFilePath[MAX_PATH] = {0};

// Get full path for log file
void GetLogFilePath(char* buffer, size_t bufferSize) {
    // Try multiple locations in order of preference
    
    // 1. First try USERPROFILE\Documents (writable, accessible)
    char* userProfile = getenv("USERPROFILE");
    if (userProfile) {
        char documentsPath[MAX_PATH];
        snprintf(documentsPath, sizeof(documentsPath), "%s\\Documents", userProfile);
        CreateDirectoryA(documentsPath, NULL);
        snprintf(buffer, bufferSize, "%s\\CollectiblesESP_Kiero.log", documentsPath);
        return;
    }
    
    // 3. Try game directory (where the DLL is loaded)
    HMODULE hModule = NULL;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)&GetLogFilePath, &hModule)) {
        if (GetModuleFileNameA(hModule, buffer, bufferSize)) {
            char* lastSlash = strrchr(buffer, '\\');
            if (lastSlash) {
                *(lastSlash + 1) = '\0';
                strcat_s(buffer, bufferSize, "CollectiblesESP_Kiero.log");
                return;
            }
        }
    }
    
    // 4. Fallback to temp directory
    char tempPath[MAX_PATH];
    if (GetTempPathA(MAX_PATH, tempPath)) {
        snprintf(buffer, bufferSize, "%sCollectiblesESP_Kiero.log", tempPath);
        return;
    }
    
    // 5. Last resort - current directory
    strcpy_s(buffer, bufferSize, "CollectiblesESP_Kiero.log");
}

// Initialize logging system
void InitLogging() {
    if (g_LogInitialized) return;
    
    InitializeCriticalSection(&g_LogCS);
    
    // Get log file path
    GetLogFilePath(g_LogFilePath, sizeof(g_LogFilePath));
    
    // Try to open log file in append mode
    g_LogFile = fopen(g_LogFilePath, "a");
    
    if (!g_LogFile) {
        // If that fails, try creating in temp directory
        char tempPath[MAX_PATH];
        GetTempPathA(MAX_PATH, tempPath);
        snprintf(g_LogFilePath, sizeof(g_LogFilePath), "%sCollectiblesESP_Kiero.log", tempPath);
        g_LogFile = fopen(g_LogFilePath, "a");
    }
    
    if (g_LogFile) {
        // Disable buffering for immediate writes
        setvbuf(g_LogFile, NULL, _IONBF, 0);
        g_LogInitialized = true;
        
        // Write separator for new session
        fprintf(g_LogFile, "\n========================================\n");
        SYSTEMTIME st;
        GetLocalTime(&st);
        fprintf(g_LogFile, "Session started: %04d-%02d-%02d %02d:%02d:%02d\n", 
                st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        fprintf(g_LogFile, "Log file: %s\n", g_LogFilePath);
        fprintf(g_LogFile, "========================================\n");
        fflush(g_LogFile);
    }
}

// Cleanup logging system
void CleanupLogging() {
    if (!g_LogInitialized) return;
    
    EnterCriticalSection(&g_LogCS);
    if (g_LogFile) {
        fprintf(g_LogFile, "========================================\n");
        fprintf(g_LogFile, "Session ended\n");
        fprintf(g_LogFile, "========================================\n\n");
        fflush(g_LogFile);
        fclose(g_LogFile);
        g_LogFile = NULL;
    }
    LeaveCriticalSection(&g_LogCS);
    DeleteCriticalSection(&g_LogCS);
    g_LogInitialized = false;
}

// Log function (thread-safe with immediate flush)
void LogMessage(const char* msg) {
    if (!g_LogInitialized) {
        InitLogging();
    }
    
    if (!g_LogFile) {
        // If logging still fails, try to write to a MessageBox as fallback
        static int failCount = 0;
        if (failCount < 3) { // Only show first 3 errors
            char errorMsg[512];
            snprintf(errorMsg, sizeof(errorMsg), "Logging failed!\nMessage: %s\nLog file: %s", msg, g_LogFilePath);
            MessageBoxA(NULL, errorMsg, "Log Error", MB_OK | MB_ICONWARNING | MB_TOPMOST);
            failCount++;
        }
        return;
    }
    
    EnterCriticalSection(&g_LogCS);
    
    SYSTEMTIME st;
    GetLocalTime(&st);
    fprintf(g_LogFile, "[%02d:%02d:%02d.%03d] %s\n", 
            st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, msg);
    fflush(g_LogFile);  // Force immediate write
    
    LeaveCriticalSection(&g_LogCS);
}

// Log function with format support
void LogMessageF(const char* format, ...) {
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    LogMessage(buffer);
}

// Collectible structure
struct Collectible {
    float x, y, z;
    std::string name;
    int type; // 0=horseshoe, 1=spray, 2=oyster, 3=snapshot
    int index; // per-type index (0-based) for collected-flag lookup
};

// Sample collectibles (first 10 of each type for testing)
static std::vector<Collectible> collectibles;
// GTA SA Memory addresses
#define PLAYER_X_ADDR 0xB6F2E4
#define PLAYER_Y_ADDR 0xB6F2E8
#define PLAYER_Z_ADDR 0xB6F2EC
#define HORSESHOE_COUNT_ADDR 0xA4A708
#define HORSESHOE_FLAGS_ADDR 0xA4A6F0
#define SPRAY_TAG_COUNT_ADDR 0xA4A6F8
#define SPRAY_TAG_FLAGS_ADDR 0xA4A6E0
#define OYSTER_COUNT_ADDR 0xA4A718
#define OYSTER_FLAGS_ADDR 0xA4A700
#define SNAPSHOT_COUNT_ADDR 0xA4A728
#define SNAPSHOT_FLAGS_ADDR 0xA4A710

// Get player position
bool GetPlayerPosition(float& x, float& y, float& z) {
    x = *(float*)PLAYER_X_ADDR;
    y = *(float*)PLAYER_Y_ADDR;
    z = *(float*)PLAYER_Z_ADDR;
    return true;
}

// Calculate distance
float Distance3D(float x1, float y1, float z1, float x2, float y2, float z2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float dz = z2 - z1;
    return sqrtf(dx*dx + dy*dy + dz*dz);
}

// WorldToScreen using GTA SA CSprite::CalcScreenCoors
struct RwV3d { float x, y, z; };
typedef bool (__cdecl *CalcScreenCoors_t)(const RwV3d&, RwV3d*, float*, float*, bool, bool);
static CalcScreenCoors_t pCalcScreenCoors = (CalcScreenCoors_t)0x70CE30;

bool WorldToScreen(float worldX, float worldY, float worldZ, float& screenX, float& screenY) {
    RwV3d pos = { worldX, worldY, worldZ };
    RwV3d screen;
    float w, h;
    if (!pCalcScreenCoors(pos, &screen, &w, &h, true, true)) {
        return false;
    }
    if (screen.z < 1.0f) {
        return false;
    }
    screenX = screen.x;
    screenY = screen.y;
    return true;
}

void DrawLine(float x1, float y1, float x2, float y2, D3DCOLOR color);
void DrawTextESP(const char* text, int x, int y, D3DCOLOR color);

// NPC / Ped support
struct CPool {
    void* objects;
    unsigned char* flags;
    int size;
    int count;
};

// GTA SA CPed::GetBonePosition (thiscall)
typedef void (__thiscall* GetBonePosition_t)(void*, RwV3d*, int, bool);
static GetBonePosition_t pGetBonePosition = (GetBonePosition_t)0x5E4280;

// Bone ids (approximate GTA SA ped bone indices)
static const int BONE_ROOT = 0;
static const int BONE_PELVIS = 1;
static const int BONE_SPINE1 = 3;
static const int BONE_UPPERTORSO = 4;
static const int BONE_NECK = 5;
static const int BONE_HEAD = 8;
static const int BONE_R_CLAVICLE = 21;
static const int BONE_R_UPPERARM = 22;
static const int BONE_R_FOREARM = 23;
static const int BONE_R_HAND = 24;
static const int BONE_L_CLAVICLE = 31;
static const int BONE_L_UPPERARM = 32;
static const int BONE_L_FOREARM = 33;
static const int BONE_L_HAND = 34;
static const int BONE_L_THIGH = 41;
static const int BONE_L_CALF = 42;
static const int BONE_L_FOOT = 43;
static const int BONE_R_THIGH = 51;
static const int BONE_R_CALF = 52;
static const int BONE_R_FOOT = 53;

// Skeleton bone connections
static const int bonePairs[][2] = {
    {BONE_HEAD, BONE_NECK},
    {BONE_NECK, BONE_UPPERTORSO},
    {BONE_UPPERTORSO, BONE_SPINE1},
    {BONE_SPINE1, BONE_PELVIS},
    {BONE_PELVIS, BONE_ROOT},
    {BONE_NECK, BONE_L_CLAVICLE},
    {BONE_L_CLAVICLE, BONE_L_UPPERARM},
    {BONE_L_UPPERARM, BONE_L_FOREARM},
    {BONE_L_FOREARM, BONE_L_HAND},
    {BONE_NECK, BONE_R_CLAVICLE},
    {BONE_R_CLAVICLE, BONE_R_UPPERARM},
    {BONE_R_UPPERARM, BONE_R_FOREARM},
    {BONE_R_FOREARM, BONE_R_HAND},
    {BONE_PELVIS, BONE_L_THIGH},
    {BONE_L_THIGH, BONE_L_CALF},
    {BONE_L_CALF, BONE_L_FOOT},
    {BONE_PELVIS, BONE_R_THIGH},
    {BONE_R_THIGH, BONE_R_CALF},
    {BONE_R_CALF, BONE_R_FOOT},
};

bool GetPedBoneWorld(int ped, int boneId, float& x, float& y, float& z) {
    if (!ped || IsBadReadPtr((void*)ped, 4)) return false;
    RwV3d out = {0,0,0};
    pGetBonePosition((void*)ped, &out, boneId, false);
    if (out.x == 0 && out.y == 0 && out.z == 0) return false;
    x = out.x; y = out.y; z = out.z;
    return true;
}
void RenderNPCs() {
    if (!npcEspEnabled) return;
    if (!g_pFont || !g_pLine) return;

    LogMessage("RenderNPCs: start");

    float playerX, playerY, playerZ;
    if (!GetPlayerPosition(playerX, playerY, playerZ)) return;

    DWORD playerPed = *(DWORD*)0xB6F5F0;

    CPool* pedPool = *(CPool**)0xB74490;
    if (!pedPool || IsBadReadPtr(pedPool, sizeof(CPool))) return;
    if (!pedPool->objects || !pedPool->flags) return;
    if (pedPool->size <= 0 || pedPool->size > 10000) return;

    LogMessageF("RenderNPCs: pool size=%d, objects=%p, flags=%p", pedPool->size, pedPool->objects, pedPool->flags);

    const float maxDist = 50.0f;
    int drawn = 0;
    int validPos = 0;
    int inRange = 0;
    for (int i = 0; i < pedPool->size; i++) {
        if (pedPool->flags[i] & 0x80) continue;
        void* ped = (void*)((char*)pedPool->objects + i * 0x7C4);
        if (!ped || IsBadReadPtr(ped, 4)) continue;
        if (ped == (void*)playerPed) continue;

        void* mat = *(void**)((char*)ped + 0x14);
        float bx, by, bz;
        if (mat && !IsBadReadPtr(mat, 0x3C)) {
            float* ppos = (float*)((char*)mat + 0x30);
            bx = ppos[0]; by = ppos[1]; bz = ppos[2];
        } else {
            float* ppos = (float*)((char*)ped + 0x4);
            bx = ppos[0]; by = ppos[1]; bz = ppos[2];
        }
        float dist = Distance3D(playerX, playerY, playerZ, bx, by, bz);
        validPos++;
        if (dist <= maxDist) inRange++;

        if (dist > maxDist) continue;

        // Draw skeleton
        if (npcSkeletonEnabled) {
            for (size_t k = 0; k < sizeof(bonePairs)/sizeof(bonePairs[0]); k++) {
                float x1,y1,z1,x2,y2,z2;
                if (!GetPedBoneWorld((int)ped, bonePairs[k][0], x1,y1,z1)) continue;
                if (!GetPedBoneWorld((int)ped, bonePairs[k][1], x2,y2,z2)) continue;
                float sx1,sy1,sx2,sy2;
                if (!WorldToScreen(x1,y1,z1,sx1,sy1)) continue;
                if (!WorldToScreen(x2,y2,z2,sx2,sy2)) continue;
                DrawLine(sx1, sy1, sx2, sy2, D3DCOLOR_ARGB(255, 0, 255, 0));
            }
        }

        // Draw label
        float sx, sy;
        if (WorldToScreen(bx, by, bz, sx, sy)) {
            char text[64];
            sprintf(text, "NPC\n%.1fm", dist);
            DrawTextESP(text, (int)sx, (int)sy, D3DCOLOR_ARGB(255, 255, 80, 80));
            drawn++;
        }
    }

    if (drawn > 0) {
        char ct[64];
        sprintf(ct, "NPCs: %d", drawn);
        DrawTextESP(ct, 10, 50, D3DCOLOR_ARGB(255, 255, 80, 80));
    }
    LogMessageF("RenderNPCs: drawn=%d validPos=%d inRange=%d", drawn, validPos, inRange);
}
// Draw text
void DrawTextESP(const char* text, int x, int y, D3DCOLOR color) {
    if (!g_pFont) return;
    
    RECT rect = {x, y, x + 500, y + 100};
    
    // Draw shadow
    RECT shadowRect = {x + 1, y + 1, x + 501, y + 101};
    g_pFont->DrawTextA(NULL, text, -1, &shadowRect, DT_NOCLIP, D3DCOLOR_ARGB(255, 0, 0, 0));
    
    // Draw text
    g_pFont->DrawTextA(NULL, text, -1, &rect, DT_NOCLIP, color);
}

// Draw line
void DrawLine(float x1, float y1, float x2, float y2, D3DCOLOR color) {
    if (!g_pLine) return;
    
    D3DXVECTOR2 vertices[2];
    vertices[0] = D3DXVECTOR2(x1, y1);
    vertices[1] = D3DXVECTOR2(x2, y2);
    
    g_pLine->SetWidth(2.0f);
    g_pLine->Begin();
    g_pLine->Draw(vertices, 2, color);
    g_pLine->End();
}

// Render ESP
void RenderESP() {
    if (!espEnabled) return;
    
    float playerX, playerY, playerZ;
    if (!GetPlayerPosition(playerX, playerY, playerZ)) {
        return;
    }
    
    // Draw status
    char statusText[256];
    sprintf(statusText, "ESP: ON | H:%s S:%s O:%s P:%s | Tags:%d/100 HS:%d/50 Oy:%d/50 Sn:%d/50",
        horseshoesEnabled ? "Y" : "N",
        sprayTagsEnabled ? "Y" : "N",
        oystersEnabled ? "Y" : "N",
        snapshotsEnabled ? "Y" : "N",
        GetCollectedCount(1),
        GetCollectedCount(0),
        GetCollectedCount(2),
        GetCollectedCount(3));
    DrawTextESP(statusText, 10, 10, D3DCOLOR_ARGB(255, 0, 255, 0));
    
    // Draw collectibles
    int drawnCount = 0;
    for (const auto& col : collectibles) {
        // Check if this type is enabled
        bool shouldDraw = false;
        if (col.type == 0 && horseshoesEnabled) shouldDraw = true;
        if (col.type == 1 && sprayTagsEnabled) shouldDraw = true;
        if (col.type == 2 && oystersEnabled) shouldDraw = true;
        if (col.type == 3 && snapshotsEnabled) shouldDraw = true;

        if (!shouldDraw) continue;
        // Skip if already collected
        if (IsCollectibleCollected(col.type, col.index)) continue;
        
        // Calculate distance
        float dist = Distance3D(playerX, playerY, playerZ, col.x, col.y, col.z);
        
        // Only show nearby (within 100 units), unless wallhack extends range
        float maxDist = wallhackEnabled ? 2000.0f : 500.0f;
        if (dist > maxDist) continue;
        
        // Convert to screen space
        float screenX, screenY;
        if (WorldToScreen(col.x, col.y, col.z, screenX, screenY)) {
            // Choose color based on type
            D3DCOLOR color;
            switch (col.type) {
                case 0: color = D3DCOLOR_ARGB(255, 255, 215, 0); break; // Gold for horseshoes
                case 1: color = D3DCOLOR_ARGB(255, 255, 0, 255); break; // Magenta for spray tags
                case 2: color = D3DCOLOR_ARGB(255, 0, 191, 255); break; // Deep sky blue for oysters
                case 3: color = D3DCOLOR_ARGB(255, 0, 255, 0); break; // Green for snapshots
                default: color = D3DCOLOR_ARGB(255, 255, 255, 255);
            }
            
            // Draw line from center to collectible
            DrawLine(g_screenWidth / 2.0f, g_screenHeight / 2.0f, screenX, screenY, color);
            
            // Draw text
            char text[128];
            sprintf(text, "%s\n%.1fm", col.name.c_str(), dist);
            DrawTextESP(text, (int)screenX, (int)screenY, color);
            
            drawnCount++;
        }
    }
    
    // Draw count
    if (drawnCount > 0) {
        char countText[64];
        sprintf(countText, "Nearby: %d", drawnCount);
        DrawTextESP(countText, 10, 30, D3DCOLOR_ARGB(255, 255, 255, 0));
    }
}

// Hooked EndScene
HRESULT __stdcall hkEndScene(LPDIRECT3DDEVICE9 pDevice) {
    static bool firstCall = true;
    if (firstCall) {
        LogMessage("EndScene hook called for the first time!");
        firstCall = false;
    }
    
    if (!g_pd3dDevice) {
        LogMessage("Initializing D3D9 resources...");
        g_pd3dDevice = pDevice;

        D3DXCreateFontA(pDevice, 16, 0, FW_BOLD, 1, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
            "Arial", &g_pFont);

        D3DXCreateLine(pDevice, &g_pLine);
        D3DXCreateSprite(pDevice, &g_pSprite);

        // D3D vtable hooks disabled for stability
        LogMessage("D3D vtable hooks skipped (stability)");
        if (false) {
            void** vtbl = *reinterpret_cast<void***>(pDevice);
            if (vtbl) {
                DWORD oldProtect = 0;
                VirtualProtect(&vtbl[54], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProtect);
                oSetRenderState = reinterpret_cast<SetRenderState_t>(vtbl[54]);
                vtbl[54] = reinterpret_cast<void*>(hkSetRenderState);
                VirtualProtect(&vtbl[54], sizeof(void*), oldProtect, &oldProtect);
                s_renderStateHooked = true;
                LogMessage("SetRenderState vtable hooked (wallhack)");
            }

            // Hook DrawIndexedPrimitive (79) and DrawPrimitive (78)
            DWORD oldP = 0;
            VirtualProtect(&vtbl[79], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldP);
            oDrawIndexedPrimitive = reinterpret_cast<DrawIndexedPrimitive_t>(vtbl[79]);
            vtbl[79] = reinterpret_cast<void*>(hkDrawIndexedPrimitive);
            VirtualProtect(&vtbl[79], sizeof(void*), oldP, &oldP);

            VirtualProtect(&vtbl[78], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldP);
            oDrawPrimitive = reinterpret_cast<DrawPrimitive_t>(vtbl[78]);
            vtbl[78] = reinterpret_cast<void*>(hkDrawPrimitive);
            VirtualProtect(&vtbl[78], sizeof(void*), oldP, &oldP);
            LogMessage("DIP/DP vtable hooked (wallhack)");
        }

        LogMessage("D3D9 resources initialized successfully");
    }

    if (!imguiInitialized && g_hWnd) {
        LogMessage("Initializing ImGui...");
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.MouseDrawCursor = false;
        (void)io;
        ImGui::StyleColorsDark();
        ImGui_ImplWin32_Init(g_hWnd);
        ImGui_ImplDX9_Init(pDevice);
        imguiInitialized = true;
        LogMessage("ImGui initialized");
    }

    if (imguiInitialized) {
        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
    }

    if (g_pd3dDevice) {
        D3DVIEWPORT9 vp;
        if (SUCCEEDED(g_pd3dDevice->GetViewport(&vp)) && vp.Width > 0 && vp.Height > 0) {
            g_screenWidth = (float)vp.Width;
            g_screenHeight = (float)vp.Height;
        }
    }

    // Poll hotkey every frame (reliable fallback)
    static bool hotkeyPrev = false;
    bool hotkeyNow = (GetAsyncKeyState('B') & 0x8000) &&
                     (GetAsyncKeyState(VK_CONTROL) & 0x8000) &&
                     (GetAsyncKeyState(VK_SHIFT) & 0x8000);
    if (hotkeyNow && !hotkeyPrev) {
        LogMessage("Hotkey polled");
        ToggleModMenu();
    }
    hotkeyPrev = hotkeyNow;

    // Keep mouse free while menu is open (override game's per-frame clip)
    if (showMenu) {
        if (oClipCursor) oClipCursor(NULL); else ClipCursor(NULL);
        while (ShowCursor(TRUE) < 0) {}
        SetCursor(LoadCursor(NULL, IDC_ARROW));
    }

    // Blur/dim background while mod menu is open
    if (showMenu && g_pSprite) {
        // Create (or recreate) blur texture at quarter resolution
        int bw = (int)(g_screenWidth / 4.0f);
        int bh = (int)(g_screenHeight / 4.0f);
        if (bw < 64) bw = 64;
        if (bh < 64) bh = 64;
        if (!g_pBlurTex || g_blurW != bw || g_blurH != bh) {
            if (g_pBlurTex) { g_pBlurTex->Release(); g_pBlurTex = NULL; }
            D3DXCreateTexture(pDevice, bw, bh, 1, D3DUSAGE_RENDERTARGET,
                              D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &g_pBlurTex);
            g_blurW = bw;
            g_blurH = bh;
        }
        if (g_pBlurTex) {
            IDirect3DSurface9* pBack = NULL;
            IDirect3DSurface9* pSurf = NULL;
            if (SUCCEEDED(pDevice->GetRenderTarget(0, &pBack)) &&
                SUCCEEDED(g_pBlurTex->GetSurfaceLevel(0, &pSurf))) {
                pDevice->StretchRect(pBack, NULL, pSurf, NULL, D3DTEXF_LINEAR);
            }
            if (pBack) pBack->Release();
            if (pSurf) pSurf->Release();

            D3DXMATRIX matScale;
            D3DXMatrixScaling(&matScale, g_screenWidth / (float)bw, g_screenHeight / (float)bh, 1.0f);
            g_pSprite->SetTransform(&matScale);
            g_pSprite->Begin(D3DXSPRITE_ALPHABLEND);
            D3DXVECTOR3 pos(0, 0, 0);
            g_pSprite->Draw(g_pBlurTex, NULL, NULL, &pos,
                            D3DCOLOR_ARGB(230, 255, 255, 255));
            g_pSprite->End();
            D3DXMATRIX ident;
            D3DXMatrixIdentity(&ident);
            g_pSprite->SetTransform(&ident);
        }
    }

    // Apply noclip collision toggle
    {
        DWORD player = *(DWORD*)0xB6F5F0;
        if (player) {
            BYTE* movFlags = (BYTE*)(player + 0x40);
            BYTE* entFlags = (BYTE*)(player + 0x1C);
            if (noclipEnabled) {
                movFlags[0] &= (BYTE)~0x08; // collidable off
                movFlags[0] |= 0x04;        // disable collision force
                entFlags[0] &= (BYTE)~0x02; // collision detection off
            } else {
                movFlags[0] |= 0x08;
                entFlags[0] |= 0x02;
            }
        }
    }

    // Vehicle height lock (F8)
    {
        uintptr_t veh = *reinterpret_cast<uintptr_t*>(0xBA18FC);
        uintptr_t m = veh ? *reinterpret_cast<uintptr_t*>(veh + 0x14) : 0;
        if (!m) vehicleHeightLock = false;
        else {
            float& z = *reinterpret_cast<float*>(m + 0x38);
            float& vz = *reinterpret_cast<float*>(veh + 0x4C);
            static bool f8prev = false;
            bool f8now = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
            if (f8now && !f8prev) { vehicleHeightLock = !vehicleHeightLock; vehicleLockZ = z; }
            f8prev = f8now;
            if (vehicleHeightLock && z < vehicleLockZ) { z = vehicleLockZ; if (vz < 0) vz = 0; }
        }
    }

    if (g_pFont && g_pLine) {
        RenderESP();
        RenderNPCs();
    }

    if (imguiInitialized && showMenu) {
        ImDrawList* bg = ImGui::GetBackgroundDrawList();
        bg->AddRectFilled(ImVec2(0, 0), ImVec2(g_screenWidth, g_screenHeight), IM_COL32(0, 0, 0, 120));
        ImGui::Begin("Collectibles ESP Menu", &showMenu, ImGuiWindowFlags_AlwaysAutoResize);
        if (ImGui::CollapsingHeader("ESP", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Checkbox("ESP Enabled", &espEnabled);
            ImGui::Checkbox("Horseshoes", &horseshoesEnabled);
            ImGui::Checkbox("Spray Tags", &sprayTagsEnabled);
            ImGui::Checkbox("Oysters", &oystersEnabled);
            ImGui::Checkbox("Snapshots", &snapshotsEnabled);
            if (ImGui::Button("Enable All")) {
                espEnabled = true;
                horseshoesEnabled = true;
                sprayTagsEnabled = true;
                oystersEnabled = true;
                snapshotsEnabled = true;
            }
            ImGui::SameLine();
            if (ImGui::Button("Disable All")) {
                espEnabled = false;
                horseshoesEnabled = false;
                sprayTagsEnabled = false;
                oystersEnabled = false;
                snapshotsEnabled = false;
            }
        }
        if (ImGui::CollapsingHeader("NPC")) {
            ImGui::Checkbox("NPC ESP", &npcEspEnabled);
            ImGui::Checkbox("NPC Skeleton", &npcSkeletonEnabled);
        }
        if (ImGui::CollapsingHeader("Cheats")) {
            ImGui::Text("Type cheat codes in-game:");
            ImGui::BulletText("DRAW, ESPHORSE, ESPSPRAY");
            ImGui::BulletText("ESPOYSTER, ESPSNAP, ESPALL, ESPOFF");
        }
        if (ImGui::CollapsingHeader("Hacks")) {
            ImGui::Checkbox("Wallhack (extended range)", &wallhackEnabled);
            ImGui::Checkbox("Noclip (walk through walls)", &noclipEnabled);
            ImGui::Checkbox("Bullets through walls", &bulletPenetrationEnabled);
            ImGui::Checkbox("Vehicle Noclip (F7)", &vehicleNoclipEnabled);
            ImGui::Checkbox("Vehicle Height Lock (F8)", &vehicleHeightLock);
        }
        ImGui::End();
        if (!showMenu && g_menuFrozen) {
            *(float*)TIME_SCALE_ADDR = g_savedTimeScale;
            g_menuFrozen = false;
            if (imguiInitialized) {
                ImGuiIO& io = ImGui::GetIO();
                io.MouseDrawCursor = false;
            }
            while (ShowCursor(FALSE) >= 0) {}
        }
    }

    if (imguiInitialized) {
        ImGui::EndFrame();
        ImGui::Render();
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
    }

    return oEndScene(pDevice);
}

// Process cheat codes
void ProcessCheat(const char* cheat) {
    char msg[512];
    sprintf(msg, "Cheat detected: %s", cheat);
    LogMessage(msg);
    
    if (strcmp(cheat, "DRAW") == 0) {
        espEnabled = !espEnabled;
        sprintf(msg, "ESP: %s", espEnabled ? "ON" : "OFF");
        LogMessage(msg);
    }
    else if (strcmp(cheat, "ESPHORSE") == 0) {
        espEnabled = true;
        horseshoesEnabled = !horseshoesEnabled;
        sprintf(msg, "Horseshoes: %s", horseshoesEnabled ? "ON" : "OFF");
        LogMessage(msg);
    }
    else if (strcmp(cheat, "ESPSPRAY") == 0) {
        espEnabled = true;
        sprayTagsEnabled = !sprayTagsEnabled;
        sprintf(msg, "Spray Tags: %s", sprayTagsEnabled ? "ON" : "OFF");
        LogMessage(msg);
    }
    else if (strcmp(cheat, "ESPOYSTER") == 0) {
        espEnabled = true;
        oystersEnabled = !oystersEnabled;
        sprintf(msg, "Oysters: %s", oystersEnabled ? "ON" : "OFF");
        LogMessage(msg);
    }
    else if (strcmp(cheat, "ESPSNAP") == 0) {
        espEnabled = true;
        snapshotsEnabled = !snapshotsEnabled;
        sprintf(msg, "Snapshots: %s", snapshotsEnabled ? "ON" : "OFF");
        LogMessage(msg);
    }
    else if (strcmp(cheat, "ESPNPC") == 0) {
        npcEspEnabled = !npcEspEnabled;
        sprintf(msg, "NPC ESP: %s", npcEspEnabled ? "ON" : "OFF");
        LogMessage(msg);
    }
    else if (strcmp(cheat, "ESPSKEL") == 0) {
        npcSkeletonEnabled = !npcSkeletonEnabled;
        sprintf(msg, "NPC Skeleton: %s", npcSkeletonEnabled ? "ON" : "OFF");
        LogMessage(msg);
    }
    else if (strcmp(cheat, "ESPALL") == 0) {
        espEnabled = true;
        horseshoesEnabled = true;
        sprayTagsEnabled = true;
        oystersEnabled = true;
        snapshotsEnabled = true;
        LogMessage("All ESP: ON");
    }
    else if (strcmp(cheat, "ESPOFF") == 0) {
        espEnabled = false;
        horseshoesEnabled = false;
        sprayTagsEnabled = false;
        oystersEnabled = false;
        snapshotsEnabled = false;
        LogMessage("All ESP: OFF");
    }
}

// Check for cheats in buffer
void CheckCheats() {
    std::string upper = cheatBuffer;
    for (auto& ch : upper) ch = toupper(ch);
    
    const char* cheats[] = { 
        "DRAW", "ESPHORSE", "ESPSPRAY", "ESPOYSTER", "ESPSNAP", "ESPALL", "ESPOFF", "ESPNPC", "ESPSKEL",
        NULL 
    };
    
    for (int i = 0; cheats[i] != NULL; i++) {
        size_t len = strlen(cheats[i]);
        if (upper.length() >= len) {
            std::string last = upper.substr(upper.length() - len);
            if (last == cheats[i]) {
                ProcessCheat(cheats[i]);
                cheatBuffer.clear();
                return;
            }
        }
    }
}

// Toggle mod menu and freeze/unfreeze game
void ToggleModMenu() {
    showMenu = !showMenu;
    if (showMenu) {
        g_savedTimeScale = *(float*)TIME_SCALE_ADDR;
        if (g_savedTimeScale == 0.0f) g_savedTimeScale = 1.0f;
        *(float*)TIME_SCALE_ADDR = 0.0f;
        if (imguiInitialized) {
            ImGuiIO& io = ImGui::GetIO();
            io.MouseDrawCursor = true;
        }
        LogMessage("Mod menu opened (game frozen)");
    } else {
        *(float*)TIME_SCALE_ADDR = g_savedTimeScale;
        if (imguiInitialized) {
            ImGuiIO& io = ImGui::GetIO();
            io.MouseDrawCursor = false;
        }
        LogMessage("Mod menu closed (game resumed)");
    }
}

// Hooked SetCursorPos: block while menu is open
BOOL WINAPI hkSetCursorPos(int x, int y) {
    if (showMenu) return TRUE;
    if (oSetCursorPos) return oSetCursorPos(x, y);
    return FALSE;
}

// Hooked ClipCursor: block while menu is open
BOOL WINAPI hkClipCursor(const RECT* lpRect) {
    if (showMenu) return TRUE;
    if (oClipCursor) return oClipCursor(lpRect);
    return FALSE;
}

// Hooked SetRenderState: disable z-buffer (wallhack) when enabled
HRESULT APIENTRY hkSetRenderState(IDirect3DDevice9* dev, D3DRENDERSTATETYPE state, DWORD value) {
    if (wallhackEnabled && state == D3DRS_ZENABLE) {
        value = D3DZB_FALSE;
    }
    if (oSetRenderState) return oSetRenderState(dev, state, value);
    return D3D_OK;
}

HRESULT APIENTRY hkDrawIndexedPrimitive(IDirect3DDevice9* dev, D3DPRIMITIVETYPE Type, INT BaseVertexIndex, UINT MinVertexIndex, UINT NumVertices, UINT startIndex, UINT primCount) {
    if (wallhackEnabled) {
        if (oSetRenderState) {
            oSetRenderState(dev, D3DRS_ZENABLE, D3DZB_FALSE);
            oSetRenderState(dev, D3DRS_ZFUNC, D3DCMP_ALWAYS);
        }
    }
    HRESULT hr = oDrawIndexedPrimitive ? oDrawIndexedPrimitive(dev, Type, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount) : D3D_OK;
    if (wallhackEnabled && oSetRenderState) {
        oSetRenderState(dev, D3DRS_ZENABLE, D3DZB_TRUE);
        oSetRenderState(dev, D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    }
    return hr;
}

HRESULT APIENTRY hkDrawPrimitive(IDirect3DDevice9* dev, D3DPRIMITIVETYPE Type, UINT StartVertex, UINT PrimitiveCount) {
    if (wallhackEnabled) {
        if (oSetRenderState) {
            oSetRenderState(dev, D3DRS_ZENABLE, D3DZB_FALSE);
            oSetRenderState(dev, D3DRS_ZFUNC, D3DCMP_ALWAYS);
        }
    }
    HRESULT hr = oDrawPrimitive ? oDrawPrimitive(dev, Type, StartVertex, PrimitiveCount) : D3D_OK;
    if (wallhackEnabled && oSetRenderState) {
        oSetRenderState(dev, D3DRS_ZENABLE, D3DZB_TRUE);
        oSetRenderState(dev, D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    }
    return hr;
}

// Hooked ProcessLineOfSight: let bullets pass through walls/objects
bool __cdecl hkProcessLineOfSight(const void* origin, const void* target, void* outColPoint, void*& outEntity, bool buildings, bool vehicles, bool peds, bool objects, bool dummies, bool doSeeThroughCheck, bool doCameraIgnoreCheck, bool doShootThroughCheck) {
    if (bulletPenetrationEnabled) {
        // Ignore world geometry so the trace reaches peds/vehicles behind walls
        buildings = false;
        objects = false;
        dummies = false;
        doShootThroughCheck = true;
    }
    if (oProcessLineOfSight) {
        return oProcessLineOfSight(origin, target, outColPoint, outEntity, buildings, vehicles, peds, objects, dummies, doSeeThroughCheck, doCameraIgnoreCheck, doShootThroughCheck);
    }
    return false;
}

// Hooked ProcessColModels: let vehicle pass through walls
int __cdecl hkProcessColModels(const void* matA, void* colA, const void* matB, void* colB,
                              ColPoint* spheres, ColPoint* lines, float* dists, bool flag) {
    int n = oProcessColModels ? oProcessColModels(matA, colA, matB, colB, spheres, lines, dists, flag) : 0;

    uintptr_t veh = *reinterpret_cast<uintptr_t*>(0xBA18FC);
    if (!vehicleNoclipEnabled || !veh) return n;

    const void* vm = *reinterpret_cast<const void**>(veh + 0x14);
    if (matA != vm && matB != vm) return n;

    int kept = 0;
    for (int i = 0; i < n; i++) {
        if (std::fabs(spheres[i].normal[2]) > 0.6f)
            spheres[kept++] = spheres[i];
    }
    return kept;
}

// Keyboard hook
LRESULT CALLBACK KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION && wParam == WM_KEYDOWN) {
        KBDLLHOOKSTRUCT* kbd = (KBDLLHOOKSTRUCT*)lParam;

        if (kbd->vkCode == VK_F7) {
            vehicleNoclipEnabled = !vehicleNoclipEnabled;
            LogMessage(vehicleNoclipEnabled ? "Vehicle Noclip: ON" : "Vehicle Noclip: OFF");
            return 1;
        }

        // Hotkey: CTRL + SHIFT + B toggles mod menu
        if (kbd->vkCode == 'B' &&
            (GetAsyncKeyState(VK_CONTROL) & 0x8000) &&
            (GetAsyncKeyState(VK_SHIFT) & 0x8000)) {
            ToggleModMenu();
            return 1; // swallow key
        }

        BYTE keyState[256] = {0};
        GetKeyboardState(keyState);
        
        char buffer[2] = {0};
        int result = ToAscii(kbd->vkCode, kbd->scanCode, keyState, (LPWORD)buffer, 0);
        
        if (result == 1) {
            char c = buffer[0];
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
                cheatBuffer += c;
                
                if (cheatBuffer.length() > 20) {
                    cheatBuffer = cheatBuffer.substr(cheatBuffer.length() - 20);
                }
                
                CheckCheats();
            }
        }
    }
    
    return CallNextHookEx(keyboardHook, nCode, wParam, lParam);
}

// WndProc hook
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (imguiInitialized) {
        ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam);
    }
    // While menu is open, capture all input for the overlay and block the game
    if (showMenu) {
        switch (msg) {
            case WM_MOUSEMOVE:
            case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
            case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
            case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK:
            case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
            case WM_KEYDOWN: case WM_KEYUP:
            case WM_SYSKEYDOWN: case WM_SYSKEYUP:
                if (msg == WM_KEYDOWN && wParam == VK_INSERT) {
                    ToggleModMenu();
                }
                return 0;
        }
    }
    if (msg == WM_KEYDOWN && wParam == VK_INSERT) {
        ToggleModMenu();
        return 0;
    }
    return CallWindowProc(oWndProc, hwnd, msg, wParam, lParam);
}

// Init thread
DWORD WINAPI InitThread(LPVOID param) {
    LogMessage("Init thread started");
    LogMessage("Waiting 5 seconds for game to load...");
    
    // Wait for game
    Sleep(5000);
    
    LogMessage("Game load wait complete, starting initialization");

    // Load all collectibles from data tables
    LogMessage("Loading collectibles data...");
    collectibles.clear();
    char nameBuf[64];
    for (int i = 0; i < 50; i++) {
        sprintf(nameBuf, "Horseshoe #%d", i + 1);
        collectibles.push_back({CollectiblesData::HORSESHOES[i][0], CollectiblesData::HORSESHOES[i][1], CollectiblesData::HORSESHOES[i][2], nameBuf, 0, i});
    }
    for (int i = 0; i < 100; i++) {
        sprintf(nameBuf, "Spray Tag #%d", i + 1);
        collectibles.push_back({CollectiblesData::SPRAY_TAGS[i][0], CollectiblesData::SPRAY_TAGS[i][1], CollectiblesData::SPRAY_TAGS[i][2], nameBuf, 1, i});
    }
    for (int i = 0; i < 50; i++) {
        sprintf(nameBuf, "Oyster #%d", i + 1);
        collectibles.push_back({CollectiblesData::OYSTERS[i][0], CollectiblesData::OYSTERS[i][1], CollectiblesData::OYSTERS[i][2], nameBuf, 2, i});
    }
    for (int i = 0; i < 50; i++) {
        sprintf(nameBuf, "Snapshot #%d", i + 1);
        collectibles.push_back({CollectiblesData::SNAPSHOTS[i][0], CollectiblesData::SNAPSHOTS[i][1], CollectiblesData::SNAPSHOTS[i][2], nameBuf, 3, i});
    }
    LogMessageF("Loaded %d collectibles (50 HS + 100 Tags + 50 Oysters + 50 Snapshots)", collectibles.size());
    
    LogMessage("Finding game window...");
    const char* titles[] = {"GTA: San Andreas", "Grand Theft Auto: San Andreas", "GTA San Andreas", NULL};
    for (int i = 0; titles[i]; i++) {
        g_hWnd = FindWindowA(NULL, titles[i]);
        if (g_hWnd) {
            LogMessageF("Found window with title: %s", titles[i]);
            break;
        }
    }
    if (!g_hWnd) {
        g_hWnd = GetForegroundWindow();
        LogMessage("Using foreground window as fallback");
    }
    
    if (g_hWnd) {
        oWndProc = (WNDPROC)SetWindowLongPtrA(g_hWnd, GWLP_WNDPROC, (LONG_PTR)WndProc);
        LogMessage("WndProc hooked successfully");
    } else {
        LogMessage("WARNING: Failed to find game window!");
    }
    
    // Initialize Kiero
    LogMessage("Initializing Kiero...");
    auto kieroStatus = kiero::init(kiero::RenderType::D3D9);
    
    if (kieroStatus == kiero::Status::Success) {
        LogMessage("Kiero initialized successfully");
        
        // Hook EndScene (index 42 for D3D9)
        if (kiero::getMethodsTable()) {
            void* endSceneAddr = (void*)kiero::getMethodsTable()[42];
            LogMessageF("EndScene address: 0x%p", endSceneAddr);
            
            if (endSceneAddr) {
                oEndSceneHook = safetyhook::create_inline(endSceneAddr, (void*)hkEndScene);
                oEndScene = (EndScene)oEndSceneHook.original<void*>();
                LogMessage("EndScene hooked via SafetyHook");
            } else {
                LogMessage("ERROR: EndScene address is NULL!");
            }
        } else {
            LogMessage("ERROR: Kiero methods table is NULL!");
        }
        
        LogMessage("EndScene hook setup complete");
        
        // Install keyboard hook
        LogMessage("Installing keyboard hook...");
        keyboardHook = SetWindowsHookExA(WH_KEYBOARD_LL, KeyboardProc, GetModuleHandle(NULL), 0);
        
        if (keyboardHook) {
            LogMessage("Keyboard hook installed successfully");
        } else {
            DWORD error = GetLastError();
            LogMessageF("Failed to install keyboard hook! Error code: %d", error);
        }

        // Hook SetCursorPos and ClipCursor to keep mouse free for the overlay
        HMODULE user32 = GetModuleHandleA("user32.dll");
        if (user32) {
            void* scp = (void*)GetProcAddress(user32, "SetCursorPos");
            void* cc = (void*)GetProcAddress(user32, "ClipCursor");
            if (scp) {
                oSetCursorPosHook = safetyhook::create_inline(scp, (void*)hkSetCursorPos);
                oSetCursorPos = (SetCursorPos_t)oSetCursorPosHook.original<void*>();
                LogMessage("SetCursorPos hooked");
            }
            if (cc) {
                oClipCursorHook = safetyhook::create_inline(cc, (void*)hkClipCursor);
                oClipCursor = (ClipCursor_t)oClipCursorHook.original<void*>();
                LogMessage("ClipCursor hooked");
            }
        }

        // Hook ProcessLineOfSight (0x56BA00) for bullet penetration
        void* pls = (void*)0x56BA00;
        oProcessLineOfSightHook = safetyhook::create_inline(pls, (void*)hkProcessLineOfSight);
        oProcessLineOfSight = (ProcessLineOfSight_t)oProcessLineOfSightHook.original<void*>();
        if (oProcessLineOfSight) LogMessage("ProcessLineOfSight hooked");
        else LogMessage("ProcessLineOfSight hook FAILED");

        // Hook ProcessColModels (0x4185C0) for vehicle noclip
        void* pcm = (void*)0x4185C0;
        oProcessColModelsHook = safetyhook::create_inline(pcm, (void*)hkProcessColModels);
        oProcessColModels = (ProcessColModels_t)oProcessColModelsHook.original<void*>();
        if (oProcessColModels) LogMessage("ProcessColModels hooked");
        else LogMessage("ProcessColModels hook FAILED");
    } else {
        LogMessageF("CRITICAL ERROR: Failed to initialize Kiero! Status code: %d", (int)kieroStatus);
        LogMessage("Possible causes:");
        LogMessage("  - DirectX 9 not available");
        LogMessage("  - Game not using D3D9");
        LogMessage("  - Another hook already present");
        LogMessage("  - Incompatible game version");
    }
    
    // Message pump
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return 0;
}

// Global flag untuk track initialization
static volatile bool g_DllMainCalled = false;
static volatile bool g_InitThreadStarted = false;

// Signal handler untuk catch crashes
void SignalHandler(int signal) {
    char msg[256];
    snprintf(msg, sizeof(msg), 
             "CRASH DETECTED!\n\nSignal: %d\n\nDllMain called: %s\nInit thread started: %s",
             signal,
             g_DllMainCalled ? "YES" : "NO",
             g_InitThreadStarted ? "YES" : "NO");
    MessageBoxA(NULL, msg, "ESP Crash Handler", MB_OK | MB_ICONERROR | MB_TOPMOST);
    
    // Try to cleanup logging
    if (g_LogFile) {
        fprintf(g_LogFile, "\n!!! CRASH DETECTED - Signal %d !!!\n", signal);
        fflush(g_LogFile);
        fclose(g_LogFile);
    }
}

// DLL Entry
BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        // Set signal handlers
        signal(SIGSEGV, SignalHandler);
        signal(SIGABRT, SignalHandler);
        signal(SIGILL, SignalHandler);
        signal(SIGFPE, SignalHandler);
        
        g_DllMainCalled = true;
        
        // Show MessageBox IMMEDIATELY to confirm DLL is loaded
        MessageBoxA(NULL, 
                   "DLL Loaded!\n\nCollectiblesESP_Kiero.asi has been injected into the game process.\n\nClick OK to continue initialization...",
                   "ESP Debug - DLL_PROCESS_ATTACH",
                   MB_OK | MB_ICONINFORMATION | MB_TOPMOST | MB_SETFOREGROUND);
        
        DisableThreadLibraryCalls(hModule);
        
        // Initialize logging
        InitLogging();
        
        if (g_LogInitialized) {
            char msg[512];
            snprintf(msg, sizeof(msg), 
                     "Logging initialized!\n\nLog file location:\n%s\n\nIf you can see this message, the DLL is working.",
                     g_LogFilePath);
            MessageBoxA(NULL, msg, "ESP Debug - Logging", MB_OK | MB_ICONINFORMATION | MB_TOPMOST);
        } else {
            char msg[512];
            snprintf(msg, sizeof(msg), 
                     "WARNING: Logging failed!\n\nAttempted path:\n%s\n\nError: %d\n\nThe mod will still work but won't create logs.",
                     g_LogFilePath, errno);
            MessageBoxA(NULL, msg, "ESP Debug - Logging Failed", MB_OK | MB_ICONWARNING | MB_TOPMOST);
        }
        
        LogMessage("=== Collectibles ESP with Kiero ===");
        LogMessage("DLL_PROCESS_ATTACH");
        LogMessageF("Module handle: 0x%p", hModule);
            
        // Create init thread
        g_InitThreadStarted = true;
        HANDLE hThread = CreateThread(NULL, 0, InitThread, NULL, 0, NULL);
        if (hThread) {
            LogMessage("Init thread created successfully");
            CloseHandle(hThread);
        } else {
            DWORD error = GetLastError();
            LogMessageF("CRITICAL: Failed to create init thread! Error: %d", error);
            
            char msg[256];
            snprintf(msg, sizeof(msg), 
                     "Failed to create init thread!\n\nError code: %d",
                     error);
            MessageBoxA(NULL, msg, "ESP Error", MB_OK | MB_ICONERROR | MB_TOPMOST);
        }
    }
    else if (reason == DLL_PROCESS_DETACH) {
        LogMessage("DLL_PROCESS_DETACH - Starting cleanup");
        
        if (keyboardHook) {
            UnhookWindowsHookEx(keyboardHook);
            LogMessage("Keyboard hook removed");
        }
        
        if (g_pFont) {
            g_pFont->Release();
            g_pFont = NULL;
        }
        if (g_pLine) {
            g_pLine->Release();
            g_pLine = NULL;
        }
        if (g_pBlurTex) {
            g_pBlurTex->Release();
            g_pBlurTex = NULL;
        }
        if (g_pSprite) {
            g_pSprite->Release();
            g_pSprite = NULL;
        }
        
        LogMessage("D3D resources released");
        
        kiero::shutdown();
        LogMessage("Kiero shutdown complete");
        
        CleanupLogging();
    }
    
    return TRUE;
}

// Check if collectible is collected
bool IsCollectibleCollected(int type, int index) {
    switch (type) {
        case 0: // Horseshoe
            return (*(BYTE*)(HORSESHOE_FLAGS_ADDR + index / 8) & (1 << (index % 8))) != 0;
        case 1: // Spray Tag
            return (*(BYTE*)(SPRAY_TAG_FLAGS_ADDR + index / 8) & (1 << (index % 8))) != 0;
        case 2: // Oyster
            return (*(BYTE*)(OYSTER_FLAGS_ADDR + index / 8) & (1 << (index % 8))) != 0;
        case 3: // Snapshot
            return (*(BYTE*)(SNAPSHOT_FLAGS_ADDR + index / 8) & (1 << (index % 8))) != 0;
        default: return false;
    }
}

// Get collected count
int GetCollectedCount(int type) {
    switch (type) {
        case 0: return *(int*)HORSESHOE_COUNT_ADDR;
        case 1: return *(int*)SPRAY_TAG_COUNT_ADDR;
        case 2: return *(int*)OYSTER_COUNT_ADDR;
        case 3: return *(int*)SNAPSHOT_COUNT_ADDR;
        default: return 0;
    }
}

// Get total count
int GetTotalCount(int type) {
    switch (type) {
        case 0: return 50;
        case 1: return 100;
        case 2: return 50;
        case 3: return 50;
        default: return 0;
    }
}
