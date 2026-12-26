// Simplified ESP - Using low-level keyboard hook
#include <windows.h>
#include <cstdio>
#include <string>

// Simple cheat buffer
static std::string cheatBuffer;

// ESP state
static bool espEnabled = false;
static bool horseshoesEnabled = false;

// Hook handle
static HHOOK keyboardHook = NULL;

// Log function
void LogMessage(const char* msg) {
    FILE* f = fopen("SimpleESP.log", "a");
    if (f) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        fprintf(f, "[%02d:%02d:%02d] %s\n", st.wHour, st.wMinute, st.wSecond, msg);
        fclose(f);
    }
}

// Process cheat
void ProcessCheat(const char* cheat) {
    char msg[512];
    sprintf(msg, "Cheat detected: %s", cheat);
    LogMessage(msg);
    
    if (strcmp(cheat, "DRAW") == 0) {
        espEnabled = !espEnabled;
        sprintf(msg, "ESP: %s\n\nCheats working!\n\nDRAW = Toggle\nESPHORSE = Horseshoes\nESPALL = All\nESPOFF = Disable", 
            espEnabled ? "ON" : "OFF");
        MessageBoxA(NULL, msg, "ESP Toggle", MB_OK | MB_TOPMOST);
    }
    else if (strcmp(cheat, "ESPHORSE") == 0) {
        espEnabled = true;
        horseshoesEnabled = !horseshoesEnabled;
        sprintf(msg, "Horseshoes ESP: %s\n\nGo to Las Venturas!\n\nNote: Visual rendering requires D3D9 hook.\nCheat system is working!", 
            horseshoesEnabled ? "ON" : "OFF");
        MessageBoxA(NULL, msg, "Horseshoes", MB_OK | MB_TOPMOST);
    }
    else if (strcmp(cheat, "ESPALL") == 0) {
        espEnabled = true;
        horseshoesEnabled = true;
        MessageBoxA(NULL, 
            "All ESP: ON\n\n"
            "Cheat system working!\n"
            "Visual ESP needs D3D9 hook.", 
            "All ESP", MB_OK | MB_TOPMOST);
    }
    else if (strcmp(cheat, "ESPOFF") == 0) {
        espEnabled = false;
        horseshoesEnabled = false;
        MessageBoxA(NULL, "All ESP disabled", "ESP OFF", MB_OK | MB_TOPMOST);
    }
}

// Check buffer for cheats
void CheckCheats() {
    // Convert to uppercase
    std::string upper = cheatBuffer;
    for (auto& ch : upper) ch = toupper(ch);
    
    // Check known cheats
    const char* cheats[] = { "DRAW", "ESPHORSE", "ESPALL", "ESPOFF", NULL };
    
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

// Low-level keyboard hook callback
LRESULT CALLBACK KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION && wParam == WM_KEYDOWN) {
        KBDLLHOOKSTRUCT* kbd = (KBDLLHOOKSTRUCT*)lParam;
        
        // Convert VK code to char
        BYTE keyState[256] = {0};
        GetKeyboardState(keyState);
        
        char buffer[2] = {0};
        int result = ToAscii(kbd->vkCode, kbd->scanCode, keyState, (LPWORD)buffer, 0);
        
        if (result == 1) {
            char c = buffer[0];
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
                cheatBuffer += c;
                
                // Keep last 20 chars
                if (cheatBuffer.length() > 20) {
                    cheatBuffer = cheatBuffer.substr(cheatBuffer.length() - 20);
                }
                
                CheckCheats();
            }
        }
    }
    
    return CallNextHookEx(keyboardHook, nCode, wParam, lParam);
}

// Init thread
DWORD WINAPI InitThread(LPVOID param) {
    LogMessage("Init thread started");
    
    // Wait for game to load
    Sleep(5000);
    
    // Install low-level keyboard hook
    keyboardHook = SetWindowsHookExA(WH_KEYBOARD_LL, KeyboardProc, GetModuleHandle(NULL), 0);
    
    if (keyboardHook) {
        LogMessage("Keyboard hook installed successfully");
        
        // Show confirmation
        MessageBoxA(NULL, 
            "Keyboard hook active!\n\n"
            "Try typing: DRAW\n\n"
            "Type cheats anytime in game!", 
            "SimpleESP Ready", 
            MB_OK | MB_TOPMOST);
    } else {
        LogMessage("Failed to install keyboard hook!");
        MessageBoxA(NULL, "Failed to install keyboard hook!", "Error", MB_OK | MB_ICONERROR);
    }
    
    // Keep thread alive for message pump
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return 0;
}

// DLL Entry
BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        
        LogMessage("=== Simple ESP v2.0 ===");
        LogMessage("DLL_PROCESS_ATTACH");
        
        MessageBoxA(NULL,
            "Simple ESP v2.0 Loaded!\n\n"
            "CHEAT CODES:\n"
            "DRAW = Toggle ESP\n"
            "ESPHORSE = Horseshoes\n"
            "ESPALL = All types\n"
            "ESPOFF = Disable\n\n"
            "Wait for keyboard hook...",
            "Simple ESP v2.0",
            MB_OK | MB_TOPMOST);
        
        LogMessage("Startup MessageBox shown");
        
        CreateThread(NULL, 0, InitThread, NULL, 0, NULL);
        
        LogMessage("Init thread created");
    }
    else if (reason == DLL_PROCESS_DETACH) {
        if (keyboardHook) {
            UnhookWindowsHookEx(keyboardHook);
            LogMessage("Keyboard hook removed");
        }
    }
    
    return TRUE;
}
