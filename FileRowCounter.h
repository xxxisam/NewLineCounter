#pragma once
#include <filesystem>
#include <fstream>
#include <vector>
#include <mutex>

class FileRowCounter {
public:
    void calculateRawCount(const std::filesystem::path& path, uint64_t& counter);
    void processFile(const std::filesystem::path& path);
    void addToCounter(uint64_t value);
    uint64_t getCounter() const; 

private:
    //void findAndSum(unsigned char bufferValue);

    static const char NEW_LINE_CHAR = 0X0A;
    uint64_t counter_ = 0;
    mutable std::mutex counterMutex_;
};