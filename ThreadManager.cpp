#include "ThreadManager.h"

ThreadManager::ThreadManager()
    : totalCores_(std::thread::hardware_concurrency())
{
    std::cout << "ThreadManager created with " << totalCores_ << " logical cores\n";
}

void ThreadManager::startProcessing(FileManager& fm, FileRowCounter& frc)
{
    unsigned int threadCount = (totalCores_ <= 1) ? 1 : totalCores_ - 1;
    threads_.reserve(threadCount);

    std::cout << "Creating " << threadCount << " worker threads...\n";

    for (unsigned int i = 0; i < threadCount; ++i)
    {
        threads_.emplace_back([this, &fm, &frc, i] {
            processFiles(fm, frc, i);
            });
        std::cout << "Thread " << i << " created (id: " << threads_.back().get_id() << ")\n";
    }
}

void ThreadManager::processFiles(FileManager& fm, FileRowCounter& frc, int threadId)
{
    std::cout << "[ManagerThread " << threadId << "] started\n";

    while (true)
    {
        std::filesystem::path largeFile;
        {
            std::unique_lock<std::mutex> lock(largeFilesMutex_);
            if (!largeFilesQueue_.empty())
            {
                largeFile = largeFilesQueue_.front();
                largeFilesQueue_.pop();
                std::cout << "[ManagerThread " << threadId << "] took LARGE file from queue: " << largeFile.filename() << "\n";
            }
        }

        if (!largeFile.empty())
        {
            processLargeFileParallel(largeFile, frc, threadId);
            continue;
        }

        auto filePath = fm.getFile();
        if (filePath.empty())
        {
            break;
        }

        auto fileSize = std::filesystem::file_size(filePath);
        std::cout << "[ManagerThread " << threadId << "] processing: "
            << filePath.filename() << " (" << fileSize << " bytes)\n";

        auto startTime = std::chrono::steady_clock::now();

        if (fileSize <= LARGE_FILE_THRESHOLD)
        {
            frc.processFile(filePath);
        }
        else
        {
            std::lock_guard<std::mutex> lock(largeFilesMutex_);
            largeFilesQueue_.push(filePath);
            largeFilesCv_.notify_one();
            std::cout << "[ManagerThread " << threadId << "] queued LARGE file: " << filePath.filename() << "\n";
        }

        auto endTime = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
        std::cout << "[ManagerThread " << threadId << "] finished: "
            << filePath.filename() << " in " << duration.count() << "ms\n";
    }

    std::cout << "[ManagerThread " << threadId << "] completed all files\n";
}

void ThreadManager::processLargeFileParallel(const std::filesystem::path& path, FileRowCounter& frc, int threadId)
{
    uint64_t fileSize = std::filesystem::file_size(path);
    const uint64_t CHUNK_SIZE{ 20 * 1024 * 1024 };
    const unsigned int numChunks = static_cast<unsigned int>((fileSize + CHUNK_SIZE - 1) / CHUNK_SIZE);

    std::cout << "[ManagerThread " << threadId << "] processing LARGE file: " << path.filename()
        << " (" << fileSize << " bytes, " << numChunks << " chunks)\n";

    std::vector<uint64_t> chunkResults(numChunks, 0);
    std::vector<std::jthread> chunkThreads;

    for (unsigned int i = 0; i < numChunks; ++i)
    {
        uint64_t startByte = i * CHUNK_SIZE;
        uint64_t endByte = std::min((i + 1) * CHUNK_SIZE, fileSize);

        chunkThreads.emplace_back([this, path, startByte, endByte, &frc, &result = chunkResults[i], i, threadId]
            {
                auto tid = std::this_thread::get_id();
                std::cout << "[Worker " << tid << "] (from Manager " << threadId << ") -> chunk "
                    << i << " [" << startByte << "-" << endByte << "]\n";

                processLargeFileChunk(path, startByte, endByte, frc, result);

                std::cout << "[Worker " << tid << "] finished chunk " << i
                    << " with " << result << " lines\n";
            });
    }

    for (auto& t : chunkThreads)
    {
        if (t.joinable())
            t.join();
    }

    uint64_t totalLines = 0;
    for (auto c : chunkResults)
        totalLines += c;

    frc.addToCounter(totalLines);

    std::cout << "[ManagerThread " << threadId << "] completed LARGE file: "
        << path.filename() << " (" << totalLines << " lines)\n";
}

void ThreadManager::processLargeFileChunk( const std::filesystem::path& path, uint64_t start, uint64_t end, FileRowCounter& frc, uint64_t& result)
{
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open())
    {
        std::cerr << "Failed to open file: " << path << "\n";
        return;
    }

    file.seekg(start);

    std::vector<unsigned char> buffer(4096);
    uint64_t bytesProcessed = 0;
    uint64_t totalBytes = end - start;

    while (bytesProcessed < totalBytes)
    {
        size_t toRead = std::min(buffer.size(), totalBytes - bytesProcessed);
        file.read(reinterpret_cast<char*>(buffer.data()), toRead);
        size_t bytesRead = file.gcount();

        for (size_t i = 0; i < bytesRead; ++i)
        {
            if (buffer[i] == '\n')
                ++result;
        }

        bytesProcessed += bytesRead;
    }
}

void ThreadManager::waitComplete()
{
    std::cout << "Waiting for all threads to complete...\n";
    threads_.clear();
    std::cout << "All threads completed\n";
}