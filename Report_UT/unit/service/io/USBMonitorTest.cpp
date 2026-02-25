#include "gtest/gtest.h"
#include "gmock/gmock.h"
#include "service/io/USBMonitor.h"
#include <filesystem>
#include <fstream>
#include <thread>
#include <chrono>

namespace fs = std::filesystem;
using namespace Service;
using namespace testing;

class USBMonitorTest : public Test {
protected:
    std::string testMountBase = "test_media";
    std::string dataDir = "data";

    void SetUp() override {
        // Prepare environment
        if (fs::exists(testMountBase)) fs::remove_all(testMountBase);
        fs::create_directories(testMountBase);

        if (fs::exists(dataDir)) fs::remove_all(dataDir);
        fs::create_directories(dataDir);
    }

    void TearDown() override {
        // Cleanup
        if (fs::exists(testMountBase)) fs::remove_all(testMountBase);
        if (fs::exists(dataDir)) fs::remove_all(dataDir);
    }

    // Helper to create a fake USB device structure
    void createUSBDevice(const std::string& usbName, const std::string& subDir = "", bool createContent = true) {
        std::string path = testMountBase + "/" + usbName;
        if (!subDir.empty()) {
             path += "/" + subDir;
        }
        fs::create_directories(path);
        if (createContent) {
            std::ofstream f(path + "/song.mp3");
            f << "content";
            f.close();
        }
    }
    
    // Helper to create a "user" folder structure like /media/user/device
    void createUserUSBDevice(const std::string& user, const std::string& device, bool createContent = true) {
        std::string path = testMountBase + "/" + user + "/" + device;
        fs::create_directories(path);
        if (createContent) {
             std::ofstream f(path + "/song.mp3");
             f << "content";
             f.close();
        }
    }
};

TEST_F(USBMonitorTest, InitialState_IsNotMonitoring) {
    USBMonitor monitor;
    EXPECT_FALSE(monitor.isMonitoring());
    EXPECT_FALSE(monitor.hasConnectedDevices());
}

TEST_F(USBMonitorTest, StartMonitoring_Success) {
    USBMonitor monitor;
    EXPECT_TRUE(monitor.startMonitoring(testMountBase, 100)); // Short interval for test
    EXPECT_TRUE(monitor.isMonitoring());
    monitor.stopMonitoring();
}

TEST_F(USBMonitorTest, StartMonitoring_AlreadyRunning) {
    USBMonitor monitor;
    EXPECT_TRUE(monitor.startMonitoring(testMountBase, 100));
    EXPECT_FALSE(monitor.startMonitoring(testMountBase, 100)); // Should fail
    monitor.stopMonitoring();
}

TEST_F(USBMonitorTest, StartMonitoring_PathNotExist) {
    USBMonitor monitor;
    // USBMonitor just logs a warning but starts anyway
    EXPECT_TRUE(monitor.startMonitoring("non_existent_path", 100));
    EXPECT_TRUE(monitor.isMonitoring());
    monitor.stopMonitoring();
}

TEST_F(USBMonitorTest, StopMonitoring_StopsThread) {
    USBMonitor monitor;
    monitor.startMonitoring(testMountBase, 100);
    monitor.stopMonitoring();
    EXPECT_FALSE(monitor.isMonitoring());
}

TEST_F(USBMonitorTest, ScanNow_DetectsDirectMount) {
    createUSBDevice("DirectUSB");
    
    USBMonitor monitor;
    // Set mock monitoring path
    monitor.startMonitoring(testMountBase, 1000); 
    
    // Manually trigger scan to avoid timing issues with thread
    monitor.scanNow();
    
    EXPECT_TRUE(monitor.hasConnectedDevices());
    auto devices = monitor.getConnectedDevices();
    ASSERT_EQ(devices.size(), 1);
    EXPECT_EQ(devices[0].name, "DirectUSB");
    EXPECT_TRUE(devices[0].isNew);
    
    monitor.stopMonitoring();
}

TEST_F(USBMonitorTest, ScanNow_DetectsUserMount) {
    createUserUSBDevice("User1", "DeviceA");
    
    USBMonitor monitor;
    monitor.startMonitoring(testMountBase, 1000);
    monitor.scanNow();
    
    auto devices = monitor.getConnectedDevices();
    ASSERT_EQ(devices.size(), 1);
    // Path should be .../User1/DeviceA
    // Expect name to be DeviceA
    EXPECT_EQ(devices[0].name, "DeviceA");
    
    monitor.stopMonitoring();
}

TEST_F(USBMonitorTest, ScanNow_IgnoresEmptyFolder) {
    createUSBDevice("EmptyUSB", "", false); // No content
    
    USBMonitor monitor;
    monitor.startMonitoring(testMountBase, 1000);
    monitor.scanNow();
    
    EXPECT_FALSE(monitor.hasConnectedDevices());
    monitor.stopMonitoring();
}

TEST_F(USBMonitorTest, ScanNow_IgnoresDotFiles) {
    createUSBDevice(".HiddenUSB");
    
    USBMonitor monitor;
    monitor.startMonitoring(testMountBase, 1000);
    monitor.scanNow();
    
    EXPECT_FALSE(monitor.hasConnectedDevices());
    monitor.stopMonitoring();
}

TEST_F(USBMonitorTest, ScanNow_HandlesDisconnection) {
    createUSBDevice("USB_To_Remove");
    
    USBMonitor monitor;
    monitor.startMonitoring(testMountBase, 1000);
    monitor.scanNow();
    ASSERT_TRUE(monitor.hasConnectedDevices());
    
    // Remove the device
    fs::remove_all(testMountBase + "/USB_To_Remove");
    
    monitor.scanNow();
    EXPECT_FALSE(monitor.hasConnectedDevices());
    
    monitor.stopMonitoring();
}

TEST_F(USBMonitorTest, Callbacks_AreTriggered) {
    createUSBDevice("CallbackUSB");
    
    USBMonitor monitor;
    
    bool connectedCalled = false;
    bool disconnectedCalled = false;
    
    monitor.setOnConnected([&](const Core::USBStorageSource& usb) {
        connectedCalled = true;
        EXPECT_EQ(usb.name, "CallbackUSB");
    });
    
    monitor.setOnDisconnected([&](const std::string& id) {
        disconnectedCalled = true;
    });
    
    monitor.startMonitoring(testMountBase, 1000);
    monitor.scanNow();
    EXPECT_TRUE(connectedCalled);
    
    fs::remove_all(testMountBase + "/CallbackUSB");
    monitor.scanNow();
    EXPECT_TRUE(disconnectedCalled);
    
    monitor.stopMonitoring();
}

TEST_F(USBMonitorTest, UpdatePlaybackState) {
    createUSBDevice("PlaybackUSB");
    USBMonitor monitor;
    monitor.startMonitoring(testMountBase, 1000);
    monitor.scanNow();
    
    auto devices = monitor.getConnectedDevices();
    ASSERT_FALSE(devices.empty());
    std::string id = devices[0].id; // path
    
    monitor.updatePlaybackState(id, "/path/to/song.mp3", 123);
    
    // Verify state
    Core::USBStorageSource device = monitor.getDeviceById(id);
    EXPECT_EQ(device.lastSongPath, "/path/to/song.mp3");
    EXPECT_EQ(device.lastPositionSeconds, 123);
    
    monitor.stopMonitoring();
}

TEST_F(USBMonitorTest, GetDeviceById_NotFound) {
    USBMonitor monitor;
    auto device = monitor.getDeviceById("invalid_id");
    EXPECT_TRUE(device.id.empty());
}

TEST_F(USBMonitorTest, KnownDevices_SaveLoad) {
    // 1. Start monitor, find a device
    createUSBDevice("KnownUSB");
    {
        USBMonitor monitor;
        monitor.startMonitoring(testMountBase, 1000);
        monitor.scanNow();
        
        auto devices = monitor.getConnectedDevices();
        ASSERT_FALSE(devices.empty());
        EXPECT_TRUE(devices[0].isNew);
        
        // Mark as known
        monitor.markAsKnown(devices[0].id);
        
        // Verify in memory
        devices = monitor.getConnectedDevices();
        EXPECT_FALSE(devices[0].isNew);
        
        monitor.stopMonitoring();
    } // monitor destroyed, should save to data/known_usb.txt
    
    // 2. Create new monitor, should load known devices
    {
        USBMonitor monitor2;
        // Check if loaded (we can't access private members directly, but we can verify behavior)
        monitor2.startMonitoring(testMountBase, 1000);
        monitor2.scanNow();
        
        auto devices = monitor2.getConnectedDevices();
        ASSERT_FALSE(devices.empty());
        EXPECT_FALSE(devices[0].isNew); // Should be known now
    }
}
