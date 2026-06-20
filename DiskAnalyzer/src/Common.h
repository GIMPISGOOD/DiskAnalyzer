#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <windows.h>
#include <sstream>
#include <iomanip>
#include <algorithm>

struct FileInfo {
    std::wstring path;
    uintmax_t size;
    FILETIME lastWriteTime;
    uint64_t partialHash;
    uint64_t fullHash;
};

struct LargeFileInfo {
    std::wstring path;
    uintmax_t size;
    FILETIME lastWriteTime;
};

struct DuplicateGroup {
    uintmax_t size;
    std::vector<FileInfo> files;
};

namespace Utils {
    inline std::string FormatSizeUTF8(uintmax_t bytes) {
        const char* sizes[] = { "B", "KB", "MB", "GB", "TB" };
        int order = 0;
        double size = (double)bytes;
        while (size >= 1024 && order < 4) { order++; size /= 1024.0; }
        std::stringstream ss;
        ss << std::fixed << std::setprecision(2) << size << " " << sizes[order];
        return ss.str();
    }

    inline std::string FileTimeToUTF8(const FILETIME& ft) {
        SYSTEMTIME st;
        FileTimeToLocalSystemTime(&ft, &st);
        char buf[64];
        sprintf_s(buf, "%04d-%02d-%02d %02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
        return buf;
    }

    inline std::string WStringToUTF8(const std::wstring& wstr) {
        if (wstr.empty()) return std::string();
        int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
        std::string strTo(size_needed, 0);
        WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
        return strTo;
    }

    inline std::wstring UTF8ToWString(const std::string& str) {
        if (str.empty()) return std::wstring();
        int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
        std::wstring wstrTo(size_needed, 0);
        MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
        return wstrTo;
    }
}