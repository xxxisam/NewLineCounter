#include "FileManager.h"

void FileManager::setExtension(std::string_view ext) 
{
    std::lock_guard<std::mutex> lock(queueMutex_);
    extension_ = ext;
}

void FileManager::scanDirectory(const std::filesystem::path& dirPath) 
{
    std::cout << "Starting scan in: " << dirPath << "\n";

    for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator(dirPath)) 
    {
        if (entry.is_regular_file() && entry.path().extension() == extension_) 
        {
            std::lock_guard<std::mutex> lock(queueMutex_);
            files_.push(entry.path());
            std::cout << "Added file: " << entry.path() << "\n";
            queueEmpty_.notify_one();
        }
    }

    std::lock_guard<std::mutex> lock(queueMutex_);
    completeScanFlag = true;
    queueEmpty_.notify_all();
    std::cout << "Scanning complete\n";
}

std::filesystem::path FileManager::getFile() 
{
    std::unique_lock<std::mutex> lock(queueMutex_);
    queueEmpty_.wait(lock, [this] {
        return !files_.empty() || completeScanFlag;
        });

    if (files_.empty())
    {
        return {};
    }

    auto file = files_.front();
    files_.pop();
    return file;
}

size_t FileManager::getQueueSize() const 
{
    std::lock_guard<std::mutex> lock(queueMutex_);
    return files_.size();
}

bool FileManager::checkScanningComplete() const 
{
    std::lock_guard<std::mutex> lock(queueMutex_);
    return completeScanFlag && files_.empty();
}