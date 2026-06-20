// UI.h
#pragma once
#include <string>
#include <vector>
#include "Common.h"

namespace UI {
    extern const std::string RESET;
    extern const std::string BOLD;
    extern const std::string RED;
    extern const std::string GREEN;
    extern const std::string YELLOW;
    extern const std::string BLUE;
    extern const std::string CYAN;
    extern const std::string MAGENTA;

    void EnableVirtualTerminal();
    void PrintBanner();
    void PrintPrompt(const std::string& context = "");
    void PrintSuccess(const std::string& msg);
    void PrintError(const std::string& msg);
    void PrintInfo(const std::string& msg);
    
    void PrintLargeFiles(const std::vector<LargeFileInfo>& files);
    void PrintDuplicateGroups(const std::vector<DuplicateGroup>& groups);
}