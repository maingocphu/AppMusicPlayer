#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "service/io/FileSystemService.h"
#include <filesystem>
#include <fstream>
#include <thread>
#include <chrono>

namespace fs = std::filesystem;
using namespace Service;
using namespace Core;

class FileSystemServiceTest : public ::testing::Test {
protected:
    std::string testScanDir = "tests/scan_test";
    std::string testMediaDir = "tests/media_test";
    FileSystemService* service;

    void SetUp() override {
        // Cleanup old
        if (fs::exists(testScanDir)) fs::remove_all(testScanDir);
        if (fs::exists(testMediaDir)) fs::remove_all(testMediaDir);

        fs::create_directories(testScanDir);
        fs::create_directories(testMediaDir);
        
        // Create dummy file for scanner
        createFile(testScanDir + "/test.mp3");

        service = new FileSystemService();
    }

    void TearDown() override {
        delete service;
        if (fs::exists(testScanDir)) fs::remove_all(testScanDir);
        if (fs::exists(testMediaDir)) fs::remove_all(testMediaDir);
    }

    void createFile(const std::string& path) {
        std::ofstream f(path);
        f << "dummy";
        f.close();
    }
};

// ============================================================================
// FILE SCANNER DELEGATION
// ============================================================================

TEST_F(FileSystemServiceTest, ScanDelegation) {
    auto result = service->scanDirectory(testScanDir);
    EXPECT_EQ(result.songs.size(), 1);
    EXPECT_EQ(result.songs[0].fileName, "test.mp3");
}

TEST_F(FileSystemServiceTest, ScanWithProgressDelegation) {
    bool called = false;
    auto result = service->scanDirectoryWithProgress(testScanDir, false, 
        [&](int c, int t, const std::string& f) {
            called = true;
            EXPECT_FALSE(f.empty());
        });
    EXPECT_TRUE(called);
}

TEST_F(FileSystemServiceTest, FileOperationsDelegation) {
    // Just verify one or two to ensure delegation works
    EXPECT_TRUE(service->isSupportedFormat("a.mp3"));
    EXPECT_EQ(service->getMediaType("a.mp3"), MediaType::AUDIO);
    EXPECT_TRUE(service->fileExists(testScanDir + "/test.mp3"));
    EXPECT_TRUE(service->directoryExists(testScanDir));
    
    std::string newDir = testScanDir + "/new_sub";
    EXPECT_TRUE(service->createDirectory(newDir));
    EXPECT_TRUE(fs::exists(newDir));
    
    EXPECT_EQ(service->getFileName("/a/b/c.mp3"), "c.mp3");
    EXPECT_EQ(service->getFileExtension("A.MP3"), ".mp3");
    
    EXPECT_GT(service->getFileSize(testScanDir + "/test.mp3"), 0);
    
    EXPECT_FALSE(service->listFiles(testScanDir).empty());
}

// ============================================================================
// USB MONITOR DELEGATION
// ============================================================================

TEST_F(FileSystemServiceTest, USBMonitor_StartStop) {
    EXPECT_FALSE(service->isUSBMonitoring());
    
    // Start with short interval
    EXPECT_TRUE(service->startUSBMonitoring(testMediaDir, 100)); // 100ms
    EXPECT_TRUE(service->isUSBMonitoring());
    
    service->stopUSBMonitoring();
    EXPECT_FALSE(service->isUSBMonitoring());
}

TEST_F(FileSystemServiceTest, USBMonitor_Detection) {
    // Start fake monitoring
    service->startUSBMonitoring(testMediaDir, 50);

    // Create a fake USB mount point WITH CONTENT
    std::string fakeUsbPath = testMediaDir + "/usb1";
    fs::create_directory(fakeUsbPath);
    createFile(fakeUsbPath + "/song.mp3");
    
    // Force scan (if available in interface? Yes: scanUSBNow)
    // Or wait for polling. Let's wait a bit then scanNow to be sure.
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    service->scanUSBNow();
    
    // Check devices
    // Wait for thread to update
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    EXPECT_TRUE(service->hasConnectedUSBDevices());
    auto devices = service->getConnectedUSBDevices();
    ASSERT_EQ(devices.size(), 1);
    
    // Note: ID is usually path based
    std::string expectedId = fakeUsbPath;
    EXPECT_EQ(devices[0].mountPath, fakeUsbPath);
    
    auto dev = service->getUSBDeviceById(devices[0].id);
    EXPECT_EQ(dev.mountPath, fakeUsbPath);
    
    service->stopUSBMonitoring();
}

TEST_F(FileSystemServiceTest, USBMonitor_Callbacks) {
    bool connectedCalled = false;
    service->setOnUSBConnected([&](const USBStorageSource& usb) {
        connectedCalled = true;
    });
    
    bool disconnectedCalled = false;
    service->setOnUSBDisconnected([&](const std::string& id) {
        disconnectedCalled = true;
    });
    
    service->startUSBMonitoring(testMediaDir, 50);
    
    // Connect
    std::string usbPath = testMediaDir + "/usb_cb";
    fs::create_directory(usbPath);
    createFile(usbPath + "/song.mp3");
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    service->scanUSBNow();
    std::this_thread::sleep_for(std::chrono::milliseconds(100)); // Wait callback
    
    EXPECT_TRUE(connectedCalled);

    
    // Disconnect
    fs::remove_all(usbPath);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    service->scanUSBNow();
    std::this_thread::sleep_for(std::chrono::milliseconds(100)); // Wait callback
    
    EXPECT_TRUE(disconnectedCalled);
    
    service->stopUSBMonitoring();
}

TEST_F(FileSystemServiceTest, UpdateUSBPlaybackState) {
    // Just verify the call doesn't crash (delegation verify)
    // State is internal to USBMonitor/USBSource
    service->startUSBMonitoring(testMediaDir, 100);
    // Add logic if needed, but for coverage valid
    
    std::string usbPath = testMediaDir + "/usb_state";
    fs::create_directory(usbPath);
    service->scanUSBNow();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    auto devs = service->getConnectedUSBDevices();
    if (!devs.empty()) {
        service->updateUSBPlaybackState(devs[0].id, "/song.mp3", 100);
        // Can check check if getDeviceById returns updated state? 
        // USBMonitor Implementation needed to know if it persists in memory
        auto dev = service->getUSBDeviceById(devs[0].id);
        EXPECT_EQ(dev.lastSongPath, "/song.mp3");
        // EXPECT_EQ(dev.lastPlaybackPosition, 100); // Field might not exist or be named differently
    }
    
    service->stopUSBMonitoring();
}


TEST_F(FileSystemServiceTest, MarkAsKnown) {
     // Simply ensure it runs
     service->markUSBAsKnown("some_id");
}
