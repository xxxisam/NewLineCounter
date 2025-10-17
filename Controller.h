#pragma once
#include "FileManager.h"
#include "FileRowCounter.h"
#include "ThreadManager.h"

class Controller {
public:
    void run();

private:
    std::string inputDirectory();

    FileManager fileManager_;
    FileRowCounter fileCounter_;
    ThreadManager threadManager_;
};