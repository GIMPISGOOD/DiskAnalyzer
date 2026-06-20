// FileScanner.h
#pragma once
#include "Common.h"
namespace FileScanner {
    void ScanDirectory(const std::wstring& root, std::vector<FileInfo>& outFiles, std::vector<LargeFileInfo>& outLargeFiles, uintmax_t largeThresholdMB);
}