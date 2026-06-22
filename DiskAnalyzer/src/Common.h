#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <ctime> // 引入标准 C 时间库，替代 Windows 专属 API

#include <string>
#include <vector>
#include <cstdint>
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

    // 纯数学转换：将 Windows FILETIME 转换为标准 time_t，彻底绕过 API 报错
    inline std::string FileTimeToUTF8(const FILETIME& ft) {
        ULARGE_INTEGER ull;
        ull.LowPart = ft.dwLowDateTime;
        ull.HighPart = ft.dwHighDateTime;
        
        // 116444736000000000 是 1601年(Windows纪元) 到 1970年(Unix纪元) 的 100纳秒差值
        time_t t = (time_t)((ull.QuadPart - 116444736000000000ULL) / 10000000);
        
        struct tm local_tm;
        // 使用 MSVC 推荐的安全函数 localtime_s
        if (localtime_s(&local_tm, &t) == 0) {
            char buf[64];
            strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &local_tm);
            return buf;
        }
        return "Unknown-Time";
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