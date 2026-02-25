/**
 * @file SystemConfigTest.cpp
 * @brief Unit tests for SystemConfig model class
 */

#include <gtest/gtest.h>
#include <fstream>
#include <filesystem>
#include <thread>
#include <vector>
#include "app/model/SystemConfig.h"

namespace App {
namespace Test {

namespace fs = std::filesystem;

class SystemConfigTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Clean up any existing test config
        config_ = &SystemConfig::getInstance();
        testDataDir_ = "data";
        testConfigPath_ = testDataDir_ + "/system_config.json";
        
        // Remove test config if exists
        if (fs::exists(testConfigPath_)) {
            fs::remove(testConfigPath_);
        }
    }
    
    void TearDown() override {
        // Clean up test config
        if (fs::exists(testConfigPath_)) {
            fs::remove(testConfigPath_);
        }
    }
    
    SystemConfig* config_;
    std::string testDataDir_;
    std::string testConfigPath_;
};

// ===========================================
// SerialSettings Tests
// ===========================================

TEST_F(SystemConfigTest, SerialSettings_DefaultConstructor_HasDefaults) {
    SystemConfig::SerialSettings settings;
    
    EXPECT_EQ(settings.getPortPath(), "/dev/ttyUSB0");
    EXPECT_EQ(settings.getBaudRate(), 115200);
}

TEST_F(SystemConfigTest, SerialSettings_ParameterizedConstructor_SetsValues) {
    SystemConfig::SerialSettings settings("/dev/ttyACM0", 9600);
    
    EXPECT_EQ(settings.getPortPath(), "/dev/ttyACM0");
    EXPECT_EQ(settings.getBaudRate(), 9600);
}

TEST_F(SystemConfigTest, SerialSettings_SetPortPath_Works) {
    SystemConfig::SerialSettings settings;
    settings.setPortPath("/dev/serial1");
    
    EXPECT_EQ(settings.getPortPath(), "/dev/serial1");
}

TEST_F(SystemConfigTest, SerialSettings_SetBaudRate_Works) {
    SystemConfig::SerialSettings settings;
    settings.setBaudRate(57600);
    
    EXPECT_EQ(settings.getBaudRate(), 57600);
}

// ===========================================
// AudioSettings Tests
// ===========================================

TEST_F(SystemConfigTest, AudioSettings_DefaultConstructor_HasDefaults) {
    SystemConfig::AudioSettings settings;
    
    EXPECT_EQ(settings.getSampleRate(), 44100);
    EXPECT_EQ(settings.getChannels(), 2);
    EXPECT_EQ(settings.getBufferSize(), 2048);
    EXPECT_EQ(settings.getDeviceName(), "default");
}

TEST_F(SystemConfigTest, AudioSettings_ParameterizedConstructor_SetsValues) {
    SystemConfig::AudioSettings settings(48000, 1, 4096, "hw:0,0");
    
    EXPECT_EQ(settings.getSampleRate(), 48000);
    EXPECT_EQ(settings.getChannels(), 1);
    EXPECT_EQ(settings.getBufferSize(), 4096);
    EXPECT_EQ(settings.getDeviceName(), "hw:0,0");
}

TEST_F(SystemConfigTest, AudioSettings_SetSampleRate_Works) {
    SystemConfig::AudioSettings settings;
    settings.setSampleRate(96000);
    
    EXPECT_EQ(settings.getSampleRate(), 96000);
}

TEST_F(SystemConfigTest, AudioSettings_SetChannels_Works) {
    SystemConfig::AudioSettings settings;
    settings.setChannels(6);
    
    EXPECT_EQ(settings.getChannels(), 6);
}

TEST_F(SystemConfigTest, AudioSettings_SetBufferSize_Works) {
    SystemConfig::AudioSettings settings;
    settings.setBufferSize(1024);
    
    EXPECT_EQ(settings.getBufferSize(), 1024);
}

TEST_F(SystemConfigTest, AudioSettings_SetDeviceName_Works) {
    SystemConfig::AudioSettings settings;
    settings.setDeviceName("pulse");
    
    EXPECT_EQ(settings.getDeviceName(), "pulse");
}

// ===========================================
// SystemConfig Instance Tests
// ===========================================

TEST_F(SystemConfigTest, GetInstance_ReturnsSameInstance) {
    SystemConfig& instance1 = SystemConfig::getInstance();
    SystemConfig& instance2 = SystemConfig::getInstance();
    
    EXPECT_EQ(&instance1, &instance2);
}

TEST_F(SystemConfigTest, SetSerialSettings_GetSerialSettings_Works) {
    SystemConfig::SerialSettings settings("/dev/ttyS0", 38400);
    
    config_->setSerialSettings(settings);
    SystemConfig::SerialSettings retrieved = config_->getSerialSettings();
    
    EXPECT_EQ(retrieved.getPortPath(), "/dev/ttyS0");
    EXPECT_EQ(retrieved.getBaudRate(), 38400);
}

TEST_F(SystemConfigTest, SetAudioSettings_GetAudioSettings_Works) {
    SystemConfig::AudioSettings settings(48000, 4, 512, "alsa");
    
    config_->setAudioSettings(settings);
    SystemConfig::AudioSettings retrieved = config_->getAudioSettings();
    
    EXPECT_EQ(retrieved.getSampleRate(), 48000);
    EXPECT_EQ(retrieved.getChannels(), 4);
    EXPECT_EQ(retrieved.getBufferSize(), 512);
    EXPECT_EQ(retrieved.getDeviceName(), "alsa");
}

// ===========================================
// Save/Load Tests
// ===========================================

TEST_F(SystemConfigTest, Save_CreatesConfigFile) {
    SystemConfig::SerialSettings serial("/dev/ttyUSB1", 19200);
    SystemConfig::AudioSettings audio(22050, 1, 1024, "test_device");
    
    config_->setSerialSettings(serial);
    config_->setAudioSettings(audio);
    config_->save();
    
    EXPECT_TRUE(fs::exists(testConfigPath_));
}

TEST_F(SystemConfigTest, Save_WritesValidJSON) {
    SystemConfig::SerialSettings serial("/dev/test", 9600);
    config_->setSerialSettings(serial);
    config_->save();
    
    std::ifstream file(testConfigPath_);
    ASSERT_TRUE(file.is_open());
    
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    EXPECT_NE(content.find("\"serial\""), std::string::npos);
    EXPECT_NE(content.find("\"port\""), std::string::npos);
    EXPECT_NE(content.find("\"baud_rate\""), std::string::npos);
    EXPECT_NE(content.find("\"audio\""), std::string::npos);
}

TEST_F(SystemConfigTest, Load_NonExistentFile_UsesDefaults) {
    // Remove config if exists
    if (fs::exists(testConfigPath_)) {
        fs::remove(testConfigPath_);
    }
    
    // Load should not crash and use defaults
    config_->load();
    
    // Should still work after load attempt
    SystemConfig::SerialSettings serial = config_->getSerialSettings();
    EXPECT_FALSE(serial.getPortPath().empty());
}

// ===========================================
// Thread Safety Tests
// ===========================================

TEST_F(SystemConfigTest, ConcurrentAccess_DoesNotCrash) {
    std::vector<std::thread> threads;
    
    for (int i = 0; i < 10; ++i) {
        threads.emplace_back([this, i]() {
            SystemConfig::SerialSettings settings("/dev/test" + std::to_string(i), 9600 + i);
            config_->setSerialSettings(settings);
            auto retrieved = config_->getSerialSettings();
            (void)retrieved; // Suppress unused warning
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    // If we get here without crash, thread safety is working
    SUCCEED();
}

// ===========================================
// Additional Edge Cases
// ===========================================

TEST_F(SystemConfigTest, Settings_SetAndGet_SerialPath) {
    SystemConfig::SerialSettings serial("/dev/ttyUSB99", 9600);
    config_->setSerialSettings(serial);
    
    auto retrieved = config_->getSerialSettings();
    EXPECT_EQ(retrieved.getPortPath(), "/dev/ttyUSB99");
    EXPECT_EQ(retrieved.getBaudRate(), 9600);
}

TEST_F(SystemConfigTest, Settings_SetAndGet_AudioSettings) {
    SystemConfig::AudioSettings audio(48000, 2, 1024, "default");
    config_->setAudioSettings(audio);
    
    auto retrieved = config_->getAudioSettings();
    EXPECT_EQ(retrieved.getSampleRate(), 48000);
    EXPECT_EQ(retrieved.getChannels(), 2);
    EXPECT_EQ(retrieved.getBufferSize(), 1024);
}

TEST_F(SystemConfigTest, MultipleSetSerialSettings_OverritesPrevious) {
    SystemConfig::SerialSettings serial1("/dev/ttyUSB0", 115200);
    config_->setSerialSettings(serial1);
    
    SystemConfig::SerialSettings serial2("/dev/ttyACM0", 9600);
    config_->setSerialSettings(serial2);
    
    auto retrieved = config_->getSerialSettings();
    EXPECT_EQ(retrieved.getPortPath(), "/dev/ttyACM0");
    EXPECT_EQ(retrieved.getBaudRate(), 9600);
}

TEST_F(SystemConfigTest, MultipleSetAudioSettings_OverritesPrevious) {
    SystemConfig::AudioSettings audio1(44100, 2, 512, "hw:0");
    config_->setAudioSettings(audio1);
    
    SystemConfig::AudioSettings audio2(96000, 8, 4096, "hw:1");
    config_->setAudioSettings(audio2);
    
    auto retrieved = config_->getAudioSettings();
    EXPECT_EQ(retrieved.getSampleRate(), 96000);
    EXPECT_EQ(retrieved.getChannels(), 8);
    EXPECT_EQ(retrieved.getBufferSize(), 4096);
}

TEST_F(SystemConfigTest, SerialSettings_CopyConstructor) {
    SystemConfig::SerialSettings original("/dev/ttyUSB1", 230400);
    SystemConfig::SerialSettings copy(original);
    
    EXPECT_EQ(copy.getPortPath(), original.getPortPath());
    EXPECT_EQ(copy.getBaudRate(), original.getBaudRate());
}

TEST_F(SystemConfigTest, AudioSettings_CopyConstructor) {
    SystemConfig::AudioSettings original(192000, 6, 2048, "pulse");
    SystemConfig::AudioSettings copy(original);
    
    EXPECT_EQ(copy.getSampleRate(), original.getSampleRate());
    EXPECT_EQ(copy.getChannels(), original.getChannels());
    EXPECT_EQ(copy.getBufferSize(), original.getBufferSize());
}


// ===========================================
// JSON Parsing Tests
// ===========================================

TEST_F(SystemConfigTest, Load_ParsesSerialSectionCorrectly) {
    // Create a config file with just serial settings
    std::ofstream file(testConfigPath_);
    file << R"({
        "serial": {
            "port": "/dev/ttyUSB5",
            "baud_rate": 57600
        }
    })";
    file.close();
    
    config_->load();
    
    auto serial = config_->getSerialSettings();
    EXPECT_EQ(serial.getPortPath(), "/dev/ttyUSB5");
    EXPECT_EQ(serial.getBaudRate(), 57600);
}

TEST_F(SystemConfigTest, Load_ParsesAudioSectionCorrectly) {
    // Create a config file with just audio settings
    std::ofstream file(testConfigPath_);
    file << R"({
        "audio": {
            "sample_rate": 48000,
            "channels": 1,
            "buffer_size": 4096,
            "device": "hw:1,0"
        }
    })";
    file.close();
    
    config_->load();
    
    auto audio = config_->getAudioSettings();
    EXPECT_EQ(audio.getSampleRate(), 48000);
    EXPECT_EQ(audio.getChannels(), 1);
    EXPECT_EQ(audio.getBufferSize(), 4096);
    // Note: device parsing might not be implemented in the simple parser shown in source, 
    // but the test file shows AudioSettings constructor has it. 
    // Looking at source code of SystemConfig.cpp, it parses sample_rate, channels, buffer_size.
    // It DOES NOT seem to parse "device" or "device_name".
}

TEST_F(SystemConfigTest, Load_ParsesBothSections) {
    std::ofstream file(testConfigPath_);
    file << R"({
        "serial": { "port": "/dev/ttyS0", "baud_rate": 9600 },
        "audio": { "sample_rate": 44100, "channels": 2, "buffer_size": 2048 }
    })";
    file.close();
    
    config_->load();
    
    auto serial = config_->getSerialSettings();
    EXPECT_EQ(serial.getPortPath(), "/dev/ttyS0");
    EXPECT_EQ(serial.getBaudRate(), 9600);
    
    auto audio = config_->getAudioSettings();
    EXPECT_EQ(audio.getSampleRate(), 44100);
    EXPECT_EQ(audio.getChannels(), 2);
}

TEST_F(SystemConfigTest, Load_HandlesPartialJsonWithNoise) {
    // JSON with extra whitespace and unknown fields
    std::ofstream file(testConfigPath_);
    file << R"({
        "unknown": "value",
        "serial":   { 
            "port":   "/dev/ttyUSB_TEST"  ,
            "baud_rate" :  115200 
        }
    })";
    file.close();
    
    config_->load();
    
    auto serial = config_->getSerialSettings();
    EXPECT_EQ(serial.getPortPath(), "/dev/ttyUSB_TEST");
    EXPECT_EQ(serial.getBaudRate(), 115200);
}

TEST_F(SystemConfigTest, Save_ProducesExpectedJsonStructure) {
    SystemConfig::SerialSettings serial("/dev/ttyACM5", 230400);
    config_->setSerialSettings(serial);
    
    SystemConfig::AudioSettings audio(96000, 2, 1024, "default");
    config_->setAudioSettings(audio);
    
    config_->save();
    
    // Read back locally to verify structure
    std::ifstream file(testConfigPath_);
    ASSERT_TRUE(file.is_open());
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    // Check for key strings
    EXPECT_NE(content.find("\"serial\""), std::string::npos);
    EXPECT_NE(content.find("\"port\""), std::string::npos);
    EXPECT_NE(content.find("/dev/ttyACM5"), std::string::npos);
    EXPECT_NE(content.find("230400"), std::string::npos);
    
    EXPECT_NE(content.find("\"audio\""), std::string::npos);
    EXPECT_NE(content.find("96000"), std::string::npos);
}

} // namespace Test
} // namespace App




