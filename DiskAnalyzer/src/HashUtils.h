// HashUtils.h
#pragma once
#include "Common.h"
namespace HashUtils {
    uint64_t ComputePartialHash(HANDLE hFile, uintmax_t fileSize);
    uint64_t ComputeFullHash(HANDLE hFile, uintmax_t fileSize);
}