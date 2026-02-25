#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "service/io/FileScanner.h"
#include <filesystem>
#include <fstream>
#include <thread>

namespace fs = std::filesystem;
using namespace Service;
using namespace Core;

class FileScannerTest : public ::testing::Test {
protected:
    std::string testDir = "tests/scan_test";
    FileScanner scanner;

    void SetUp() override {
        if (fs::exists(testDir)) {
            fs::remove_all(testDir);
        }
        fs::create_directories(testDir);
        fs::create_directories(testDir + "/subdir");
        
        // Create dummies
        createFile("root1.mp3");
        createFile("root2.mp4");
        createFile("root.txt"); // Skipped
        createFile("subdir/sub.flac");
        createFile("subdir/sub.jpg"); // Skipped
    }

    void TearDown() override {
        if (fs::exists(testDir)) {
            fs::remove_all(testDir);
        }
    }

    void createFile(const std::string& relPath) {
        std::ofstream f(testDir + "/" + relPath);
        f << "dummy content";
        f.close();
    }
};

TEST_F(FileScannerTest, ScanRecursive) {
    auto result = scanner.scanDirectory(testDir, true);
    
    // root1.mp3, root2.mp4, sub.flac = 3 media files
    EXPECT_EQ(result.songs.size(), 3);
    EXPECT_EQ(result.totalFiles, 5); // mp3, mp4, txt, flac, jpg
    EXPECT_EQ(result.skippedFiles, 2); // txt, jpg
    EXPECT_EQ(result.audioFiles, 2); // mp3, flac
    EXPECT_EQ(result.videoFiles, 1); // mp4
}

TEST_F(FileScannerTest, ScanNonRecursive) {
    auto result = scanner.scanDirectory(testDir, false);
    
    // root1.mp3, root2.mp4
    EXPECT_EQ(result.songs.size(), 2);
    EXPECT_EQ(result.totalFiles, 3); // mp3, mp4, txt
    EXPECT_EQ(result.skippedFiles, 1); // txt
}

TEST_F(FileScannerTest, ScanWithProgress) {
    int callbackCalls = 0;
    int lastCount = 0;
    
    auto result = scanner.scanDirectoryWithProgress(testDir, true, 
        [&](int current, int total, const std::string& file) {
            callbackCalls++;
            lastCount = current;
            EXPECT_EQ(total, 5);
            EXPECT_FALSE(file.empty());
        });
        
    EXPECT_EQ(callbackCalls, 5);
    EXPECT_EQ(lastCount, 5);
}

TEST_F(FileScannerTest, ScanInvalidDirectory) {
    auto result = scanner.scanDirectory(testDir + "/nonexistent");
    EXPECT_EQ(result.songs.size(), 0);
}

TEST_F(FileScannerTest, FileOperations) {
    // Tests for utility methods
    EXPECT_TRUE(scanner.isSupportedFormat("file.mp3"));
    EXPECT_TRUE(scanner.isSupportedFormat("file.MP4"));
    EXPECT_FALSE(scanner.isSupportedFormat("file.txt"));
    
    EXPECT_EQ(scanner.getMediaType("file.mp3"), MediaType::AUDIO);
    EXPECT_EQ(scanner.getMediaType("file.mp4"), MediaType::VIDEO);
    EXPECT_EQ(scanner.getMediaType("file.txt"), MediaType::UNKNOWN);
    
    EXPECT_TRUE(scanner.fileExists(testDir + "/root1.mp3"));
    EXPECT_FALSE(scanner.fileExists(testDir + "/missing.mp3"));
    
    EXPECT_TRUE(scanner.directoryExists(testDir));
    EXPECT_FALSE(scanner.directoryExists(testDir + "/missing"));
    
    EXPECT_EQ(scanner.getFileName("/path/to/file.ext"), "file.ext");
    EXPECT_EQ(scanner.getFileExtension("File.MP3"), ".mp3"); // Lowercased
}

TEST_F(FileScannerTest, CreateDirectory) {
    std::string newDir = testDir + "/new_subdir";
    EXPECT_TRUE(scanner.createDirectory(newDir));
    EXPECT_TRUE(fs::exists(newDir));
    
    // Create existing returns true
    EXPECT_TRUE(scanner.createDirectory(newDir));
}

TEST_F(FileScannerTest, ListFilesAndDirs) {
    auto files = scanner.listFiles(testDir);
    // Should return absolute paths, count = 3 (root files)
    EXPECT_EQ(files.size(), 3);
    
    auto dirs = scanner.listDirectories(testDir);
    EXPECT_EQ(dirs.size(), 1); // Only subdir
}

TEST_F(FileScannerTest, GetFileSize) {
    std::string path = testDir + "/root1.mp3";
    // "dummy content" is 13 chars
    EXPECT_EQ(scanner.getFileSize(path), 13);
    EXPECT_EQ(scanner.getFileSize(testDir + "/missing"), -1);
}

TEST_F(FileScannerTest, ListDirectories_Empty) {
    fs::create_directory(testDir + "/empty");
    auto dirs = scanner.listDirectories(testDir + "/empty");
    EXPECT_TRUE(dirs.empty());
}

TEST_F(FileScannerTest, Scan_EmptyDirectory) {
    fs::create_directory(testDir + "/empty");
    auto result = scanner.scanDirectory(testDir + "/empty");
    EXPECT_EQ(result.totalFiles, 0);
}

TEST_F(FileScannerTest, Scan_PermissionDenied) {
    // Attempt to scan a directory with no permissions
    // Note: This might fail if running as root or FS doesn't support it standardly
    std::string noPermDir = testDir + "/noperm";
    fs::create_directory(noPermDir);
    fs::permissions(noPermDir, fs::perms::none);
    
    // Should handle exception and log error, returning empty result
    auto result = scanner.scanDirectory(noPermDir);
    EXPECT_EQ(result.totalFiles, 0);
    
    // Cleanup permissions
    fs::permissions(noPermDir, fs::perms::all);
}

TEST_F(FileScannerTest, ListFiles_NonExistent) {
    auto files = scanner.listFiles(testDir + "/nonexistent");
    EXPECT_TRUE(files.empty());
}

TEST_F(FileScannerTest, ListDirectories_NonExistent) {
    auto dirs = scanner.listDirectories(testDir + "/nonexistent");
    EXPECT_TRUE(dirs.empty());
}


TEST_F(FileScannerTest, CreateDirectory_PermissionError) {
    // Attempt to create inside a read-only dir (if supported by FS)
    // Or create in a root path without permissions
    if (getuid() != 0) { // Skip if root
        EXPECT_FALSE(scanner.createDirectory("/root/test_scanner_fail"));
    }
}
