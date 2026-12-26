#pragma once
#include <windows.h>
#include <string>
#include <algorithm>

class CheatHandler {
public:
    static CheatHandler& Instance() {
        static CheatHandler instance;
        return instance;
    }
    
    void ProcessKey(char key) {
        // Add to buffer
        buffer += key;
        
        // Keep buffer size max 20 characters
        if (buffer.length() > 20) {
            buffer = buffer.substr(buffer.length() - 20);
        }
        
        // Check cheats
        CheckCheats();
    }
    
    void Clear() {
        buffer.clear();
    }
    
private:
    CheatHandler() = default;
    std::string buffer;
    
    void CheckCheats() {
        // Convert to uppercase for comparison
        std::string upperBuffer = buffer;
        std::transform(upperBuffer.begin(), upperBuffer.end(), upperBuffer.begin(), ::toupper);
        
        // Check cheat codes
        if (EndsWith(upperBuffer, "DRAW")) {
            OnDrawCheat();
            buffer.clear();
        }
        else if (EndsWith(upperBuffer, "ESPMENU")) {
            OnMenuCheat();
            buffer.clear();
        }
        else if (EndsWith(upperBuffer, "ESPOFF")) {
            OnOffCheat();
            buffer.clear();
        }
        else if (EndsWith(upperBuffer, "ESPHORSE")) {
            OnHorseshoeCheat();
            buffer.clear();
        }
        else if (EndsWith(upperBuffer, "ESPTAGS")) {
            OnTagsCheat();
            buffer.clear();
        }
        else if (EndsWith(upperBuffer, "ESPOYSTER")) {
            OnOysterCheat();
            buffer.clear();
        }
        else if (EndsWith(upperBuffer, "ESPSNAP")) {
            OnSnapshotCheat();
            buffer.clear();
        }
        else if (EndsWith(upperBuffer, "ESPALL")) {
            OnAllCheat();
            buffer.clear();
        }
    }
    
    bool EndsWith(const std::string& str, const std::string& suffix) {
        if (str.length() < suffix.length()) return false;
        return str.compare(str.length() - suffix.length(), suffix.length(), suffix) == 0;
    }
    
    void OnDrawCheat();
    void OnMenuCheat();
    void OnOffCheat();
    void OnHorseshoeCheat();
    void OnTagsCheat();
    void OnOysterCheat();
    void OnSnapshotCheat();
    void OnAllCheat();
};
