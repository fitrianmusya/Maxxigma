#include "CheatHandler.h"
#include "CollectiblesESP_Standalone.h"
#include <windows.h>

// External log function
extern void LogMessage(const char* format, ...);

void CheatHandler::OnDrawCheat() {
    LogMessage("Cheat activated: DRAW");
    
    // Toggle ESP on/off
    auto& esp = CollectiblesESP::Instance();
    esp.settings.enabled = !esp.settings.enabled;
    
    LogMessage("ESP enabled: %d", esp.settings.enabled);
    
    // Show notification
    char msg[256];
    sprintf(msg, "Collectibles ESP: %s\n\nCheats:\nDRAW = Toggle ESP\nESPMENU = Toggle Menu\nESPHORSE = Horseshoes\nESPTAGS = Spray Tags\nESPOYSTER = Oysters\nESPSNAP = Snapshots\nESPALL = All Types\nESPOFF = Disable All", 
        esp.settings.enabled ? "ENABLED" : "DISABLED");
    MessageBoxA(NULL, msg, "ESP Cheat Activated", MB_OK | MB_ICONINFORMATION | MB_TOPMOST);
}

void CheatHandler::OnMenuCheat() {
    // Toggle menu
    auto& esp = CollectiblesESP::Instance();
    esp.settings.showMenu = !esp.settings.showMenu;
    
    char msg[64];
    sprintf(msg, "ESP Menu: %s", esp.settings.showMenu ? "SHOWN" : "HIDDEN");
    MessageBoxA(NULL, msg, "ESP Menu", MB_OK | MB_ICONINFORMATION);
}

void CheatHandler::OnOffCheat() {
    // Disable all
    auto& esp = CollectiblesESP::Instance();
    esp.settings.enabled = false;
    esp.settings.showHorseshoes = false;
    esp.settings.showSprayTags = false;
    esp.settings.showOysters = false;
    esp.settings.showSnapshots = false;
    
    MessageBoxA(NULL, "All ESP features disabled", "ESP OFF", MB_OK | MB_ICONINFORMATION);
}

void CheatHandler::OnHorseshoeCheat() {
    // Toggle horseshoes only
    auto& esp = CollectiblesESP::Instance();
    esp.settings.enabled = true;
    esp.settings.showHorseshoes = !esp.settings.showHorseshoes;
    
    // Disable others
    if (esp.settings.showHorseshoes) {
        esp.settings.showSprayTags = false;
        esp.settings.showOysters = false;
        esp.settings.showSnapshots = false;
    }
    
    char msg[128];
    sprintf(msg, "Horseshoes ESP: %s\n\nGo to Las Venturas and look for GOLD lines!", 
        esp.settings.showHorseshoes ? "ENABLED" : "DISABLED");
    MessageBoxA(NULL, msg, "Horseshoes", MB_OK | MB_ICONINFORMATION);
}

void CheatHandler::OnTagsCheat() {
    // Toggle spray tags only
    auto& esp = CollectiblesESP::Instance();
    esp.settings.enabled = true;
    esp.settings.showSprayTags = !esp.settings.showSprayTags;
    
    // Disable others
    if (esp.settings.showSprayTags) {
        esp.settings.showHorseshoes = false;
        esp.settings.showOysters = false;
        esp.settings.showSnapshots = false;
    }
    
    char msg[128];
    sprintf(msg, "Spray Tags ESP: %s\n\nGo to Los Santos and look for RED lines!", 
        esp.settings.showSprayTags ? "ENABLED" : "DISABLED");
    MessageBoxA(NULL, msg, "Spray Tags", MB_OK | MB_ICONINFORMATION);
}

void CheatHandler::OnOysterCheat() {
    // Toggle oysters only
    auto& esp = CollectiblesESP::Instance();
    esp.settings.enabled = true;
    esp.settings.showOysters = !esp.settings.showOysters;
    
    // Disable others
    if (esp.settings.showOysters) {
        esp.settings.showHorseshoes = false;
        esp.settings.showSprayTags = false;
        esp.settings.showSnapshots = false;
    }
    
    char msg[128];
    sprintf(msg, "Oysters ESP: %s\n\nGo underwater and look for CYAN lines!", 
        esp.settings.showOysters ? "ENABLED" : "DISABLED");
    MessageBoxA(NULL, msg, "Oysters", MB_OK | MB_ICONINFORMATION);
}

void CheatHandler::OnSnapshotCheat() {
    // Toggle snapshots only
    auto& esp = CollectiblesESP::Instance();
    esp.settings.enabled = true;
    esp.settings.showSnapshots = !esp.settings.showSnapshots;
    
    // Disable others
    if (esp.settings.showSnapshots) {
        esp.settings.showHorseshoes = false;
        esp.settings.showSprayTags = false;
        esp.settings.showOysters = false;
    }
    
    char msg[128];
    sprintf(msg, "Snapshots ESP: %s\n\nGo to San Fierro and look for GREEN lines!", 
        esp.settings.showSnapshots ? "ENABLED" : "DISABLED");
    MessageBoxA(NULL, msg, "Snapshots", MB_OK | MB_ICONINFORMATION);
}

void CheatHandler::OnAllCheat() {
    // Enable all types
    auto& esp = CollectiblesESP::Instance();
    esp.settings.enabled = true;
    esp.settings.showHorseshoes = true;
    esp.settings.showSprayTags = true;
    esp.settings.showOysters = true;
    esp.settings.showSnapshots = true;
    
    MessageBoxA(NULL, 
        "All Collectibles ESP ENABLED!\n\n"
        "Gold = Horseshoes\n"
        "Red = Spray Tags\n"
        "Cyan = Oysters\n"
        "Green = Snapshots", 
        "ESP All Types", MB_OK | MB_ICONINFORMATION);
}
