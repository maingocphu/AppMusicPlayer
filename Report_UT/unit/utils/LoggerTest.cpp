#include <gtest/gtest.h>
#include "utils/Logger.h"
#include <fstream>
#include <cstdio>

class LoggerTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Clear log file before test
        std::remove("media_player.log");
    }
    
    void TearDown() override {
        // Optional: Keep for inspection or remove
        // std::remove("media_player.log");
    }
    
    // Helper to read log file content
    std::string readLogFile() {
        std::ifstream f("media_player.log");
        if (!f.is_open()) return "";
        std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        return content;
    }
};

TEST_F(LoggerTest, SingletonInstance) {
    Logger& logger1 = Logger::getInstance();
    Logger& logger2 = Logger::getInstance();
    EXPECT_EQ(&logger1, &logger2);
}

TEST_F(LoggerTest, LogWrite) {
    Logger::getInstance().log(Logger::Level::INFO, "Test Message");
    
    // Flush happens on << endl usually
    // We might need a small sleep to ensure FS write if buffer is large, but usually endl flushes.
    
    std::string content = readLogFile();
    EXPECT_TRUE(content.find("Test Message") != std::string::npos);
    EXPECT_TRUE(content.find("[INFO]") != std::string::npos);
    // Timestamp check roughly? Format [YYYY-MM-DD
    EXPECT_TRUE(content.find("[20") != std::string::npos); 
}

TEST_F(LoggerTest, LogLevels) {
    Logger::getInstance().log(Logger::Level::WARNING, "Warning Msg");
    Logger::getInstance().log(Logger::Level::ERROR, "Error Msg");
    Logger::getInstance().log(Logger::Level::DEBUG, "Debug Msg");
    
    std::string content = readLogFile();
    EXPECT_TRUE(content.find("[WARNING]Warning Msg") != std::string::npos);
    EXPECT_TRUE(content.find("[ERROR]Error Msg") != std::string::npos);
    EXPECT_TRUE(content.find("[DEBUG]Debug Msg") != std::string::npos);
}
