#include "include/utils/CommandLine.h"
#include <iostream>
#include <cstring>

namespace Utils {

void CommandLine::parse(int argc, char** argv) {
    // Basic argument parsing
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            printUsage();
            exit(0);
        } else if (strcmp(argv[i], "--version") == 0 || strcmp(argv[i], "-v") == 0) {
            printBanner();
            exit(0);
        }
        // Add more args here
    }
}

void CommandLine::printBanner() {
    std::cout << "===========================================" << std::endl;
    std::cout << "   MEDIA PLAYER LINUX - MOCK PROJECT       " << std::endl;
    std::cout << "   Version: 0.5.2                          " << std::endl;
    std::cout << "===========================================" << std::endl;
}

void CommandLine::printUsage() {
    printBanner();
    std::cout << "Usage: MediaApp [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  -h, --help      Show this help message" << std::endl;
    std::cout << "  -v, --version   Show version information" << std::endl;
}

} // namespace Utils
