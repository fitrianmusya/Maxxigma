// Maxxigma - Collectibles ESP & Mod Menu for GTA San Andreas (D3D9 / Kiero / SafetyHook / ImGui)
#include <windows.h>
#include <shlobj.h>
#include <d3d9.h>
#include <d3dx9.h>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <csignal>
#include <string>
#include <vector>

#include "kiero.h"
#include "CollectiblesData.h"
#include "safetyhook.hpp"
#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"

#pragma comment(lib, "shell32.lib")

// ============================================================================
// Typedefs & Hooks
// ============================================================================
typedef HRESULT(__stdcall* EndScene_t)(LPDIRECT3DDEVICE9);
typedef HRESULT(__stdcall* Reset_t)(LPDIRECT3DDEVICE9, D3DPRESENT_PARAMETERS*);
typedef BOOL(WINAPI* SetCursorPos_t)(int, int);
typedef BOOL(WINAPI* ClipCursor_t)(const RECT*);
typedef bool(__cdecl* ProcessLineOfSight_t)(const void*, const void*, void*, void*&, bool, bool, bool, bool, bool, bool, bool, bool);

struct ColPoint {
    float point[3];
    float pad;
    float normal[3];
    char rest[0x2C - 0x1C];
};
typedef int(__cdecl* ProcessColModels_t)(const void*, void*, const void*, void*, ColPoint*, ColPoint*, float*, bool);
typedef void(__thiscall* UpdateMouse_t)(void*);

static EndScene_t oEndScene = nullptr;
static Reset_t oReset = nullptr;
static SetCursorPos_t oSetCursorPos = nullptr;
static ClipCursor_t oClipCursor = nullptr;
static ProcessLineOfSight_t oProcessLineOfSight = nullptr;
static ProcessColModels_t oProcessColModels = nullptr;
static UpdateMouse_t oUpdateMouse = nullptr;

static safetyhook::InlineHook oEndSceneHook;
static safetyhook::InlineHook oResetHook;
static safetyhook::InlineHook oSetCursorPosHook;
static safetyhook::InlineHook oClipCursorHook;
static safetyhook::InlineHook oProcessLineOfSightHook;
static safetyhook::InlineHook oProcessColModelsHook;
static safetyhook::InlineHook oUpdateMouseHook;

// ============================================================================
// GTA SA v1.0 Memory Addresses
// ============================================================================
static constexpr uintptr_t TIME_SCALE_ADDR       = 0xB7CB64;
static constexpr uintptr_t PLAYER_X_ADDR         = 0xB6F2E4;
static constexpr uintptr_t PLAYER_Y_ADDR         = 0xB6F2E8;
static constexpr uintptr_t PLAYER_Z_ADDR         = 0xB6F2EC;
static constexpr uintptr_t PLAYER_PED_PTR_ADDR   = 0xB6F5F0;
static constexpr uintptr_t PLAYER_VEH_PTR_ADDR   = 0xBA18FC;
static constexpr uintptr_t PED_POOL_PTR_ADDR     = 0xB74490;

static constexpr uintptr_t HORSESHOE_COUNT_ADDR  = 0xA4A708;
static constexpr uintptr_t HORSESHOE_FLAGS_ADDR  = 0xA4A6F0;
static constexpr uintptr_t SPRAY_TAG_COUNT_ADDR  = 0xA4A6F8;
static constexpr uintptr_t SPRAY_TAG_FLAGS_ADDR  = 0xA4A6E0;
static constexpr uintptr_t OYSTER_COUNT_ADDR     = 0xA4A718;
static constexpr uintptr_t OYSTER_FLAGS_ADDR     = 0xA4A700;
static constexpr uintptr_t SNAPSHOT_COUNT_ADDR   = 0xA4A728;
static constexpr uintptr_t SNAPSHOT_FLAGS_ADDR   = 0xA4A710;

static constexpr uintptr_t CALC_SCREEN_COORS_ADDR      = 0x70CE30;
static constexpr uintptr_t GET_BONE_POSITION_ADDR      = 0x5E4280;
static constexpr uintptr_t PROCESS_LINE_OF_SIGHT_ADDR  = 0x56BA00;
static constexpr uintptr_t PROCESS_COL_MODELS_ADDR     = 0x4185C0;
static constexpr uintptr_t UPDATE_MOUSE_ADDR           = 0x53F3C0;
static constexpr uintptr_t PC_TEMP_MOUSE_STATE_ADDR    = 0xB73404; // 3 contiguous CMouseControllerState (0x14 each)
static constexpr uintptr_t TIMER_MS_ADDR               = 0xB7CB84; // CTimer::m_snTimeInMilliseconds
static constexpr uintptr_t PED_WEAPONS_OFFSET          = 0x5A0;    // CPed::m_aWeapons[13]
static constexpr uintptr_t PED_ACTIVE_SLOT_OFFSET      = 0x718;    // CPed::m_nSelectedWepSlot
static constexpr uintptr_t PED_HEALTH_OFFSET           = 0x540;    // CPed::m_fHealth
static constexpr uintptr_t WEAPON_STRUCT_SIZE          = 0x1C;     // sizeof(CWeapon)
static constexpr uintptr_t WEAPON_NEXT_SHOT_OFFSET     = 0x10;     // CWeapon::m_nTimeForNextShot
static constexpr uintptr_t WEAPON_TYPE_OFFSET          = 0x0;      // CWeapon::m_nType
static constexpr uintptr_t GET_WEAPON_INFO_ADDR        = 0x743C60; // CWeaponInfo::GetWeaponInfo(eWeaponType, skill)
static constexpr uintptr_t WEPINFO_ANIM_LOOP_START     = 0x40;     // float
static constexpr uintptr_t WEPINFO_ANIM_LOOP_END       = 0x44;     // float
static constexpr uintptr_t WEPINFO_ANIM_LOOP_FIRE      = 0x48;     // float
static constexpr uintptr_t WEPINFO_ANIM_LOOP2_START    = 0x4C;     // float
static constexpr uintptr_t WEPINFO_ANIM_LOOP2_END      = 0x50;     // float
static constexpr uintptr_t WEPINFO_ANIM_LOOP2_FIRE     = 0x54;     // float

// ============================================================================
// Global State
// ============================================================================
static HMODULE g_hModule = nullptr;
static DWORD g_initThreadId = 0;
static std::atomic<bool> g_isUnloading{false};

static LPDIRECT3DDEVICE9 g_pd3dDevice = nullptr;
static LPDIRECT3DTEXTURE9 g_pBlurTex = nullptr;
static LPD3DXSPRITE g_pSprite = nullptr;
static int g_blurW = 0;
static int g_blurH = 0;
static float g_screenWidth = 640.0f;
static float g_screenHeight = 480.0f;
static HWND g_hWnd = nullptr;
static WNDPROC oWndProc = nullptr;
static bool g_imguiInitialized = false;

// Menu & Freeze State
static bool g_showMenu = false;
static bool g_menuFrozen = false;
static float g_savedTimeScale = 1.0f;

// Cheat & ESP State
static std::string g_cheatBuffer;
static bool g_espEnabled = false;
static bool g_horseshoesEnabled = false;
static bool g_sprayTagsEnabled = false;
static bool g_oystersEnabled = false;
static bool g_snapshotsEnabled = false;
static bool g_drawTracers = true;
static float g_espMaxDistance = 500.0f;

static bool g_npcEspEnabled = false;
static bool g_npcSkeletonEnabled = false;
static float g_npcMaxDistance = 50.0f;

static bool g_wallhackEnabled = false;
static bool g_noclipEnabled = false;
static bool g_noclipWasEnabled = false;
static bool g_bulletPenetrationEnabled = false;
static bool g_vehicleNoclipEnabled = false;
static bool g_vehicleHeightLock = false;
static float g_vehicleLockZ = 0.0f;
static bool g_rapidFireEnabled = false;
static float g_bulletSpeedMultiplier = 5.0f;
static bool g_magicBulletEnabled = false;
static bool g_drawMagicFov = true;
static float g_magicBulletFov = 160.0f;
static float g_magicBulletMaxDist = 100.0f;
static std::atomic<bool> g_magicTargetValid{false};
static float g_magicTargetX = 0.0f;
static float g_magicTargetY = 0.0f;
static float g_magicTargetZ = 0.0f;
static float g_magicTargetScreenX = 0.0f;
static float g_magicTargetScreenY = 0.0f;

static HHOOK g_keyboardHook = nullptr;

// Logging State
static FILE* g_logFile = nullptr;
static CRITICAL_SECTION g_logCS;
static bool g_logInitialized = false;
static char g_logFilePath[MAX_PATH] = {0};

// Forward Declarations
bool IsCollectibleCollected(int type, int index);
int GetCollectedCount(int type);
void SetMenuOpen(bool open);
void ToggleModMenu();

// ============================================================================
// Logging (Initialized outside DllMain; no per-frame spam)
// ============================================================================
static void GetLogFilePath(char* buffer, size_t bufferSize) {
    char docsPath[MAX_PATH] = {0};
    if (SUCCEEDED(SHGetFolderPathA(nullptr, CSIDL_PERSONAL, nullptr, 0, docsPath))) {
        CreateDirectoryA(docsPath, nullptr);
        snprintf(buffer, bufferSize, "%s\\Maxxigma.log", docsPath);
        return;
    }

    if (g_hModule && GetModuleFileNameA(g_hModule, buffer, static_cast<DWORD>(bufferSize))) {
        char* lastSlash = strrchr(buffer, '\\');
        if (lastSlash) {
            *(lastSlash + 1) = '\0';
            strncat(buffer, "Maxxigma.log", bufferSize - strlen(buffer) - 1);
            return;
        }
    }

    char tempPath[MAX_PATH] = {0};
    if (GetTempPathA(MAX_PATH, tempPath)) {
        snprintf(buffer, bufferSize, "%sMaxxigma.log", tempPath);
        return;
    }

    snprintf(buffer, bufferSize, "Maxxigma.log");
}

static void InitLogging() {
    if (g_logInitialized) return;

    InitializeCriticalSection(&g_logCS);
    GetLogFilePath(g_logFilePath, sizeof(g_logFilePath));

    g_logFile = fopen(g_logFilePath, "a");
    if (!g_logFile) {
        char tempPath[MAX_PATH] = {0};
        if (GetTempPathA(MAX_PATH, tempPath)) {
            snprintf(g_logFilePath, sizeof(g_logFilePath), "%sMaxxigma.log", tempPath);
            g_logFile = fopen(g_logFilePath, "a");
        }
    }

    g_logInitialized = true;
    if (g_logFile) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        fprintf(g_logFile, "\n========================================\n");
        fprintf(g_logFile, "Session started: %04d-%02d-%02d %02d:%02d:%02d\n",
                st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        fprintf(g_logFile, "Log file: %s\n", g_logFilePath);
        fprintf(g_logFile, "========================================\n");
        fflush(g_logFile);
    }
}

static void CleanupLogging() {
    if (!g_logInitialized) return;

    EnterCriticalSection(&g_logCS);
    if (g_logFile) {
        fprintf(g_logFile, "========================================\n");
        fprintf(g_logFile, "Session ended\n");
        fprintf(g_logFile, "========================================\n\n");
        fflush(g_logFile);
        fclose(g_logFile);
        g_logFile = nullptr;
    }
    LeaveCriticalSection(&g_logCS);
    DeleteCriticalSection(&g_logCS);
    g_logInitialized = false;
}

static void LogMessage(const char* msg, bool flushNow = false) {
    if (!g_logInitialized || !g_logFile || !msg) return;

    EnterCriticalSection(&g_logCS);
    if (g_logFile) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        fprintf(g_logFile, "[%02d:%02d:%02d.%03d] %s\n",
                st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, msg);
        if (flushNow) fflush(g_logFile);
    }
    LeaveCriticalSection(&g_logCS);
}

static void LogMessageF(const char* format, ...) {
    if (!g_logInitialized || !g_logFile) return;

    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    LogMessage(buffer, true);
}

// ============================================================================
// Helpers & Game Memory
// ============================================================================
struct Collectible {
    float x, y, z;
    std::string name;
    int type;   // 0=horseshoe, 1=spray, 2=oyster, 3=snapshot
    int index;  // 0-based index for collected-flag lookup
};

static std::vector<Collectible> g_collectibles;

static inline bool IsGameFocused() {
    return g_hWnd && (GetForegroundWindow() == g_hWnd);
}

static bool GetPlayerPosition(float& x, float& y, float& z) {
    x = *reinterpret_cast<const float*>(PLAYER_X_ADDR);
    y = *reinterpret_cast<const float*>(PLAYER_Y_ADDR);
    z = *reinterpret_cast<const float*>(PLAYER_Z_ADDR);
    return true;
}

static inline float Distance3D(float x1, float y1, float z1, float x2, float y2, float z2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float dz = z2 - z1;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

struct RwV3d { float x, y, z; };
typedef bool(__cdecl* CalcScreenCoors_t)(const RwV3d&, RwV3d*, float*, float*, bool, bool);
static CalcScreenCoors_t pCalcScreenCoors = reinterpret_cast<CalcScreenCoors_t>(CALC_SCREEN_COORS_ADDR);

static bool WorldToScreen(float worldX, float worldY, float worldZ, float& screenX, float& screenY) {
    RwV3d pos = {worldX, worldY, worldZ};
    RwV3d screen = {0.0f, 0.0f, 0.0f};
    float w = 0.0f, h = 0.0f;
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

// ============================================================================
// Collectibles Memory Queries
// ============================================================================
bool IsCollectibleCollected(int type, int index) {
    uintptr_t baseAddr = 0;
    switch (type) {
        case 0: baseAddr = HORSESHOE_FLAGS_ADDR; break;
        case 1: baseAddr = SPRAY_TAG_FLAGS_ADDR; break;
        case 2: baseAddr = OYSTER_FLAGS_ADDR; break;
        case 3: baseAddr = SNAPSHOT_FLAGS_ADDR; break;
        default: return false;
    }
    return (*reinterpret_cast<const BYTE*>(baseAddr + index / 8) & (1 << (index % 8))) != 0;
}

int GetCollectedCount(int type) {
    switch (type) {
        case 0: return *reinterpret_cast<const int*>(HORSESHOE_COUNT_ADDR);
        case 1: return *reinterpret_cast<const int*>(SPRAY_TAG_COUNT_ADDR);
        case 2: return *reinterpret_cast<const int*>(OYSTER_COUNT_ADDR);
        case 3: return *reinterpret_cast<const int*>(SNAPSHOT_COUNT_ADDR);
        default: return 0;
    }
}

// ============================================================================
// Drawing Helpers (Unified ImGui BackgroundDrawList - single batched pass)
// ============================================================================
static inline void DrawTextShadowed(ImDrawList* dl, float x, float y, ImU32 color, const char* text) {
    dl->AddText(ImVec2(x + 1.0f, y + 1.0f), IM_COL32(0, 0, 0, 230), text);
    dl->AddText(ImVec2(x, y), color, text);
}

static void ReleaseD3DResources() {
    if (g_pBlurTex) {
        g_pBlurTex->Release();
        g_pBlurTex = nullptr;
    }
    if (g_pSprite) {
        g_pSprite->Release();
        g_pSprite = nullptr;
    }
    g_blurW = 0;
    g_blurH = 0;
}

// ============================================================================
// NPC / Ped ESP
// ============================================================================
struct CPool {
    void* objects;
    unsigned char* flags;
    int size;
    int count;
};

typedef void(__thiscall* GetBonePosition_t)(void*, RwV3d*, int, bool);
static GetBonePosition_t pGetBonePosition = reinterpret_cast<GetBonePosition_t>(GET_BONE_POSITION_ADDR);

static constexpr int BONE_ROOT        = 0;
static constexpr int BONE_PELVIS      = 1;
static constexpr int BONE_SPINE1      = 3;
static constexpr int BONE_UPPERTORSO  = 4;
static constexpr int BONE_NECK        = 5;
static constexpr int BONE_HEAD        = 8;
static constexpr int BONE_R_CLAVICLE  = 21;
static constexpr int BONE_R_UPPERARM  = 22;
static constexpr int BONE_R_FOREARM   = 23;
static constexpr int BONE_R_HAND      = 24;
static constexpr int BONE_L_CLAVICLE  = 31;
static constexpr int BONE_L_UPPERARM  = 32;
static constexpr int BONE_L_FOREARM   = 33;
static constexpr int BONE_L_HAND      = 34;
static constexpr int BONE_L_THIGH     = 41;
static constexpr int BONE_L_CALF      = 42;
static constexpr int BONE_L_FOOT      = 43;
static constexpr int BONE_R_THIGH     = 51;
static constexpr int BONE_R_CALF      = 52;
static constexpr int BONE_R_FOOT      = 53;

static constexpr int BONE_PAIRS[][2] = {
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

static bool GetPedBoneWorld(void* ped, int boneId, float& x, float& y, float& z) {
    if (!ped) return false;
    RwV3d out = {0.0f, 0.0f, 0.0f};
    pGetBonePosition(ped, &out, boneId, false);
    if (out.x == 0.0f && out.y == 0.0f && out.z == 0.0f) return false;
    x = out.x;
    y = out.y;
    z = out.z;
    return true;
}

static void RenderNPCs(ImDrawList* dl) {
    if (!g_npcEspEnabled || !dl) return;

    float playerX = 0.0f, playerY = 0.0f, playerZ = 0.0f;
    if (!GetPlayerPosition(playerX, playerY, playerZ)) return;

    uintptr_t playerPed = *reinterpret_cast<const uintptr_t*>(PLAYER_PED_PTR_ADDR);
    CPool* pedPool = *reinterpret_cast<CPool* const*>(PED_POOL_PTR_ADDR);
    if (!pedPool || !pedPool->objects || !pedPool->flags) return;
    if (pedPool->size <= 0 || pedPool->size > 10000) return;

    const ImU32 boneColor = IM_COL32(0, 255, 100, 255);
    const ImU32 textColor = IM_COL32(255, 80, 80, 255);

    int drawn = 0;
    for (int i = 0; i < pedPool->size; ++i) {
        if (pedPool->flags[i] & 0x80) continue;

        void* ped = reinterpret_cast<void*>(static_cast<char*>(pedPool->objects) + i * 0x7C4);
        if (!ped || reinterpret_cast<uintptr_t>(ped) == playerPed) continue;

        void* mat = *reinterpret_cast<void**>(static_cast<char*>(ped) + 0x14);
        float bx, by, bz;
        if (mat) {
            const float* ppos = reinterpret_cast<const float*>(static_cast<char*>(mat) + 0x30);
            bx = ppos[0]; by = ppos[1]; bz = ppos[2];
        } else {
            const float* ppos = reinterpret_cast<const float*>(static_cast<char*>(ped) + 0x4);
            bx = ppos[0]; by = ppos[1]; bz = ppos[2];
        }

        float dist = Distance3D(playerX, playerY, playerZ, bx, by, bz);
        if (dist > g_npcMaxDistance) continue;

        if (g_npcSkeletonEnabled) {
            for (const auto& pair : BONE_PAIRS) {
                float x1, y1, z1, x2, y2, z2;
                if (!GetPedBoneWorld(ped, pair[0], x1, y1, z1)) continue;
                if (!GetPedBoneWorld(ped, pair[1], x2, y2, z2)) continue;
                float sx1, sy1, sx2, sy2;
                if (!WorldToScreen(x1, y1, z1, sx1, sy1)) continue;
                if (!WorldToScreen(x2, y2, z2, sx2, sy2)) continue;
                dl->AddLine(ImVec2(sx1, sy1), ImVec2(sx2, sy2), boneColor, 1.5f);
            }
        }

        float sx, sy;
        if (WorldToScreen(bx, by, bz, sx, sy)) {
            char text[64];
            snprintf(text, sizeof(text), "NPC\n%.1fm", dist);
            DrawTextShadowed(dl, sx, sy, textColor, text);
            ++drawn;
        }
    }

    if (drawn > 0) {
        char countText[64];
        snprintf(countText, sizeof(countText), "NPCs: %d", drawn);
        DrawTextShadowed(dl, 10.0f, 50.0f, textColor, countText);
    }
}

// ============================================================================
// Magic Bullet (Silent Aim inside screen FOV circle)
// ============================================================================
static void UpdateMagicBulletTarget() {
    if (!g_magicBulletEnabled) {
        g_magicTargetValid.store(false);
        return;
    }

    float playerX = 0.0f, playerY = 0.0f, playerZ = 0.0f;
    if (!GetPlayerPosition(playerX, playerY, playerZ)) {
        g_magicTargetValid.store(false);
        return;
    }

    uintptr_t playerPed = *reinterpret_cast<const uintptr_t*>(PLAYER_PED_PTR_ADDR);
    CPool* pedPool = *reinterpret_cast<CPool* const*>(PED_POOL_PTR_ADDR);
    if (!pedPool || !pedPool->objects || !pedPool->flags || pedPool->size <= 0 || pedPool->size > 10000) {
        g_magicTargetValid.store(false);
        return;
    }

    const float cx = g_screenWidth * 0.5f;
    const float cy = g_screenHeight * 0.5f;
    float bestFovDist = g_magicBulletFov;
    bool found = false;
    float bestWX = 0.0f, bestWY = 0.0f, bestWZ = 0.0f;
    float bestSX = 0.0f, bestSY = 0.0f;

    for (int i = 0; i < pedPool->size; ++i) {
        if (pedPool->flags[i] & 0x80) continue;

        void* ped = reinterpret_cast<void*>(static_cast<char*>(pedPool->objects) + i * 0x7C4);
        if (!ped || reinterpret_cast<uintptr_t>(ped) == playerPed) continue;

        float health = *reinterpret_cast<const float*>(static_cast<char*>(ped) + PED_HEALTH_OFFSET);
        if (health <= 0.0f) continue;

        float hx = 0.0f, hy = 0.0f, hz = 0.0f;
        if (!GetPedBoneWorld(ped, BONE_HEAD, hx, hy, hz)) {
            void* mat = *reinterpret_cast<void**>(static_cast<char*>(ped) + 0x14);
            if (!mat) continue;
            const float* ppos = reinterpret_cast<const float*>(static_cast<char*>(mat) + 0x30);
            hx = ppos[0]; hy = ppos[1]; hz = ppos[2] + 0.6f;
        }

        float worldDist = Distance3D(playerX, playerY, playerZ, hx, hy, hz);
        if (worldDist > g_magicBulletMaxDist) continue;

        float sx = 0.0f, sy = 0.0f;
        if (!WorldToScreen(hx, hy, hz, sx, sy)) continue;

        float dx = sx - cx;
        float dy = sy - cy;
        float fovDist = std::sqrt(dx * dx + dy * dy);
        if (fovDist < bestFovDist) {
            bestFovDist = fovDist;
            bestWX = hx; bestWY = hy; bestWZ = hz;
            bestSX = sx; bestSY = sy;
            found = true;
        }
    }

    if (found) {
        g_magicTargetX = bestWX;
        g_magicTargetY = bestWY;
        g_magicTargetZ = bestWZ;
        g_magicTargetScreenX = bestSX;
        g_magicTargetScreenY = bestSY;
        g_magicTargetValid.store(true);
    } else {
        g_magicTargetValid.store(false);
    }
}

static void RenderMagicBulletOverlay(ImDrawList* dl) {
    if (!g_magicBulletEnabled || !g_drawMagicFov || !dl) return;

    const ImVec2 center(g_screenWidth * 0.5f, g_screenHeight * 0.5f);
    dl->AddCircle(center, g_magicBulletFov, IM_COL32(255, 255, 255, 110), 64, 1.2f);

    if (g_magicTargetValid.load()) {
        const ImVec2 targetPos(g_magicTargetScreenX, g_magicTargetScreenY);
        dl->AddCircleFilled(targetPos, 4.0f, IM_COL32(255, 60, 60, 230));
        dl->AddLine(center, targetPos, IM_COL32(255, 60, 60, 140), 1.0f);
    }
}

// ============================================================================
// Collectibles ESP
// ============================================================================
static void RenderESP(ImDrawList* dl) {
    if (!g_espEnabled || !dl) return;

    float playerX = 0.0f, playerY = 0.0f, playerZ = 0.0f;
    if (!GetPlayerPosition(playerX, playerY, playerZ)) return;

    char statusText[256];
    snprintf(statusText, sizeof(statusText),
             "ESP: ON | H:%s S:%s O:%s P:%s | Tags:%d/100 HS:%d/50 Oy:%d/50 Sn:%d/50",
             g_horseshoesEnabled ? "Y" : "N",
             g_sprayTagsEnabled ? "Y" : "N",
             g_oystersEnabled ? "Y" : "N",
             g_snapshotsEnabled ? "Y" : "N",
             GetCollectedCount(1),
             GetCollectedCount(0),
             GetCollectedCount(2),
             GetCollectedCount(3));
    DrawTextShadowed(dl, 10.0f, 10.0f, IM_COL32(0, 255, 0, 255), statusText);

    const float maxDist = g_wallhackEnabled ? 2000.0f : g_espMaxDistance;
    const ImVec2 screenCenter(g_screenWidth * 0.5f, g_screenHeight * 0.5f);

    int drawnCount = 0;
    for (const auto& col : g_collectibles) {
        bool shouldDraw = false;
        if (col.type == 0 && g_horseshoesEnabled) shouldDraw = true;
        else if (col.type == 1 && g_sprayTagsEnabled) shouldDraw = true;
        else if (col.type == 2 && g_oystersEnabled) shouldDraw = true;
        else if (col.type == 3 && g_snapshotsEnabled) shouldDraw = true;

        if (!shouldDraw) continue;
        if (IsCollectibleCollected(col.type, col.index)) continue;

        float dist = Distance3D(playerX, playerY, playerZ, col.x, col.y, col.z);
        if (dist > maxDist) continue;

        float screenX, screenY;
        if (WorldToScreen(col.x, col.y, col.z, screenX, screenY)) {
            ImU32 color = IM_COL32(255, 255, 255, 255);
            switch (col.type) {
                case 0: color = IM_COL32(255, 215, 0, 255); break;   // Gold (Horseshoes)
                case 1: color = IM_COL32(255, 0, 255, 255); break;   // Magenta (Spray Tags)
                case 2: color = IM_COL32(0, 191, 255, 255); break;   // Deep sky blue (Oysters)
                case 3: color = IM_COL32(0, 255, 0, 255); break;     // Green (Snapshots)
            }

            if (g_drawTracers) {
                dl->AddLine(screenCenter, ImVec2(screenX, screenY), color, 1.5f);
            }

            char text[128];
            snprintf(text, sizeof(text), "%s\n%.1fm", col.name.c_str(), dist);
            DrawTextShadowed(dl, screenX, screenY, color, text);
            ++drawnCount;
        }
    }

    if (drawnCount > 0) {
        char countText[64];
        snprintf(countText, sizeof(countText), "Nearby: %d", drawnCount);
        DrawTextShadowed(dl, 10.0f, 30.0f, IM_COL32(255, 255, 0, 255), countText);
    }
}

// ============================================================================
// Menu Freeze / Unfreeze (Fixes stuck time scale when closed via ImGui 'X')
// ============================================================================
static inline void ClearGameMouseState() {
    std::memset(reinterpret_cast<void*>(PC_TEMP_MOUSE_STATE_ADDR), 0, 0x14 * 3);
}

void SetMenuOpen(bool open) {
    if (g_showMenu == open) return;
    g_showMenu = open;

    if (g_showMenu) {
        float curScale = *reinterpret_cast<const float*>(TIME_SCALE_ADDR);
        g_savedTimeScale = (curScale > 0.0f) ? curScale : 1.0f;
        *reinterpret_cast<float*>(TIME_SCALE_ADDR) = 0.0f;
        g_menuFrozen = true;
        if (g_imguiInitialized) {
            ImGui::GetIO().MouseDrawCursor = true;
        }
        ClearGameMouseState();
        LogMessage("Mod menu opened (game frozen)", true);
    } else {
        if (g_menuFrozen) {
            *reinterpret_cast<float*>(TIME_SCALE_ADDR) = g_savedTimeScale;
            g_menuFrozen = false;
        }
        if (g_imguiInitialized) {
            ImGui::GetIO().MouseDrawCursor = false;
        }
        while (ShowCursor(FALSE) >= 0) {}
        ClearGameMouseState();
        LogMessage("Mod menu closed (game resumed)", true);
    }
}

void ToggleModMenu() {
    SetMenuOpen(!g_showMenu);
}

// ============================================================================
// D3D9 Hooks
// ============================================================================
static void ApplyMenuStyle() {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 6.0f;
    style.FrameRounding = 4.0f;
    style.TabRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.WindowPadding = ImVec2(12.0f, 10.0f);
    style.ItemSpacing = ImVec2(10.0f, 8.0f);
}

static void RenderMenu() {
    bool menuOpen = g_showMenu;
    ImGui::SetNextWindowSize(ImVec2(480.0f, 340.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Maxxigma ESP Menu", &menuOpen, ImGuiWindowFlags_NoCollapse);

    if (ImGui::BeginTabBar("MaxxigmaTabs", ImGuiTabBarFlags_None)) {
        if (ImGui::BeginTabItem("ESP")) {
            ImGui::Checkbox("ESP Enabled", &g_espEnabled);
            ImGui::SameLine(210.0f);
            ImGui::Checkbox("Tracer Lines", &g_drawTracers);

            ImGui::Separator();

            if (ImGui::BeginTable("CollectibleGrid", 2, ImGuiTableFlags_None)) {
                ImGui::TableNextColumn();
                char hsLabel[48];
                snprintf(hsLabel, sizeof(hsLabel), "Horseshoes (%d/50)##horseshoes", GetCollectedCount(0));
                ImGui::Checkbox(hsLabel, &g_horseshoesEnabled);

                ImGui::TableNextColumn();
                char spLabel[48];
                snprintf(spLabel, sizeof(spLabel), "Spray Tags (%d/100)##spraytags", GetCollectedCount(1));
                ImGui::Checkbox(spLabel, &g_sprayTagsEnabled);

                ImGui::TableNextColumn();
                char oyLabel[48];
                snprintf(oyLabel, sizeof(oyLabel), "Oysters (%d/50)##oysters", GetCollectedCount(2));
                ImGui::Checkbox(oyLabel, &g_oystersEnabled);

                ImGui::TableNextColumn();
                char snLabel[48];
                snprintf(snLabel, sizeof(snLabel), "Snapshots (%d/50)##snapshots", GetCollectedCount(3));
                ImGui::Checkbox(snLabel, &g_snapshotsEnabled);

                ImGui::EndTable();
            }

            ImGui::Spacing();
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::SliderFloat("##EspMaxDist", &g_espMaxDistance, 50.0f, 2000.0f, "Max Distance: %.0f m");

            ImGui::Spacing();
            if (ImGui::Button("Enable All", ImVec2(120.0f, 0.0f))) {
                g_espEnabled = true;
                g_horseshoesEnabled = true;
                g_sprayTagsEnabled = true;
                g_oystersEnabled = true;
                g_snapshotsEnabled = true;
            }
            ImGui::SameLine();
            if (ImGui::Button("Disable All", ImVec2(120.0f, 0.0f))) {
                g_espEnabled = false;
                g_horseshoesEnabled = false;
                g_sprayTagsEnabled = false;
                g_oystersEnabled = false;
                g_snapshotsEnabled = false;
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::TextDisabled("NPC");
            ImGui::Checkbox("NPC ESP", &g_npcEspEnabled);
            ImGui::SameLine(210.0f);
            ImGui::Checkbox("NPC Skeleton", &g_npcSkeletonEnabled);
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::SliderFloat("##NpcMaxDist", &g_npcMaxDistance, 10.0f, 300.0f, "NPC Max Distance: %.0f m");

            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("HACKS")) {
            if (ImGui::BeginTable("HacksGrid", 2, ImGuiTableFlags_None)) {
                ImGui::TableNextColumn();
                ImGui::Checkbox("Wallhack (range)", &g_wallhackEnabled);
                ImGui::TableNextColumn();
                ImGui::Checkbox("Bullets through walls", &g_bulletPenetrationEnabled);

                ImGui::TableNextColumn();
                ImGui::Checkbox("Noclip (player)", &g_noclipEnabled);
                ImGui::TableNextColumn();
                ImGui::Checkbox("Vehicle Noclip (F7)", &g_vehicleNoclipEnabled);

                ImGui::TableNextColumn();
                ImGui::Checkbox("Vehicle Height Lock (F8)", &g_vehicleHeightLock);
                ImGui::EndTable();
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Checkbox("Rapid Fire / Fast Bullets", &g_rapidFireEnabled);
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::SliderFloat("##BulletSpeed", &g_bulletSpeedMultiplier, 1.0f, 10.0f, "Bullet Speed: %.1fx");

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Checkbox("Magic Bullet (Silent Aim)", &g_magicBulletEnabled);
            ImGui::SameLine(230.0f);
            ImGui::Checkbox("FOV Circle", &g_drawMagicFov);
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::SliderFloat("##MagicFov", &g_magicBulletFov, 40.0f, 400.0f, "Magic FOV: %.0f px");
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::SliderFloat("##MagicDist", &g_magicBulletMaxDist, 10.0f, 250.0f, "Magic Max Dist: %.0f m");

            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("CHEATS")) {
            ImGui::TextDisabled("Ketik kode cheat langsung di dalam game:");
            ImGui::Separator();
            if (ImGui::BeginTable("CheatList", 2, ImGuiTableFlags_None)) {
                ImGui::TableNextColumn();
                ImGui::BulletText("DRAW - Toggle ESP");
                ImGui::BulletText("ESPALL - Enable all");
                ImGui::BulletText("ESPOFF - Disable all");
                ImGui::BulletText("ESPNPC - NPC ESP");
                ImGui::BulletText("ESPSKEL - NPC Skeleton");

                ImGui::TableNextColumn();
                ImGui::BulletText("ESPHORSE - Horseshoes");
                ImGui::BulletText("ESPSPRAY - Spray Tags");
                ImGui::BulletText("ESPOYSTER - Oysters");
                ImGui::BulletText("ESPSNAP - Snapshots");
                ImGui::EndTable();
            }
            ImGui::Separator();
            ImGui::TextDisabled("Hotkeys: Insert / Ctrl+Shift+B (Menu) | Esc (Close)");
            ImGui::TextDisabled("F7 (Vehicle Noclip) | F8 (Vehicle Height Lock)");

            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::End();

    // Properly unfreeze game if user clicked the ImGui 'X' close button
    if (!menuOpen && g_showMenu) {
        SetMenuOpen(false);
    }
}

// ============================================================================
// Rapid Fire (scales CWeaponInfo anim loop + m_nTimeForNextShot)
// ============================================================================
typedef void*(__cdecl* GetWeaponInfo_t)(int, unsigned char);
static GetWeaponInfo_t pGetWeaponInfo = reinterpret_cast<GetWeaponInfo_t>(GET_WEAPON_INFO_ADDR);

struct SavedWeaponAnim {
    void* info = nullptr;
    float start1 = 0.0f, end1 = 0.0f, fire1 = 0.0f;
    float start2 = 0.0f, end2 = 0.0f, fire2 = 0.0f;
};

static int g_rfActiveWeaponType = -1;
static float g_rfAppliedMult = 1.0f;
static SavedWeaponAnim g_rfSaved[3];

static void RestoreRapidFireWeapon() {
    if (g_rfActiveWeaponType < 0) return;
    for (int skill = 0; skill < 3; ++skill) {
        if (!g_rfSaved[skill].info) continue;
        uint8_t* p = static_cast<uint8_t*>(g_rfSaved[skill].info);
        *reinterpret_cast<float*>(p + WEPINFO_ANIM_LOOP_START)  = g_rfSaved[skill].start1;
        *reinterpret_cast<float*>(p + WEPINFO_ANIM_LOOP_END)    = g_rfSaved[skill].end1;
        *reinterpret_cast<float*>(p + WEPINFO_ANIM_LOOP_FIRE)   = g_rfSaved[skill].fire1;
        *reinterpret_cast<float*>(p + WEPINFO_ANIM_LOOP2_START) = g_rfSaved[skill].start2;
        *reinterpret_cast<float*>(p + WEPINFO_ANIM_LOOP2_END)   = g_rfSaved[skill].end2;
        *reinterpret_cast<float*>(p + WEPINFO_ANIM_LOOP2_FIRE)  = g_rfSaved[skill].fire2;
        g_rfSaved[skill].info = nullptr;
    }
    g_rfActiveWeaponType = -1;
    g_rfAppliedMult = 1.0f;
}

static void ApplyRapidFireWeapon(int weaponType, float mult) {
    // Only firearm/projectile IDs (colt45=22 .. minigun=38)
    if (weaponType < 22 || weaponType > 38 || mult <= 1.0f) {
        RestoreRapidFireWeapon();
        return;
    }

    if (g_rfActiveWeaponType == weaponType && std::fabs(g_rfAppliedMult - mult) < 0.01f) {
        return;
    }

    if (g_rfActiveWeaponType != weaponType) {
        RestoreRapidFireWeapon();
        for (int skill = 0; skill < 3; ++skill) {
            void* info = pGetWeaponInfo(weaponType, static_cast<unsigned char>(skill));
            if (!info) continue;
            uint8_t* p = static_cast<uint8_t*>(info);
            g_rfSaved[skill].info   = info;
            g_rfSaved[skill].start1 = *reinterpret_cast<const float*>(p + WEPINFO_ANIM_LOOP_START);
            g_rfSaved[skill].end1   = *reinterpret_cast<const float*>(p + WEPINFO_ANIM_LOOP_END);
            g_rfSaved[skill].fire1  = *reinterpret_cast<const float*>(p + WEPINFO_ANIM_LOOP_FIRE);
            g_rfSaved[skill].start2 = *reinterpret_cast<const float*>(p + WEPINFO_ANIM_LOOP2_START);
            g_rfSaved[skill].end2   = *reinterpret_cast<const float*>(p + WEPINFO_ANIM_LOOP2_END);
            g_rfSaved[skill].fire2  = *reinterpret_cast<const float*>(p + WEPINFO_ANIM_LOOP2_FIRE);
        }
        g_rfActiveWeaponType = weaponType;
    }

    for (int skill = 0; skill < 3; ++skill) {
        if (!g_rfSaved[skill].info) continue;
        uint8_t* p = static_cast<uint8_t*>(g_rfSaved[skill].info);

        float s1 = g_rfSaved[skill].start1, e1 = g_rfSaved[skill].end1, f1 = g_rfSaved[skill].fire1;
        if (e1 > s1 && s1 >= 0.0f && e1 < 10.0f && f1 >= s1 && f1 <= e1) {
            *reinterpret_cast<float*>(p + WEPINFO_ANIM_LOOP_END)  = s1 + (e1 - s1) / mult;
            *reinterpret_cast<float*>(p + WEPINFO_ANIM_LOOP_FIRE) = s1 + (f1 - s1) / mult;
        }

        float s2 = g_rfSaved[skill].start2, e2 = g_rfSaved[skill].end2, f2 = g_rfSaved[skill].fire2;
        if (e2 > s2 && s2 >= 0.0f && e2 < 10.0f && f2 >= s2 && f2 <= e2) {
            *reinterpret_cast<float*>(p + WEPINFO_ANIM_LOOP2_END)  = s2 + (e2 - s2) / mult;
            *reinterpret_cast<float*>(p + WEPINFO_ANIM_LOOP2_FIRE) = s2 + (f2 - s2) / mult;
        }
    }

    g_rfAppliedMult = mult;
}

HRESULT __stdcall hkReset(LPDIRECT3DDEVICE9 pDevice, D3DPRESENT_PARAMETERS* pPresentationParameters) {
    ReleaseD3DResources();
    if (g_imguiInitialized) {
        ImGui_ImplDX9_InvalidateDeviceObjects();
    }

    HRESULT hr = oReset ? oReset(pDevice, pPresentationParameters) : D3D_OK;

    if (SUCCEEDED(hr)) {
        if (!g_pSprite) {
            D3DXCreateSprite(pDevice, &g_pSprite);
        }
        if (g_imguiInitialized) {
            ImGui_ImplDX9_CreateDeviceObjects();
        }
        LogMessage("D3D9 Reset handled successfully", true);
    }
    return hr;
}

HRESULT __stdcall hkEndScene(LPDIRECT3DDEVICE9 pDevice) {
    if (g_isUnloading.load()) {
        return oEndScene(pDevice);
    }

    if (!g_pd3dDevice) {
        g_pd3dDevice = pDevice;
        D3DXCreateSprite(pDevice, &g_pSprite);
        LogMessage("D3D9 resources initialized", true);
    }

    if (!g_imguiInitialized && g_hWnd) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.MouseDrawCursor = false;
        ApplyMenuStyle();
        ImGui_ImplWin32_Init(g_hWnd);
        ImGui_ImplDX9_Init(pDevice);
        g_imguiInitialized = true;
        LogMessage("ImGui initialized", true);
    }

    D3DVIEWPORT9 vp;
    if (SUCCEEDED(pDevice->GetViewport(&vp)) && vp.Width > 0 && vp.Height > 0) {
        g_screenWidth = static_cast<float>(vp.Width);
        g_screenHeight = static_cast<float>(vp.Height);
    }

    // Single source of truth for Ctrl+Shift+B hotkey (only when game is focused)
    if (IsGameFocused()) {
        static bool hotkeyPrev = false;
        bool hotkeyNow = (GetAsyncKeyState('B') & 0x8000) &&
                         (GetAsyncKeyState(VK_CONTROL) & 0x8000) &&
                         (GetAsyncKeyState(VK_SHIFT) & 0x8000);
        if (hotkeyNow && !hotkeyPrev) {
            ToggleModMenu();
        }
        hotkeyPrev = hotkeyNow;
    }

    // Keep cursor unlocked while menu is open
    if (g_showMenu) {
        if (oClipCursor) oClipCursor(nullptr); else ClipCursor(nullptr);
        while (ShowCursor(TRUE) < 0) {}
        SetCursor(LoadCursor(nullptr, IDC_ARROW));
    }

    // Apply player noclip toggle (restore flags only once on OFF transition)
    {
        uintptr_t player = *reinterpret_cast<const uintptr_t*>(PLAYER_PED_PTR_ADDR);
        if (player) {
            BYTE* movFlags = reinterpret_cast<BYTE*>(player + 0x40);
            BYTE* entFlags = reinterpret_cast<BYTE*>(player + 0x1C);
            if (g_noclipEnabled) {
                movFlags[0] &= static_cast<BYTE>(~0x08); // collidable off
                movFlags[0] |= 0x04;                     // disable collision force
                entFlags[0] &= static_cast<BYTE>(~0x02); // collision detection off
                g_noclipWasEnabled = true;
            } else if (g_noclipWasEnabled) {
                movFlags[0] |= 0x08;
                movFlags[0] &= static_cast<BYTE>(~0x04);
                entFlags[0] |= 0x02;
                g_noclipWasEnabled = false;
            }
        }
    }

    // Rapid Fire / Fast Bullet Speed (patches active weapon's CWeaponInfo anim loop + shot cooldown)
    {
        static uint32_t s_lastScaledShot = 0;
        static uint8_t s_lastSlot = 255;
        if (g_rapidFireEnabled && g_bulletSpeedMultiplier > 1.0f) {
            uintptr_t player = *reinterpret_cast<const uintptr_t*>(PLAYER_PED_PTR_ADDR);
            if (player) {
                uint8_t slot = *reinterpret_cast<const uint8_t*>(player + PED_ACTIVE_SLOT_OFFSET);
                if (slot < 13) {
                    uintptr_t wep = player + PED_WEAPONS_OFFSET + static_cast<uintptr_t>(slot) * WEAPON_STRUCT_SIZE;
                    int weaponType = *reinterpret_cast<const int*>(wep + WEAPON_TYPE_OFFSET);
                    ApplyRapidFireWeapon(weaponType, g_bulletSpeedMultiplier);

                    if (!g_showMenu) {
                        uint32_t nowMs = *reinterpret_cast<const uint32_t*>(TIMER_MS_ADDR);
                        uint32_t* nextShot = reinterpret_cast<uint32_t*>(wep + WEAPON_NEXT_SHOT_OFFSET);
                        if (*nextShot > nowMs && (*nextShot - nowMs) < 5000 &&
                            (*nextShot != s_lastScaledShot || slot != s_lastSlot)) {
                            uint32_t remaining = *nextShot - nowMs;
                            uint32_t scaled = static_cast<uint32_t>(static_cast<float>(remaining) / g_bulletSpeedMultiplier);
                            *nextShot = nowMs + scaled;
                            s_lastScaledShot = *nextShot;
                            s_lastSlot = slot;
                        }
                    }
                } else {
                    RestoreRapidFireWeapon();
                }
            }
        } else {
            RestoreRapidFireWeapon();
            s_lastScaledShot = 0;
            s_lastSlot = 255;
        }
    }

    // Vehicle height lock (F8, only when game is focused)
    {
        uintptr_t veh = *reinterpret_cast<const uintptr_t*>(PLAYER_VEH_PTR_ADDR);
        uintptr_t m = veh ? *reinterpret_cast<const uintptr_t*>(veh + 0x14) : 0;
        if (!m) {
            g_vehicleHeightLock = false;
        } else {
            float& z = *reinterpret_cast<float*>(m + 0x38);
            float& vz = *reinterpret_cast<float*>(veh + 0x4C);
            if (IsGameFocused()) {
                static bool f8Prev = false;
                bool f8Now = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
                if (f8Now && !f8Prev) {
                    g_vehicleHeightLock = !g_vehicleHeightLock;
                    g_vehicleLockZ = z;
                }
                f8Prev = f8Now;
            }
            if (g_vehicleHeightLock && z < g_vehicleLockZ) {
                z = g_vehicleLockZ;
                if (vz < 0.0f) vz = 0.0f;
            }
        }
    }

    // Background blur while menu is open
    if (g_showMenu && g_pSprite) {
        int bw = static_cast<int>(g_screenWidth / 4.0f);
        int bh = static_cast<int>(g_screenHeight / 4.0f);
        if (bw < 64) bw = 64;
        if (bh < 64) bh = 64;
        if (!g_pBlurTex || g_blurW != bw || g_blurH != bh) {
            if (g_pBlurTex) { g_pBlurTex->Release(); g_pBlurTex = nullptr; }
            if (SUCCEEDED(D3DXCreateTexture(pDevice, bw, bh, 1, D3DUSAGE_RENDERTARGET,
                                            D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &g_pBlurTex))) {
                g_blurW = bw;
                g_blurH = bh;
            }
        }
        if (g_pBlurTex) {
            IDirect3DSurface9* pBack = nullptr;
            IDirect3DSurface9* pSurf = nullptr;
            if (SUCCEEDED(pDevice->GetRenderTarget(0, &pBack)) &&
                SUCCEEDED(g_pBlurTex->GetSurfaceLevel(0, &pSurf))) {
                pDevice->StretchRect(pBack, nullptr, pSurf, nullptr, D3DTEXF_LINEAR);
            }
            if (pBack) pBack->Release();
            if (pSurf) pSurf->Release();

            D3DXMATRIX matScale;
            D3DXMatrixScaling(&matScale, g_screenWidth / static_cast<float>(bw), g_screenHeight / static_cast<float>(bh), 1.0f);
            g_pSprite->SetTransform(&matScale);
            g_pSprite->Begin(D3DXSPRITE_ALPHABLEND);
            D3DXVECTOR3 pos(0.0f, 0.0f, 0.0f);
            g_pSprite->Draw(g_pBlurTex, nullptr, nullptr, &pos, D3DCOLOR_ARGB(230, 255, 255, 255));
            g_pSprite->End();
            D3DXMATRIX ident;
            D3DXMatrixIdentity(&ident);
            g_pSprite->SetTransform(&ident);
        }
    }

    UpdateMagicBulletTarget();

    // Only run ImGui frame when something actually needs rendering
    const bool needRender = g_showMenu || g_espEnabled || g_npcEspEnabled || (g_magicBulletEnabled && g_drawMagicFov);
    if (g_imguiInitialized && needRender) {
        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        ImDrawList* bg = ImGui::GetBackgroundDrawList();
        RenderESP(bg);
        RenderNPCs(bg);
        RenderMagicBulletOverlay(bg);

        if (g_showMenu) {
            bg->AddRectFilled(ImVec2(0.0f, 0.0f), ImVec2(g_screenWidth, g_screenHeight), IM_COL32(0, 0, 0, 120));

            RenderMenu();
        }

        ImGui::EndFrame();
        ImGui::Render();
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
    }

    return oEndScene(pDevice);
}

// ============================================================================
// Cheat Codes
// ============================================================================
static void ProcessCheat(const char* cheat) {
    LogMessageF("Cheat detected: %s", cheat);

    if (strcmp(cheat, "DRAW") == 0) {
        g_espEnabled = !g_espEnabled;
    } else if (strcmp(cheat, "ESPHORSE") == 0) {
        g_espEnabled = true;
        g_horseshoesEnabled = !g_horseshoesEnabled;
    } else if (strcmp(cheat, "ESPSPRAY") == 0) {
        g_espEnabled = true;
        g_sprayTagsEnabled = !g_sprayTagsEnabled;
    } else if (strcmp(cheat, "ESPOYSTER") == 0) {
        g_espEnabled = true;
        g_oystersEnabled = !g_oystersEnabled;
    } else if (strcmp(cheat, "ESPSNAP") == 0) {
        g_espEnabled = true;
        g_snapshotsEnabled = !g_snapshotsEnabled;
    } else if (strcmp(cheat, "ESPNPC") == 0) {
        g_npcEspEnabled = !g_npcEspEnabled;
    } else if (strcmp(cheat, "ESPSKEL") == 0) {
        g_npcSkeletonEnabled = !g_npcSkeletonEnabled;
    } else if (strcmp(cheat, "ESPALL") == 0) {
        g_espEnabled = true;
        g_horseshoesEnabled = true;
        g_sprayTagsEnabled = true;
        g_oystersEnabled = true;
        g_snapshotsEnabled = true;
    } else if (strcmp(cheat, "ESPOFF") == 0) {
        g_espEnabled = false;
        g_horseshoesEnabled = false;
        g_sprayTagsEnabled = false;
        g_oystersEnabled = false;
        g_snapshotsEnabled = false;
    }
}

static void CheckCheats() {
    std::string upper = g_cheatBuffer;
    for (auto& ch : upper) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }

    static const char* const kCheats[] = {
        "DRAW", "ESPHORSE", "ESPSPRAY", "ESPOYSTER", "ESPSNAP",
        "ESPALL", "ESPOFF", "ESPNPC", "ESPSKEL"
    };

    for (const char* code : kCheats) {
        size_t len = strlen(code);
        if (upper.length() >= len && upper.compare(upper.length() - len, len, code) == 0) {
            ProcessCheat(code);
            g_cheatBuffer.clear();
            return;
        }
    }
}

// ============================================================================
// Game Function & Input Hooks
// ============================================================================
BOOL WINAPI hkSetCursorPos(int x, int y) {
    if (g_showMenu) return TRUE;
    return oSetCursorPos ? oSetCursorPos(x, y) : FALSE;
}

BOOL WINAPI hkClipCursor(const RECT* lpRect) {
    if (g_showMenu) return TRUE;
    return oClipCursor ? oClipCursor(lpRect) : FALSE;
}

// Hook CPad::UpdateMouse (0x53F3C0) so GTA SA stops reading mouse/spinning camera while menu is open
static void __fastcall hkUpdateMouse(void* self, void* /*edx*/) {
    if (g_showMenu) {
        ClearGameMouseState();
        return;
    }
    if (oUpdateMouse) {
        oUpdateMouse(self);
    }
}

bool __cdecl hkProcessLineOfSight(
    const void* origin, const void* target, void* outColPoint, void*& outEntity,
    bool buildings, bool vehicles, bool peds, bool objects, bool dummies,
    bool doSeeThroughCheck, bool doCameraIgnoreCheck, bool doShootThroughCheck)
{
    if (g_bulletPenetrationEnabled) {
        buildings = false;
        objects = false;
        dummies = false;
        doShootThroughCheck = true;
    }

    RwV3d redirectedTarget = {0.0f, 0.0f, 0.0f};
    const void* finalTarget = target;

    if (g_magicBulletEnabled && g_magicTargetValid.load() && peds && origin && target && !g_showMenu) {
        const auto* orig = reinterpret_cast<const RwV3d*>(origin);
        const auto* targ = reinterpret_cast<const RwV3d*>(target);
        float px = 0.0f, py = 0.0f, pz = 0.0f;
        if (GetPlayerPosition(px, py, pz)) {
            float originDist = Distance3D(orig->x, orig->y, orig->z, px, py, pz);
            float rayLen = Distance3D(orig->x, orig->y, orig->z, targ->x, targ->y, targ->z);
            if (originDist < 12.0f && rayLen > 2.0f) {
                redirectedTarget.x = g_magicTargetX;
                redirectedTarget.y = g_magicTargetY;
                redirectedTarget.z = g_magicTargetZ;
                finalTarget = &redirectedTarget;
            }
        }
    }

    if (oProcessLineOfSight) {
        return oProcessLineOfSight(origin, finalTarget, outColPoint, outEntity,
                                   buildings, vehicles, peds, objects, dummies,
                                   doSeeThroughCheck, doCameraIgnoreCheck, doShootThroughCheck);
    }
    return false;
}

int __cdecl hkProcessColModels(
    const void* matA, void* colA, const void* matB, void* colB,
    ColPoint* spheres, ColPoint* lines, float* dists, bool flag)
{
    int n = oProcessColModels ? oProcessColModels(matA, colA, matB, colB, spheres, lines, dists, flag) : 0;

    uintptr_t veh = *reinterpret_cast<const uintptr_t*>(PLAYER_VEH_PTR_ADDR);
    if (!g_vehicleNoclipEnabled || !veh) return n;

    const void* vm = *reinterpret_cast<const void* const*>(veh + 0x14);
    if (matA != vm && matB != vm) return n;

    int kept = 0;
    for (int i = 0; i < n; ++i) {
        if (std::fabs(spheres[i].normal[2]) > 0.6f) {
            spheres[kept++] = spheres[i];
        }
    }
    return kept;
}

// Low-level keyboard hook (strictly gated to GTA SA window focus)
static LRESULT CALLBACK KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION && wParam == WM_KEYDOWN && IsGameFocused()) {
        auto* kbd = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);

        if (kbd->vkCode == VK_F7) {
            g_vehicleNoclipEnabled = !g_vehicleNoclipEnabled;
            LogMessage(g_vehicleNoclipEnabled ? "Vehicle Noclip: ON" : "Vehicle Noclip: OFF", true);
            return 1;
        }

        // Ignore cheat typing while mod menu is open
        if (!g_showMenu) {
            BYTE keyState[256] = {0};
            GetKeyboardState(keyState);

            char buffer[2] = {0};
            int result = ToAscii(kbd->vkCode, kbd->scanCode, keyState, reinterpret_cast<LPWORD>(buffer), 0);
            if (result == 1) {
                char c = buffer[0];
                if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
                    g_cheatBuffer += c;
                    if (g_cheatBuffer.length() > 20) {
                        g_cheatBuffer = g_cheatBuffer.substr(g_cheatBuffer.length() - 20);
                    }
                    CheckCheats();
                }
            }
        }
    }

    return CallNextHookEx(g_keyboardHook, nCode, wParam, lParam);
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (g_imguiInitialized) {
        ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam);
    }

    if (msg == WM_KEYDOWN && wParam == VK_INSERT) {
        ToggleModMenu();
        return 0;
    }

    if (g_showMenu) {
        if (msg == WM_KEYDOWN && wParam == VK_ESCAPE) {
            SetMenuOpen(false);
            return 0;
        }
        switch (msg) {
            case WM_MOUSEMOVE:
            case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
            case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
            case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK:
            case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
            case WM_KEYDOWN: case WM_KEYUP:
            case WM_SYSKEYDOWN: case WM_SYSKEYUP:
                return 0;
        }
    }

    return CallWindowProc(oWndProc, hwnd, msg, wParam, lParam);
}

// ============================================================================
// Crash Signal Handler
// ============================================================================
static void SignalHandler(int sig) {
    if (g_logFile) {
        fprintf(g_logFile, "\n!!! CRASH DETECTED - Signal %d !!!\n", sig);
        fflush(g_logFile);
    }
}

// ============================================================================
// Initialization Thread
// ============================================================================
static DWORD WINAPI InitThread(LPVOID) {
    g_initThreadId = GetCurrentThreadId();

    signal(SIGSEGV, SignalHandler);
    signal(SIGABRT, SignalHandler);
    signal(SIGILL, SignalHandler);
    signal(SIGFPE, SignalHandler);

    InitLogging();
    LogMessage("=== Maxxigma Initialized ===", true);
    LogMessage("Waiting 5 seconds for game to load...", true);

    Sleep(5000);
    if (g_isUnloading.load()) return 0;

    // Load all 250 collectibles
    g_collectibles.clear();
    g_collectibles.reserve(250);
    char nameBuf[64];
    for (int i = 0; i < 50; ++i) {
        snprintf(nameBuf, sizeof(nameBuf), "Horseshoe #%d", i + 1);
        g_collectibles.push_back({CollectiblesData::HORSESHOES[i][0], CollectiblesData::HORSESHOES[i][1], CollectiblesData::HORSESHOES[i][2], nameBuf, 0, i});
    }
    for (int i = 0; i < 100; ++i) {
        snprintf(nameBuf, sizeof(nameBuf), "Spray Tag #%d", i + 1);
        g_collectibles.push_back({CollectiblesData::SPRAY_TAGS[i][0], CollectiblesData::SPRAY_TAGS[i][1], CollectiblesData::SPRAY_TAGS[i][2], nameBuf, 1, i});
    }
    for (int i = 0; i < 50; ++i) {
        snprintf(nameBuf, sizeof(nameBuf), "Oyster #%d", i + 1);
        g_collectibles.push_back({CollectiblesData::OYSTERS[i][0], CollectiblesData::OYSTERS[i][1], CollectiblesData::OYSTERS[i][2], nameBuf, 2, i});
    }
    for (int i = 0; i < 50; ++i) {
        snprintf(nameBuf, sizeof(nameBuf), "Snapshot #%d", i + 1);
        g_collectibles.push_back({CollectiblesData::SNAPSHOTS[i][0], CollectiblesData::SNAPSHOTS[i][1], CollectiblesData::SNAPSHOTS[i][2], nameBuf, 3, i});
    }
    LogMessageF("Loaded %zu collectibles", g_collectibles.size());

    // Find game window
    static const char* const kTitles[] = {"GTA: San Andreas", "Grand Theft Auto: San Andreas", "GTA San Andreas", nullptr};
    for (int i = 0; kTitles[i]; ++i) {
        g_hWnd = FindWindowA(nullptr, kTitles[i]);
        if (g_hWnd) {
            LogMessageF("Found window: %s", kTitles[i]);
            break;
        }
    }
    if (!g_hWnd) {
        g_hWnd = GetForegroundWindow();
        LogMessage("Using foreground window as fallback", true);
    }
    if (g_hWnd) {
        oWndProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrA(g_hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WndProc)));
        LogMessage("WndProc hooked", true);
    }

    // Initialize Kiero (D3D9)
    auto kieroStatus = kiero::init(kiero::RenderType::D3D9);
    if (kieroStatus == kiero::Status::Success && kiero::getMethodsTable()) {
        void* resetAddr = reinterpret_cast<void*>(kiero::getMethodsTable()[16]);
        void* endSceneAddr = reinterpret_cast<void*>(kiero::getMethodsTable()[42]);

        if (resetAddr) {
            oResetHook = safetyhook::create_inline(resetAddr, reinterpret_cast<void*>(hkReset));
            oReset = reinterpret_cast<Reset_t>(oResetHook.original<void*>());
            LogMessageF("Reset hooked at 0x%p", resetAddr);
        }

        if (endSceneAddr) {
            oEndSceneHook = safetyhook::create_inline(endSceneAddr, reinterpret_cast<void*>(hkEndScene));
            oEndScene = reinterpret_cast<EndScene_t>(oEndSceneHook.original<void*>());
            LogMessageF("EndScene hooked at 0x%p", endSceneAddr);
        }

        g_keyboardHook = SetWindowsHookExA(WH_KEYBOARD_LL, KeyboardProc, GetModuleHandle(nullptr), 0);
        if (g_keyboardHook) {
            LogMessage("Keyboard hook installed", true);
        } else {
            LogMessageF("Failed to install keyboard hook (error %lu)", GetLastError());
        }

        HMODULE user32 = GetModuleHandleA("user32.dll");
        if (user32) {
            void* scp = reinterpret_cast<void*>(GetProcAddress(user32, "SetCursorPos"));
            void* cc = reinterpret_cast<void*>(GetProcAddress(user32, "ClipCursor"));
            if (scp) {
                oSetCursorPosHook = safetyhook::create_inline(scp, reinterpret_cast<void*>(hkSetCursorPos));
                oSetCursorPos = reinterpret_cast<SetCursorPos_t>(oSetCursorPosHook.original<void*>());
            }
            if (cc) {
                oClipCursorHook = safetyhook::create_inline(cc, reinterpret_cast<void*>(hkClipCursor));
                oClipCursor = reinterpret_cast<ClipCursor_t>(oClipCursorHook.original<void*>());
            }
        }

        oProcessLineOfSightHook = safetyhook::create_inline(reinterpret_cast<void*>(PROCESS_LINE_OF_SIGHT_ADDR), reinterpret_cast<void*>(hkProcessLineOfSight));
        oProcessLineOfSight = reinterpret_cast<ProcessLineOfSight_t>(oProcessLineOfSightHook.original<void*>());

        oProcessColModelsHook = safetyhook::create_inline(reinterpret_cast<void*>(PROCESS_COL_MODELS_ADDR), reinterpret_cast<void*>(hkProcessColModels));
        oProcessColModels = reinterpret_cast<ProcessColModels_t>(oProcessColModelsHook.original<void*>());

        oUpdateMouseHook = safetyhook::create_inline(reinterpret_cast<void*>(UPDATE_MOUSE_ADDR), reinterpret_cast<void*>(hkUpdateMouse));
        oUpdateMouse = reinterpret_cast<UpdateMouse_t>(oUpdateMouseHook.original<void*>());
        LogMessage(oUpdateMouse ? "UpdateMouse hooked (camera lock ready)" : "UpdateMouse hook FAILED", true);

        LogMessage("All hooks installed successfully", true);
    } else {
        LogMessageF("CRITICAL: kiero::init failed with status %d", static_cast<int>(kieroStatus));
    }

    // Message pump required for WH_KEYBOARD_LL
    MSG msg;
    while (!g_isUnloading.load() && GetMessage(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}

// ============================================================================
// DLL Entry Point (Minimal work under loader lock)
// ============================================================================
BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_hModule = hModule;
        DisableThreadLibraryCalls(hModule);

        HANDLE hThread = CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr);
        if (hThread) {
            CloseHandle(hThread);
        }
    } else if (reason == DLL_PROCESS_DETACH) {
        g_isUnloading.store(true);
        RestoreRapidFireWeapon();

        if (g_initThreadId) {
            PostThreadMessageA(g_initThreadId, WM_QUIT, 0, 0);
        }

        if (g_menuFrozen) {
            *reinterpret_cast<float*>(TIME_SCALE_ADDR) = g_savedTimeScale;
            g_menuFrozen = false;
        }

        if (g_keyboardHook) {
            UnhookWindowsHookEx(g_keyboardHook);
            g_keyboardHook = nullptr;
        }

        if (g_hWnd && oWndProc) {
            SetWindowLongPtrA(g_hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(oWndProc));
            oWndProc = nullptr;
        }

        oUpdateMouseHook.reset();
        oProcessColModelsHook.reset();
        oProcessLineOfSightHook.reset();
        oClipCursorHook.reset();
        oSetCursorPosHook.reset();
        oEndSceneHook.reset();
        oResetHook.reset();

        if (g_imguiInitialized) {
            ImGui_ImplDX9_Shutdown();
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext();
            g_imguiInitialized = false;
        }

        ReleaseD3DResources();
        kiero::shutdown();
        CleanupLogging();
    }

    return TRUE;
}