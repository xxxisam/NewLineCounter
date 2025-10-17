#include "Controller.h"
#include <iostream>
#include <thread>

std::string Controller::inputDirectory()
{
    std::string folder;
    std::cout << "Enter folder path: ";
    std::getline(std::cin, folder);
    return folder;
}

void Controller::run()
{
    std::string folder = inputDirectory();
    std::cout << "Scanning folder: " << folder << std::endl;

    std::jthread scanner([&] {
        fileManager_.scanDirectory(folder);
        });

    threadManager_.startProcessing(fileManager_, fileCounter_);

    threadManager_.waitComplete();

    std::cout << "\nTotal LINES: " << fileCounter_.getCounter() << "\n";
    std::cout << "Press Enter to exit...";
    std::cin.get();
}