// DuplicateFinder.h
#pragma once
#include "Common.h"
namespace DuplicateFinder {
    std::vector<DuplicateGroup> FindDuplicates(std::vector<FileInfo>& files);
}