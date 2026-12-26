// Minimal test ASI - only MessageBox, no other dependencies
#include <windows.h>
#include <cstdio>

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        // Minimal test - only MessageBox
        MessageBoxA(NULL, 
            "TEST ASI LOADED!\n\nIf you see this, ASI Loader is working!\n\nThis is a minimal test without any dependencies.", 
            "Test ASI Success", 
            MB_OK | MB_ICONINFORMATION | MB_TOPMOST | MB_SETFOREGROUND);
        
        // Write to file
        FILE* f = fopen("TestASI_Loaded.txt", "w");
        if (f) {
            fprintf(f, "Test ASI loaded successfully!\n");
            fprintf(f, "DllMain called with PROCESS_ATTACH\n");
            fclose(f);
        }
    }
    return TRUE;
}
