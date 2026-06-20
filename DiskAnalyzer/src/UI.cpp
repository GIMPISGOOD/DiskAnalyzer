// UI.cpp
#include "UI.h"
#include <iostream>
#include <windows.h>

namespace UI {
    const std::string RESET   = "\033[0m";
    const std::string BOLD    = "\033[1m";
    const std::string RED     = "\033[31m";
    const std::string GREEN   = "\033[32m";
    const std::string YELLOW  = "\033[33m";
    const std::string BLUE    = "\033[34m";
    const std::string MAGENTA = "\033[35m";
    const std::string CYAN    = "\033[36m";

    void EnableVirtualTerminal() {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD dwMode = 0;
        GetConsoleMode(hOut, &dwMode);
        dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        SetConsoleMode(hOut, dwMode);
        SetConsoleOutputCP(CP_UTF8);
    }

    void PrintBanner() {
        std::cout << CYAN << BOLD << R"(
        ╔═══════════════════════════════════════════════════════════╗
        ║           DiskManager TUI - 极速磁盘分析引擎            ║
        ║   Type 'help' for commands. Fast. Safe. Beautiful.      ║
        ╚═══════════════════════════════════════════════════════════╝
        )" << RESET << "\n";
    }

    void PrintPrompt(const std::string& context) {
        if (!context.empty()) {
            std::cout << MAGENTA << BOLD << "DiskManager" << RESET << BLUE << "(" << context << ")" << RESET << CYAN << "> " << RESET;
        } else {
            std::cout << MAGENTA << BOLD << "DiskManager" << RESET << CYAN << "> " << RESET;
        }
    }

    void PrintSuccess(const std::string& msg) { std::cout << GREEN << "[+] " << msg << RESET << "\n"; }
    void PrintError(const std::string& msg) { std::cout << RED << "[-] " << msg << RESET << "\n"; }
    void PrintInfo(const std::string& msg) { std::cout << YELLOW << "[*] " << msg << RESET << "\n"; }

    void PrintLargeFiles(const std::vector<LargeFileInfo>& files) {
        if (files.empty()) { PrintInfo("未发现大文件。"); return; }
        std::cout << BOLD << CYAN << "  Size         Modified             Path" << RESET << "\n";
        std::cout << "  " << std::string(75, '-') << "\n";
        for (const auto& f : files) {
            std::cout << "  " << GREEN << std::setw(12) << Utils::FormatSizeUTF8(f.size) << RESET << " | "
                << Utils::FileTimeToUTF8(f.lastWriteTime) << " | "
                << Utils::WStringToUTF8(f.path) << "\n";
        }
    }

    void PrintDuplicateGroups(const std::vector<DuplicateGroup>& groups) {
        if (groups.empty()) { PrintInfo("未发现重复文件。"); return; }
        int idx = 1;
        for (const auto& g : groups) {
            std::cout << "\n" << BOLD << YELLOW << "  ▶ 组 " << idx++ << " [" << Utils::FormatSizeUTF8(g.size) << " x " << g.files.size() << "]" << RESET << "\n";
            for (const auto& f : g.files) {
                std::cout << "    " << BLUE << "└─ " << RESET << Utils::WStringToUTF8(f.path) 
                          << " (" << Utils::FileTimeToUTF8(f.lastWriteTime) << ")\n";
            }
        }
    }
}