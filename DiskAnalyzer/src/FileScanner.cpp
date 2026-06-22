#include "FileScanner.h"
#include "UI.h"
#include <iostream>

namespace FileScanner {
    bool ShouldIgnoreDir(const std::wstring& dirName) {
        std::wstring lower = dirName;
        std::transform(lower.begin(), lower.end(), lower.begin(), ::towlower);
        return lower == L"$recycle.bin" || lower == L"system volume information" || 
               lower == L"windows" || lower == L"recovery" || lower == L"perflogs";
    }

    void ScanDirectory(const std::wstring& root, 
                       std::vector<FileInfo>& outFiles, 
                       std::vector<LargeFileInfo>& outLargeFiles, 
                       uintmax_t largeThresholdMB) {
        
        std::vector<std::wstring> dirStack;
        std::wstring longRoot = root;
        if (longRoot.substr(0, 4) != L"\\\\?\\") longRoot = L"\\\\?\\" + longRoot;
        dirStack.push_back(longRoot);
        
        uintmax_t thresholdBytes = largeThresholdMB * 1024 * 1024;
        WIN32_FIND_DATAW findData;

        while (!dirStack.empty()) {
            std::wstring currentDir = dirStack.back();
            dirStack.pop_back();

            std::wstring searchPath = currentDir + L"\\*";
            HANDLE hFind = FindFirstFileExW(
                searchPath.c_str(), FindExInfoBasic, &findData, 
                FindExSearchNameMatch, NULL, FIND_FIRST_EX_LARGE_FETCH
            );

            if (hFind == INVALID_HANDLE_VALUE) continue;

            do {
                std::wstring fileName = findData.cFileName;
                if (fileName == L"." || fileName == L"..") continue;

                std::wstring fullPath = currentDir + L"\\" + fileName;

                if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                    if (!ShouldIgnoreDir(fileName)) {
                        dirStack.push_back(fullPath);
                    }
                } else {
                    uintmax_t size = ((uintmax_t)findData.nFileSizeHigh << 32) | findData.nFileSizeLow;
                    // 扫描时直接转换为 UTF-8 string 存入，节省内存
                    std::string utf8Path = Utils::WStringToUTF8(fullPath.substr(4));
                    
                    if (size > thresholdBytes) {
                        outLargeFiles.push_back({utf8Path, size, findData.ftLastWriteTime});
                    }
                    if (size > 0) {
                        outFiles.push_back({utf8Path, size, findData.ftLastWriteTime, 0, 0});
                    }
                }
            } while (FindNextFileW(hFind, &findData));
            FindClose(hFind);
            std::cout << "\r" << UI::CYAN << "[Scanner]" << UI::RESET << " 已发现 " << outFiles.size() << " 个文件... " << std::flush;
        }
        std::cout << "\r" << UI::GREEN << "[Scanner]" << UI::RESET << " 扫描完成！共 " << outFiles.size() << " 个文件。  \n";
    }
}