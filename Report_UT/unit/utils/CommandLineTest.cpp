#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "utils/CommandLine.h"
#include <vector>
#include <string>

using namespace Utils;

class CommandLineTest : public ::testing::Test {
protected:
    // Helper to run parse with vector of strings
    void runParse(const std::vector<std::string>& args) {
        std::vector<char*> argv;
        for (const auto& arg : args) {
            argv.push_back(const_cast<char*>(arg.c_str()));
        }
        CommandLine::parse(argv.size(), argv.data());
    }
};

TEST_F(CommandLineTest, PrintBanner) {
    testing::internal::CaptureStdout();
    CommandLine::printBanner();
    std::string output = testing::internal::GetCapturedStdout();
    
    EXPECT_THAT(output, ::testing::HasSubstr("MEDIA PLAYER LINUX"));
    EXPECT_THAT(output, ::testing::HasSubstr("Version: 1.0.0"));
}

TEST_F(CommandLineTest, PrintUsage) {
    testing::internal::CaptureStdout();
    CommandLine::printUsage();
    std::string output = testing::internal::GetCapturedStdout();
    
    EXPECT_THAT(output, ::testing::HasSubstr("Usage: MediaApp"));
    EXPECT_THAT(output, ::testing::HasSubstr("--help"));
    EXPECT_THAT(output, ::testing::HasSubstr("--version"));
}

TEST_F(CommandLineTest, Parse_NoArgs) {
    // Should not exit
    std::vector<std::string> args = {"./app"};
    runParse(args);
    // Implicit success if no crash/exit
}

TEST_F(CommandLineTest, Parse_IgnoredArgs) {
    // Should ignore unknown args
    std::vector<std::string> args = {"./app", "--unknown", "foo"};
    runParse(args);
}

// Death tests for exit(0)
TEST_F(CommandLineTest, Parse_Help_Short) {
    std::vector<std::string> args = {"./app", "-h"};
    
    EXPECT_EXIT({
        runParse(args);
    }, ::testing::ExitedWithCode(0), "");
}

TEST_F(CommandLineTest, Parse_Help_Long) {
    std::vector<std::string> args = {"./app", "--help"};
    
    EXPECT_EXIT({
        runParse(args);
    }, ::testing::ExitedWithCode(0), "");
}

TEST_F(CommandLineTest, Parse_Version_Short) {
    std::vector<std::string> args = {"./app", "-v"};
    
    EXPECT_EXIT({
        runParse(args);
    }, ::testing::ExitedWithCode(0), "");
}

TEST_F(CommandLineTest, Parse_Version_Long) {
    std::vector<std::string> args = {"./app", "--version"};
    
    EXPECT_EXIT({
        runParse(args);
    }, ::testing::ExitedWithCode(0), "");
}
