// DuplicateFinder.cpp
#include "DuplicateFinder.h"
#include "HashUtils.h"
#include "UI.h"
#include <unordered_map>
#include <future>
#include <mutex>
#include <iostream>

namespace DuplicateFinder {
    std::vector<DuplicateGroup> FindDuplicates(std::vector<FileInfo>& files) {
        std::unordered_map<uintmax_t, std::vector<FileInfo*>> sizeGroups;
        for (auto& f : files) sizeGroups[f.size].push_back(&f);

        std::unordered_map<uint64_t, std::vector<FileInfo*>> partialGroups;
        for (auto& [sz, group] : sizeGroups) {
            if (group.size() < 2) continue;
            for (auto* f : group) {
                HANDLE hFile = CreateFileW((L"\\\\?\\" + f->path).c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
                if (hFile != INVALID_HANDLE_VALUE) {
                    f->partialHash = HashUtils::ComputePartialHash(hFile, f->size);
                    CloseHandle(hFile);
                    partialGroups[f->partialHash].push_back(f);
                }
            }
        }

        std::unordered_map<uint64_t, std::vector<FileInfo*>> fullGroups;
        std::vector<std::future<void>> futures;
        size_t tasks = 0, processed = 0;
        std::mutex mtx;

        for (auto& [h, group] : partialGroups) if (group.size() >= 2) tasks += group.size();
        
        for (auto& [h, group] : partialGroups) {
            if (group.size() < 2) continue;
            for (auto* f : group) {
                futures.push_back(std::async(std::launch::async, [f, &fullGroups, &mtx, &processed, tasks]() {
                    HANDLE hFile = CreateFileW((L"\\\\?\\" + f->path).c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
                    if (hFile != INVALID_HANDLE_VALUE) {
                        f->fullHash = HashUtils::ComputeFullHash(hFile, f->size);
                        CloseHandle(hFile);
                        std::lock_guard<std::mutex> lock(mtx);
                        fullGroups[f->fullHash].push_back(f);
                        if (++processed % 50 == 0) {
                            std::cout << "\r" << UI::YELLOW << "[Analyzer]" << UI::RESET << " 深度校验: " << processed << "/" << tasks << "   " << std::flush;
                        }
                    }
                }));
            }
        }
        for (auto& f : futures) f.get();
        std::cout << "\r" << UI::GREEN << "[Analyzer]" << UI::RESET << " 校验完成！                     \n";

        std::vector<DuplicateGroup> duplicates;
        for (auto& [h, group] : fullGroups) {
            if (group.size() >= 2) {
                DuplicateGroup dg; dg.size = group[0]->size;
                for (auto* f : group) dg.files.push_back(*f);
                duplicates.push_back(dg);
            }
        }
        return duplicates;
    }
}