/**
 * @file LinuxSystemIOTest.cpp
 * @brief Unit tests for LinuxSystemIO service class
 * 
 * Since LinuxSystemIO is a thin wrapper around system calls,
 * these tests verify basic functionality without mocking the OS.
 */

#include <gtest/gtest.h>
#include <fstream>
#include <filesystem>
#include <fcntl.h>
#include <unistd.h>
#include "service/io/LinuxSystemIO.h"

namespace Service {
namespace Test {

namespace fs = std::filesystem;

class LinuxSystemIOTest : public ::testing::Test {
protected:
    LinuxSystemIO io_;
    std::string testFilePath_;
    
    void SetUp() override {
        testFilePath_ = "/tmp/linuxsystemio_test_" + std::to_string(getpid()) + ".txt";
        
        // Create test file
        std::ofstream file(testFilePath_);
        file << "Hello, World!";
        file.close();
    }
    
    void TearDown() override {
        if (fs::exists(testFilePath_)) {
            fs::remove(testFilePath_);
        }
    }
};

// ===========================================
// open() Tests
// ===========================================

TEST_F(LinuxSystemIOTest, Open_ExistingFile_ReturnsValidFd) {
    int fd = io_.open(testFilePath_.c_str(), O_RDONLY);
    
    EXPECT_GE(fd, 0);
    
    if (fd >= 0) {
        io_.close(fd);
    }
}

TEST_F(LinuxSystemIOTest, Open_NonExistentFile_ReturnsNegative) {
    int fd = io_.open("/nonexistent/path/to/file.txt", O_RDONLY);
    
    EXPECT_LT(fd, 0);
}

TEST_F(LinuxSystemIOTest, Open_ReadWrite_Works) {
    int fd = io_.open(testFilePath_.c_str(), O_RDWR);
    
    EXPECT_GE(fd, 0);
    
    if (fd >= 0) {
        io_.close(fd);
    }
}

// ===========================================
// close() Tests
// ===========================================

TEST_F(LinuxSystemIOTest, Close_ValidFd_ReturnsZero) {
    int fd = io_.open(testFilePath_.c_str(), O_RDONLY);
    ASSERT_GE(fd, 0);
    
    int result = io_.close(fd);
    
    EXPECT_EQ(result, 0);
}

TEST_F(LinuxSystemIOTest, Close_InvalidFd_ReturnsNegative) {
    int result = io_.close(-1);
    
    EXPECT_LT(result, 0);
}

// ===========================================
// read() Tests
// ===========================================

TEST_F(LinuxSystemIOTest, Read_FromFile_ReturnsData) {
    int fd = io_.open(testFilePath_.c_str(), O_RDONLY);
    ASSERT_GE(fd, 0);
    
    char buffer[256] = {0};
    ssize_t bytesRead = io_.read(fd, buffer, sizeof(buffer) - 1);
    
    EXPECT_GT(bytesRead, 0);
    EXPECT_STREQ(buffer, "Hello, World!");
    
    io_.close(fd);
}

TEST_F(LinuxSystemIOTest, Read_InvalidFd_ReturnsNegative) {
    char buffer[10];
    ssize_t bytesRead = io_.read(-1, buffer, sizeof(buffer));
    
    EXPECT_LT(bytesRead, 0);
}

// ===========================================
// write() Tests
// ===========================================

TEST_F(LinuxSystemIOTest, Write_ToFile_WritesData) {
    std::string writeTestFile = testFilePath_ + ".write";
    int fd = io_.open(writeTestFile.c_str(), O_WRONLY | O_CREAT | O_TRUNC);
    ASSERT_GE(fd, 0);
    
    const char* data = "Test Data";
    ssize_t bytesWritten = io_.write(fd, data, strlen(data));
    
    EXPECT_EQ(bytesWritten, static_cast<ssize_t>(strlen(data)));
    
    io_.close(fd);
    
    // Verify
    std::ifstream infile(writeTestFile);
    std::string content;
    std::getline(infile, content);
    EXPECT_EQ(content, "Test Data");
    
    fs::remove(writeTestFile);
}

TEST_F(LinuxSystemIOTest, Write_InvalidFd_ReturnsNegative) {
    ssize_t result = io_.write(-1, "test", 4);
    
    EXPECT_LT(result, 0);
}

// ===========================================
// access() Tests
// ===========================================

TEST_F(LinuxSystemIOTest, Access_ExistingFile_ReturnsZero) {
    int result = io_.access(testFilePath_.c_str(), F_OK);
    
    EXPECT_EQ(result, 0);
}

TEST_F(LinuxSystemIOTest, Access_NonExistentFile_ReturnsNegative) {
    int result = io_.access("/nonexistent/file.txt", F_OK);
    
    EXPECT_LT(result, 0);
}

TEST_F(LinuxSystemIOTest, Access_ReadPermission_Works) {
    int result = io_.access(testFilePath_.c_str(), R_OK);
    
    EXPECT_EQ(result, 0);
}

// ===========================================
// fcntl() Tests
// ===========================================

TEST_F(LinuxSystemIOTest, Fcntl_GetFlags_Works) {
    int fd = io_.open(testFilePath_.c_str(), O_RDONLY);
    ASSERT_GE(fd, 0);
    
    int flags = io_.fcntl(fd, F_GETFL, 0);
    
    EXPECT_GE(flags, 0);
    
    io_.close(fd);
}

TEST_F(LinuxSystemIOTest, Fcntl_InvalidFd_ReturnsNegative) {
    int result = io_.fcntl(-1, F_GETFL, 0);
    
    EXPECT_LT(result, 0);
}

// ===========================================
// termios Functions Tests (using pseudo-terminal)
// ===========================================

TEST_F(LinuxSystemIOTest, Tcgetattr_InvalidFd_ReturnsNegative) {
    struct termios tio;
    int result = io_.tcgetattr(-1, &tio);
    
    EXPECT_LT(result, 0);
}

TEST_F(LinuxSystemIOTest, Tcsetattr_InvalidFd_ReturnsNegative) {
    struct termios tio;
    memset(&tio, 0, sizeof(tio));
    
    int result = io_.tcsetattr(-1, TCSANOW, &tio);
    
    EXPECT_LT(result, 0);
}

TEST_F(LinuxSystemIOTest, Cfsetispeed_Works) {
    struct termios tio;
    memset(&tio, 0, sizeof(tio));
    
    int result = io_.cfsetispeed(&tio, B9600);
    
    EXPECT_EQ(result, 0);
}

TEST_F(LinuxSystemIOTest, Cfsetospeed_Works) {
    struct termios tio;
    memset(&tio, 0, sizeof(tio));
    
    int result = io_.cfsetospeed(&tio, B9600);
    
    EXPECT_EQ(result, 0);
}

TEST_F(LinuxSystemIOTest, Tcflush_InvalidFd_ReturnsNegative) {
    int result = io_.tcflush(-1, TCIFLUSH);
    
    EXPECT_LT(result, 0);
}

TEST_F(LinuxSystemIOTest, Tcdrain_InvalidFd_ReturnsNegative) {
    int result = io_.tcdrain(-1);
    
    EXPECT_LT(result, 0);
}

// ===========================================
// ioctl() Tests
// ===========================================

TEST_F(LinuxSystemIOTest, Ioctl_InvalidFd_ReturnsNegative) {
    int result = io_.ioctl(-1, 0, nullptr);
    
    EXPECT_LT(result, 0);
}

} // namespace Test
} // namespace Service
