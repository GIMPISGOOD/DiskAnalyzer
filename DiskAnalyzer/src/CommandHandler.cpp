#include "CommandHandler.h"
#include "UI.h"
#include "FileScanner.h"
#include "DuplicateFinder.h"
#include "FileManager.h"
#include "ReportExporter.h"
#include <iostream>
#include <algorithm>
#include <sstream>

void CommandHandler::Run() {
    std::string input;
    while (true) {
        UI::PrintPrompt(ctx_.isScanned ? ctx_.currentPath : ""); // currentPath 现在也是 string (在 Scan 里转)
        if (!std::getline(std::cin, input)) break;
        
        input.erase(0, input.find_first_not_of(" \t\r\n"));
        input.erase(input.find_last_not_of(" \t\r\n") + 1);
        if (input.empty()) continue;

        if (input == "exit" || input == "quit") break;
        Execute(input);
    }
}

std::vector<std::string> CommandHandler::ParseArgs(const std::string& input) {
    std::vector<std::string> args;
    std::string current;
    bool in_quotes = false;
    for (char c : input) {
        if (c == '"') in_quotes = !in_quotes;
        else if (c == ' ' && !in_quotes) {
            if (!current.empty()) { args.push_back(current); current.clear(); }
        } else current += c;
    }
    if (!current.empty()) args.push_back(current);
    return args;
}

void CommandHandler::Execute(const std::string& input) {
    auto args = ParseArgs(input);
    if (args.empty()) return;
    std::string cmd = args[0];
    std::transform(cmd.begin(), cmd.end(), cmd.begin(), [](unsigned char c) { return std::tolower(c); });

    if (cmd == "help") CmdHelp();
    else if (cmd == "scan") CmdScan(args);
    else if (cmd == "analyze") CmdAnalyze();
    else if (cmd == "show") CmdShow(args);
    else if (cmd == "clean") CmdClean();
    else if (cmd == "export") CmdExport(args);
    else if (cmd == "clear") system("cls");
    else UI::PrintError("未知命令。输入 'help' 查看帮助。");
}

void CommandHandler::CmdHelp() {
    std::cout << UI::BOLD << UI::CYAN << "\n可用命令:\n" << UI::RESET;
    std::cout << "  " << UI::GREEN << "scan <path> [MB]" << UI::RESET << "   扫描目录 (例: scan D:\\ 100)\n";
    std::cout << "  " << UI::GREEN << "analyze" << UI::RESET << "          分析已扫描的文件 (查重)\n";
    std::cout << "  " << UI::GREEN << "show large" << UI::RESET << "       显示大文件列表\n";
    std::cout << "  " << UI::GREEN << "show dups" << UI::RESET << "        显示重复文件组\n";
    std::cout << "  " << UI::GREEN << "clean" << UI::RESET << "            进入交互式安全清理模式\n";
    std::cout << "  " << UI::GREEN << "export <file>" << UI::RESET << "    导出 CSV 报告\n";
    std::cout << "  " << UI::GREEN << "clear / exit" << UI::RESET << "       清屏 / 退出\n\n";
}

void CommandHandler::CmdScan(const std::vector<std::string>& args) {
    if (args.size() < 2) { UI::PrintError("用法: scan <路径> [阈值MB]"); return; }
    
    // 保存 UTF-8 路径用于 UI 显示，但传入 Scanner 时需要 WString
    ctx_.currentPath = args[1]; 
    std::wstring wPath = Utils::UTF8ToWString(args[1]);
    
    if (args.size() >= 3) ctx_.largeThresholdMB = std::stoull(args[2]);
    
    ctx_.allFiles.clear(); ctx_.largeFiles.clear(); ctx_.duplicates.clear();
    ctx_.isScanned = false; ctx_.isAnalyzed = false;

    FileScanner::ScanDirectory(wPath, ctx_.allFiles, ctx_.largeFiles, ctx_.largeThresholdMB);
    ctx_.isScanned = true;
    UI::PrintSuccess("扫描完成。使用 'analyze' 查找重复文件，或 'show large' 查看大文件。");
}

void CommandHandler::CmdAnalyze() {
    if (!ctx_.isScanned) { UI::PrintError("请先使用 'scan' 扫描目录。"); return; }
    UI::PrintInfo("开始三级过滤查重...");
    ctx_.duplicates = DuplicateFinder::FindDuplicates(ctx_.allFiles);
    ctx_.isAnalyzed = true;
    UI::PrintSuccess("分析完成！发现 " + std::to_string(ctx_.duplicates.size()) + " 组重复文件。使用 'show dups' 查看。");
}

void CommandHandler::CmdShow(const std::vector<std::string>& args) {
    if (args.size() < 2) { UI::PrintError("用法: show [large|dups]"); return; }
    if (args[1] == "large") {
        if (!ctx_.isScanned) { UI::PrintError("请先扫描。"); return; }
        std::sort(ctx_.largeFiles.begin(), ctx_.largeFiles.end(), [](const auto& a, const auto& b) { return a.size > b.size; });
        UI::PrintLargeFiles(ctx_.largeFiles);
    } else if (args[1] == "dups") {
        if (!ctx_.isAnalyzed) { UI::PrintError("请先执行 'analyze'。"); return; }
        UI::PrintDuplicateGroups(ctx_.duplicates);
    }
}

void CommandHandler::CmdClean() {
    if (!ctx_.isAnalyzed || ctx_.duplicates.empty()) { UI::PrintError("没有可清理的重复文件。"); return; }
    UI::PrintInfo("进入交互式清理模式 (文件将移入回收站)...");
    
    int groupIdx = 1;
    for (auto& group : ctx_.duplicates) {
        std::cout << "\n" << UI::BOLD << UI::YELLOW << "▶ 组 " << groupIdx++ << " [" << Utils::FormatSizeUTF8(group.size) << "]" << UI::RESET << "\n";
        std::sort(group.files.begin(), group.files.end(), [](const FileInfo& a, const FileInfo& b) {
            return CompareFileTime(&a.lastWriteTime, &b.lastWriteTime) < 0;
        });
        for (size_t i = 0; i < group.files.size(); ++i) {
            std::cout << "  " << UI::CYAN << i + 1 << ". " << UI::RESET << Utils::FileTimeToUTF8(group.files[i].lastWriteTime) << " | " << group.files[i].path << "\n";
        }
        std::cout << UI::MAGENTA << "操作 [A:保留最新 B:保留最旧 M:手动 S:跳过]: " << UI::RESET;
        std::string choice; std::getline(std::cin, choice);
        
        std::vector<size_t> toDelete;
        if (choice == "A" || choice == "a") { for (size_t i = 0; i < group.files.size() - 1; ++i) toDelete.push_back(i); }
        else if (choice == "B" || choice == "b") { for (size_t i = 1; i < group.files.size(); ++i) toDelete.push_back(i); }
        else if (choice == "M" || choice == "m") {
            std::cout << "输入保留序号(空格分隔): ";
            std::string keepStr; std::getline(std::cin, keepStr);
            std::stringstream ss(keepStr); int keepIdx; std::vector<bool> mask(group.files.size(), false);
            while (ss >> keepIdx) if (keepIdx >= 1 && keepIdx <= group.files.size()) mask[keepIdx - 1] = true;
            for (size_t i = 0; i < mask.size(); ++i) if (!mask[i]) toDelete.push_back(i);
        } else continue;

        for (size_t idx : toDelete) {
            std::cout << "  " << UI::RED << "✖ 移入回收站: " << UI::RESET << group.files[idx].path << "\n";
            // 调用 API 前转回 WString
            FileManager::MoveToRecycleBin(Utils::UTF8ToWString(group.files[idx].path));
        }
    }
}

void CommandHandler::CmdExport(const std::vector<std::string>& args) {
    if (args.size() < 2) { UI::PrintError("用法: export <filename.csv>"); return; }
    ReportExporter::ExportCSV(Utils::UTF8ToWString(args[1]), ctx_.duplicates, ctx_.largeFiles);
    UI::PrintSuccess("报告已导出至 " + args[1]);
}