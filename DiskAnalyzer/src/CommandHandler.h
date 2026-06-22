#pragma once
#include "Common.h"
#include <vector>
#include <string>

struct SessionContext {
    std::vector<FileInfo> allFiles;
    std::vector<LargeFileInfo> largeFiles;
    std::vector<DuplicateGroup> duplicates;
    bool isScanned = false;
    bool isAnalyzed = false;
    uintmax_t largeThresholdMB = 100;
    std::string currentPath; // <--- 修复点：改为 std::string
};

class CommandHandler {
public:
    void Run();
private:
    void Execute(const std::string& input);
    void CmdHelp();
    void CmdScan(const std::vector<std::string>& args);
    void CmdAnalyze();
    void CmdShow(const std::vector<std::string>& args);
    void CmdClean();
    void CmdExport(const std::vector<std::string>& args);
    std::vector<std::string> ParseArgs(const std::string& input);
    SessionContext ctx_;
};