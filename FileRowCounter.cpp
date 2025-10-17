#include "FileRowCounter.h"

void FileRowCounter::calculateRawCount(const std::filesystem::path& path, uint64_t& counter) 
{
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open())
    {
        return;
    }

    std::vector<unsigned char> buffer(4096);

    while (file.read(reinterpret_cast<char*>(buffer.data()), buffer.size())) 
    {
        for (size_t i = 0; i < static_cast<size_t>(file.gcount()); ++i) 
        {
            if (buffer[i] == NEW_LINE_CHAR) 
            {
                ++counter;
            }
        }
    }

    if (file.gcount() > 0) 
    {
        for (size_t i = 0; i < static_cast<size_t>(file.gcount()); ++i) 
        {
            if (buffer[i] == NEW_LINE_CHAR) 
            {
                ++counter;
            }
        }
    } 

    if (counter == 0 && std::filesystem::file_size(path) > 0) 
    {
        counter = 1;
    }
    else if (std::filesystem::file_size(path) > 0) 
    {
        counter += 1;
    }
}

void FileRowCounter::processFile(const std::filesystem::path& path) 
{
    uint64_t localCounter(0);
    calculateRawCount(path, localCounter);

    std::lock_guard<std::mutex> lock(counterMutex_);
    counter_ += localCounter;
}

void FileRowCounter::addToCounter(uint64_t value) 
{
    std::lock_guard<std::mutex> lock(counterMutex_);
    counter_ += value;
}

uint64_t FileRowCounter::getCounter() const 
{
    std::lock_guard<std::mutex> lock(counterMutex_);
    return counter_;
}

/*void FileRowCounter::findAndSum(unsigned char bufferValue)
{
    if (bufferValue == NEW_LINE_CHAR)
    {
        ++counter_;
    }
}*/
