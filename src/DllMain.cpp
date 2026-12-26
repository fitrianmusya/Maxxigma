// DllMain.cpp - Entry point for ASI plugin
#include <windows.h>
#include "CollectiblesESP_Standalone.h"
#include "CheatHandler.h"
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx9.h"
#include <d3d9.h>

// Global variables
static bool g_Initialized = false;
static LPDIRECT3DDEVICE9 g_pd3dDevice = nullptr;
static WNDPROC g_OriginalWndProc = nullptr;
static HWND g_hWnd = nullptr;
static FILE* g_LogFile = nullptr;

// Helper: Write to log file
void LogMessage(const char* format, ...) {
    if (!g_LogFile) {
        g_LogFile = fopen("CollectiblesESP.log", "a");
    }
    
    if (g_LogFile) {
        va_list args;
        va_start(args, format);
        
        // Get timestamp
        SYSTEMTIME st;
        GetLocalTime(&st);
        fprintf(g_LogFile, "[%02d:%02d:%02d] ", st.wHour, st.wMinute, st.wSecond);
        
        vfprintf(g_LogFile, format, args);
        fprintf(g_LogFile, "\n");
        fflush(g_LogFile);
        
        va_end(args);
    }
}

// Forward declarations
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Hotkey state
static bool g_F5Pressed = false;
static bool g_F6Pressed = false;

// Hook WndProc
LRESULT CALLBACK WndProcHook(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    // ImGui input handling
    if (g_Initialized) {
        ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam);
    }
    
    // Intercept keyboard for cheat codes
    if (uMsg == WM_CHAR) {
        char key = (char)wParam;
        
        // Only process letters A-Z (case insensitive)
        if ((key >= 'A' && key <= 'Z') || (key >= 'a' && key <= 'z')) {
            CheatHandler::Instance().ProcessKey(key);
        }
    }
    
    // Hotkeys (backup method if WM_CHAR doesn't work)
    if (uMsg == WM_KEYDOWN) {
        if (wParam == VK_F5 && !g_F5Pressed) {
            g_F5Pressed = true;
            CollectiblesESP::Instance().settings.showMenu = 
                !CollectiblesESP::Instance().settings.showMenu;
            
            char msg[64];
            sprintf(msg, "ESP Menu: %s", 
                CollectiblesESP::Instance().settings.showMenu ? "ON" : "OFF");
            MessageBoxA(NULL, msg, "ESP Menu", MB_OK | MB_ICONINFORMATION);
        }
        else if (wParam == VK_F6 && !g_F6Pressed) {
            g_F6Pressed = true;
            CollectiblesESP::Instance().settings.enabled = 
                !CollectiblesESP::Instance().settings.enabled;
            
            char msg[64];
            sprintf(msg, "ESP: %s", 
                CollectiblesESP::Instance().settings.enabled ? "ON" : "OFF");
            MessageBoxA(NULL, msg, "ESP Toggle", MB_OK | MB_ICONINFORMATION);
        }
    }
    else if (uMsg == WM_KEYUP) {
        if (wParam == VK_F5) g_F5Pressed = false;
        if (wParam == VK_F6) g_F6Pressed = false;
    }
    
    return CallWindowProc(g_OriginalWndProc, hWnd, uMsg, wParam, lParam);
}

// Hook D3D9 EndScene
typedef HRESULT(WINAPI* EndScene_t)(LPDIRECT3DDEVICE9);
EndScene_t oEndScene = nullptr;

HRESULT WINAPI hkEndScene(LPDIRECT3DDEVICE9 pDevice) {
    if (!g_Initialized) {
        // Initialize ImGui
        g_pd3dDevice = pDevice;
        
        D3DDEVICE_CREATION_PARAMETERS params;
        pDevice->GetCreationParameters(&params);
        g_hWnd = params.hFocusWindow;
        
        // Hook WndProc
        g_OriginalWndProc = (WNDPROC)SetWindowLongPtr(g_hWnd, GWLP_WNDPROC, (LONG_PTR)WndProcHook);
        
        // Setup ImGui
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        
        ImGui::StyleColorsDark();
        
        ImGui_ImplWin32_Init(g_hWnd);
        ImGui_ImplDX9_Init(pDevice);
        
        // Initialize ESP
        CollectiblesESP::Instance().Initialize();
        
        g_Initialized = true;
    }
    
    if (g_Initialized) {
        // Update ESP
        CollectiblesESP::Instance().Update();
        
        // Start ImGui frame
        ImGui_ImplDX9_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        
        // Render ESP
        CollectiblesESP::Instance().Render();
        
        // Render ImGui menu
        CollectiblesESP::Instance().RenderImGuiMenu();
        
        // End ImGui frame
        ImGui::EndFrame();
        ImGui::Render();
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
    }
    
    return oEndScene(pDevice);
}

// Hook D3D9 Reset
typedef HRESULT(WINAPI* Reset_t)(LPDIRECT3DDEVICE9, D3DPRESENT_PARAMETERS*);
Reset_t oReset = nullptr;

HRESULT WINAPI hkReset(LPDIRECT3DDEVICE9 pDevice, D3DPRESENT_PARAMETERS* pPresentationParameters) {
    if (g_Initialized) {
        ImGui_ImplDX9_InvalidateDeviceObjects();
    }
    
    HRESULT hr = oReset(pDevice, pPresentationParameters);
    
    if (g_Initialized) {
        ImGui_ImplDX9_CreateDeviceObjects();
    }
    
    return hr;
}

// Simple VMT hook helper
void** GetVTable(void* instance) {
    return *reinterpret_cast<void***>(instance);
}

void HookVTable(void** vtable, int index, void* hook, void** original) {
    DWORD oldProtect;
    VirtualProtect(&vtable[index], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProtect);
    *original = vtable[index];
    vtable[index] = hook;
    VirtualProtect(&vtable[index], sizeof(void*), oldProtect, &oldProtect);
}

// Keyboard hook callback (must be static function, not lambda)
static LRESULT CALLBACK KeyboardHookProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0) {
        KBDLLHOOKSTRUCT* pKeyboard = (KBDLLHOOKSTRUCT*)lParam;
        
        if (wParam == WM_KEYDOWN) {
            if (pKeyboard->vkCode == VK_F5 && !g_F5Pressed) {
                g_F5Pressed = true;
                CollectiblesESP::Instance().settings.showMenu = 
                    !CollectiblesESP::Instance().settings.showMenu;
                
                char msg[64];
                sprintf(msg, "ESP Menu: %s", 
                    CollectiblesESP::Instance().settings.showMenu ? "ON" : "OFF");
                MessageBoxA(NULL, msg, "ESP Menu", MB_OK | MB_ICONINFORMATION | MB_TOPMOST);
            }
            else if (pKeyboard->vkCode == VK_F6 && !g_F6Pressed) {
                g_F6Pressed = true;
                CollectiblesESP::Instance().settings.enabled = 
                    !CollectiblesESP::Instance().settings.enabled;
                
                char msg[64];
                sprintf(msg, "ESP: %s", 
                    CollectiblesESP::Instance().settings.enabled ? "ON" : "OFF");
                MessageBoxA(NULL, msg, "ESP Toggle", MB_OK | MB_ICONINFORMATION | MB_TOPMOST);
            }
        }
        else if (wParam == WM_KEYUP) {
            if (pKeyboard->vkCode == VK_F5) g_F5Pressed = false;
            if (pKeyboard->vkCode == VK_F6) g_F6Pressed = false;
        }
    }
    
    return CallNextHookEx(NULL, nCode, wParam, lParam);
}

// Thread for setup hooks
DWORD WINAPI InitThread(LPVOID lpParam) {
    // Wait for game fully load
    Sleep(5000);
    
    LogMessage("Init thread started");
    
    // Install keyboard hook
    HHOOK hKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, KeyboardHookProc, NULL, 0);
    
    if (hKeyboardHook) {
        LogMessage("Keyboard hook installed successfully");
    } else {
        LogMessage("Failed to install keyboard hook");
    }
    
    // Keep thread alive
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return 0;
}

// DLL Entry Point
BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        
        // Write to log file
        LogMessage("=== Collectibles ESP v2.0 ===");
        LogMessage("DLL_PROCESS_ATTACH called");
        LogMessage("Module handle: 0x%p", hModule);
        
        // Show MessageBox (will appear in foreground)
        MessageBoxA(NULL, 
            "Collectibles ESP v2.0 Loaded!\n\n"
            "=== CHEAT CODES ===\n"
            "DRAW = Toggle ESP On/Off\n"
            "ESPHORSE = Horseshoes Only\n"
            "ESPTAGS = Spray Tags Only\n"
            "ESPOYSTER = Oysters Only\n"
            "ESPSNAP = Snapshots Only\n"
            "ESPALL = Enable All Types\n"
            "ESPOFF = Disable All\n"
            "ESPMENU = Toggle Menu\n\n"
            "Type cheats like normal GTA cheats!\n"
            "(F5/F6 also works as backup)\n\n"
            "Check CollectiblesESP.log for debug info.", 
            "Collectibles ESP - Cheat System", 
            MB_OK | MB_ICONINFORMATION | MB_TOPMOST | MB_SETFOREGROUND);
        
        LogMessage("MessageBox shown");
        
        CreateThread(nullptr, 0, InitThread, hModule, 0, nullptr);
        
        LogMessage("Init thread created");
        break;
        
    case DLL_PROCESS_DETACH:
        LogMessage("DLL_PROCESS_DETACH called");
        
        if (g_Initialized) {
            // Cleanup
            if (g_OriginalWndProc) {
                SetWindowLongPtr(g_hWnd, GWLP_WNDPROC, (LONG_PTR)g_OriginalWndProc);
            }
            
            ImGui_ImplDX9_Shutdown();
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext();
        }
        
        if (g_LogFile) {
            LogMessage("Shutting down");
            fclose(g_LogFile);
            g_LogFile = nullptr;
        }
        break;
    }
    return TRUE;
}
