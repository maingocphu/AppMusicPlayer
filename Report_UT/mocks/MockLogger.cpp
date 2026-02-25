#include "utils/Logger.h"
#include <iostream>

// Mock implementation of Logger to avoid file dependency during tests
Logger& Logger::getInstance() {
    static Logger instance;
    return instance;
}

Logger::Logger() {
    // No-op
}

Logger::~Logger() {
    // No-op
}

void Logger::log(Level level, const std::string& message) {
    // Suppress unused parameter warnings
    (void)level;
    (void)message;
    // Optional: Print to stdout for debugging tests
    // std::cout << "[MOCK LOG] " << message << std::endl;
}

std::string Logger::getLevelString(Level level) {
    (void)level;
    return "MOCK";
}

std::string Logger::getCurrentTime() {
    return "TIME";
}
