#pragma once
#include <filesystem>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <iostream>

class FileManager {
public:
    void setExtension(std::string_view ext);
    void scanDirectory(const std::filesystem::path& dir_path);
    std::filesystem::path getFile();
    size_t getQueueSize() const;
    bool checkScanningComplete() const;

private:
    std::queue<std::filesystem::path> files_;
    std::string extension_ = ".txt";
    mutable std::mutex queueMutex_;
    std::condition_variable queueEmpty_;
    bool completeScanFlag = false;
};