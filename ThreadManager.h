#pragma once
#include <vector>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <chrono>
#include <algorithm>
#include "FileManager.h"
#include "FileRowCounter.h"

class ThreadManager {
public:
    ThreadManager();

    void startProcessing(FileManager& fm, FileRowCounter& frc);
    void waitComplete();

private:
    void processFiles(FileManager& fm, FileRowCounter& frc, int threadId);
    void processLargeFileParallel(const std::filesystem::path& path, FileRowCounter& frc, int threadId);
    void processLargeFileChunk(const std::filesystem::path& path, uint64_t start, uint64_t end, FileRowCounter& frc, uint64_t& result);

    std::vector<std::jthread> threads_;
    std::queue<std::filesystem::path> largeFilesQueue_;
    mutable std::mutex largeFilesMutex_;
    mutable std::condition_variable largeFilesCv_;

    unsigned int totalCores_;
    const size_t LARGE_FILE_THRESHOLD = 20 * 1024 * 1024; 
};