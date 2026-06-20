// HashUtils.cpp
#include "HashUtils.h"
namespace HashUtils {
    const uint64_t FNV_OFFSET_BASIS = 14695981039346656037ULL;
    const uint64_t FNV_PRIME = 1099511628211ULL;

    uint64_t ComputeHash(HANDLE hFile, uintmax_t fileSize, bool isPartial) {
        uint64_t hash = FNV_OFFSET_BASIS;
        const DWORD BUFFER_SIZE = isPartial ? 4096 : (4 * 1024 * 1024);
        std::vector<uint8_t> buffer(BUFFER_SIZE);
        DWORD bytesRead = 0;
        auto updateHash = [&](const uint8_t* data, size_t len) {
            for (size_t i = 0; i < len; ++i) { hash ^= data[i]; hash *= FNV_PRIME; }
        };
        if (isPartial) {
            ReadFile(hFile, buffer.data(), (DWORD)std::min((uintmax_t)BUFFER_SIZE, fileSize), &bytesRead, NULL);
            updateHash(buffer.data(), bytesRead);
            if (fileSize > BUFFER_SIZE * 2) {
                LARGE_INTEGER move; move.QuadPart = -(LONGLONG)BUFFER_SIZE;
                SetFilePointerEx(hFile, move, NULL, FILE_END);
                ReadFile(hFile, buffer.data(), BUFFER_SIZE, &bytesRead, NULL);
                updateHash(buffer.data(), bytesRead);
            }
        } else {
            while (ReadFile(hFile, buffer.data(), BUFFER_SIZE, &bytesRead, NULL) && bytesRead > 0) updateHash(buffer.data(), bytesRead);
        }
        return hash;
    }
    uint64_t ComputePartialHash(HANDLE hFile, uintmax_t fileSize) { return ComputeHash(hFile, fileSize, true); }
    uint64_t ComputeFullHash(HANDLE hFile, uintmax_t fileSize) { return ComputeHash(hFile, fileSize, false); }
}