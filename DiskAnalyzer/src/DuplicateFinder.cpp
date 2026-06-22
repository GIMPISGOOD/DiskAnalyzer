#include "DuplicateFinder.h"
#include "HashUtils.h"
#include "UI.h"
#include <thread>
#include <atomic>
#include <iostream>
#include <algorithm>
#include <chrono>

namespace DuplicateFinder {
    std::vector<DuplicateGroup> FindDuplicates(std::vector<FileInfo>& files) {
        // === 第一层：按大小排序 (替代 unordered_map，省内存且 CPU 缓存友好) ===
        std::sort(files.begin(), files.end(), [](const FileInfo& a, const FileInfo& b) {
            return a.size < b.size;
        });

        std::vector<FileInfo*> partialCandidates;
        for (size_t i = 0; i < files.size(); ) {
            size_t j = i;
            while (j < files.size() && files[j].size == files[i].size) j++;
            if (j - i >= 2) {
                for (size_t k = i; k < j; ++k) partialCandidates.push_back(&files[k]);
            }
            i = j;
        }

        unsigned int num_threads = std::thread::hardware_concurrency();
        if (num_threads == 0) num_threads = 4;

        // === 第二层：多线程 Partial Hash ===
        std::atomic<size_t> partial_processed{0};
        size_t total_partial = partialCandidates.size();
        
        if (total_partial > 0) {
            std::vector<std::thread> threads;
            size_t chunk_size = (total_partial + num_threads - 1) / num_threads;

            auto partial_worker = [&](size_t start, size_t end) {
                for (size_t i = start; i < end; ++i) {
                    FileInfo* f = partialCandidates[i];
                    std::wstring wpath = Utils::UTF8ToWString(f->path);
                    HANDLE hFile = CreateFileW((L"\\\\?\\" + wpath).c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
                    if (hFile != INVALID_HANDLE_VALUE) {
                        f->partialHash = HashUtils::ComputePartialHash(hFile, f->size);
                        CloseHandle(hFile);
                    }
                    partial_processed++;
                }
            };

            for (size_t i = 0; i < num_threads; ++i) {
                size_t start = i * chunk_size;
                size_t end = std::min(start + chunk_size, total_partial);
                if (start < total_partial) threads.emplace_back(partial_worker, start, end);
            }

            while (partial_processed < total_partial) {
                std::cout << "\r" << UI::YELLOW << "[Analyzer]" << UI::RESET << " 浅层扫描: " << partial_processed.load() << "/" << total_partial << "   " << std::flush;
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            for (auto& t : threads) t.join();
            std::cout << "\r" << UI::GREEN << "[Analyzer]" << UI::RESET << " 浅层扫描完成！                            \n";
        }

        // 按 Partial Hash 排序 (替代 unordered_map)
        std::sort(partialCandidates.begin(), partialCandidates.end(), [](const FileInfo* a, const FileInfo* b) {
            return a->partialHash < b->partialHash;
        });

        std::vector<FileInfo*> fullCandidates;
        for (size_t i = 0; i < partialCandidates.size(); ) {
            size_t j = i;
            while (j < partialCandidates.size() && 
                   partialCandidates[j]->partialHash == partialCandidates[i]->partialHash && 
                   partialCandidates[i]->partialHash != 0) {
                j++;
            }
            if (j - i >= 2) {
                for (size_t k = i; k < j; ++k) fullCandidates.push_back(partialCandidates[k]);
            }
            i = j;
        }

        // === 第三层：多线程 Full Hash (无锁 Thread-Local Vector) ===
        std::vector<std::vector<FileInfo*>> local_results(num_threads);
        std::atomic<size_t> full_processed{0};
        size_t total_full = fullCandidates.size();

        if (total_full > 0) {
            std::vector<std::thread> threads;
            size_t chunk_size = (total_full + num_threads - 1) / num_threads;

            auto full_worker = [&](size_t thread_id, size_t start, size_t end) {
                auto& my_vec = local_results[thread_id]; // 线程本地 vector，完全无锁
                for (size_t i = start; i < end; ++i) {
                    FileInfo* f = fullCandidates[i];
                    std::wstring wpath = Utils::UTF8ToWString(f->path);
                    HANDLE hFile = CreateFileW((L"\\\\?\\" + wpath).c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
                    if (hFile != INVALID_HANDLE_VALUE) {
                        f->fullHash = HashUtils::ComputeFullHash(hFile, f->size);
                        CloseHandle(hFile);
                        if (f->fullHash != 0) {
                            my_vec.push_back(f);
                        }
                    }
                    full_processed++;
                }
            };

            for (size_t i = 0; i < num_threads; ++i) {
                size_t start = i * chunk_size;
                size_t end = std::min(start + chunk_size, total_full);
                if (start < total_full) threads.emplace_back(full_worker, i, start, end);
            }

            while (full_processed < total_full) {
                std::cout << "\r" << UI::YELLOW << "[Analyzer]" << UI::RESET << " 深度校验: " << full_processed.load() << "/" << total_full << "   " << std::flush;
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            for (auto& t : threads) t.join();
            std::cout << "\r" << UI::GREEN << "[Analyzer]" << UI::RESET << " 深度校验完成！                            \n";
        }

        // 主线程合并结果并按 Full Hash 排序
        std::vector<FileInfo*> fullResults;
        for (auto& v : local_results) {
            fullResults.insert(fullResults.end(), v.begin(), v.end());
        }

        std::sort(fullResults.begin(), fullResults.end(), [](const FileInfo* a, const FileInfo* b) {
            return a->fullHash < b->fullHash;
        });

        // 提取最终重复组
        std::vector<DuplicateGroup> duplicates;
        for (size_t i = 0; i < fullResults.size(); ) {
            size_t j = i;
            while (j < fullResults.size() && fullResults[j]->fullHash == fullResults[i]->fullHash) j++;
            if (j - i >= 2) {
                DuplicateGroup dg; 
                dg.size = fullResults[i]->size;
                for (size_t k = i; k < j; ++k) dg.files.push_back(*fullResults[k]);
                duplicates.push_back(dg);
            }
            i = j;
        }
        return duplicates;
    }
}