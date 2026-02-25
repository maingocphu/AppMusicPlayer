#include "include/app/model/SystemConfig.h"
#include <fstream>
#include <filesystem>
#include <sstream>
#include <iostream>

namespace App {

namespace fs = std::filesystem;

const std::string DEFAULT_CONFIG_DIR = "data";
const std::string CONFIG_FILE_NAME = "system_config.json";

SystemConfig& SystemConfig::getInstance() {
    static SystemConfig instance;
    return instance;
}

SystemConfig::SystemConfig() {
    if (!fs::exists(DEFAULT_CONFIG_DIR)) {
        fs::create_directories(DEFAULT_CONFIG_DIR);
    }
    configFilePath_ = DEFAULT_CONFIG_DIR + "/" + CONFIG_FILE_NAME;
    load();
}

// ===========================================
// Serial Settings
// ===========================================

void SystemConfig::setSerialSettings(const SerialSettings& settings) {
    std::lock_guard<std::mutex> lock(mutex_);
    serialSettings_ = settings;
}

SystemConfig::SerialSettings SystemConfig::getSerialSettings() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return serialSettings_;
}

// ===========================================
// Audio Settings
// ===========================================

void SystemConfig::setAudioSettings(const AudioSettings& settings) {
    std::lock_guard<std::mutex> lock(mutex_);
    audioSettings_ = settings;
}

SystemConfig::AudioSettings SystemConfig::getAudioSettings() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return audioSettings_;
}

// ===========================================
// Persistence (Simple JSON)
// ===========================================

// Helper (copied/shared from AppConfig ideally, but duplicated here for simplicity)
namespace {
std::string escapeJson(const std::string& input) {
    std::ostringstream ss;
    for (char c : input) {
        if (c == '"') ss << "\\\"";
        else if (c == '\\') ss << "\\\\";
        else ss << c;
    }
    return ss.str();
}
} // anonymous namespace

void SystemConfig::save() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::ofstream file(configFilePath_);
    if (file.is_open()) {
        file << "{\n";
        file << "  \"serial\": {\n";
        file << "    \"port\": \"" << escapeJson(serialSettings_.getPortPath()) << "\",\n";
        file << "    \"baud_rate\": " << serialSettings_.getBaudRate() << "\n";
        file << "  },\n";
        file << "  \"audio\": {\n";
        file << "    \"sample_rate\": " << audioSettings_.getSampleRate() << ",\n";
        file << "    \"channels\": " << audioSettings_.getChannels() << ",\n";
        file << "    \"buffer_size\": " << audioSettings_.getBufferSize() << "\n";
        file << "  }\n";
        file << "}\n";
        file.close();
        // Logger::getInstance().log(Logger::Level::INFO, "System config saved to " + configFilePath_); // Assuming Logger exists
    } else {
        // Logger::getInstance().log(Logger::Level::ERROR, "Failed to save system config to " + configFilePath_); // Assuming Logger exists
    }
}

void SystemConfig::load() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::ifstream file(configFilePath_);
    if (!file.is_open()) {
        // Logger::getInstance().log(Logger::Level::WARNING, "System config not found, using defaults"); // Assuming Logger exists
        return;
    }
    
    std::string json((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    // Parse JSON - Serial
    size_t serialPos = json.find("\"serial\"");
    if (serialPos != std::string::npos) {
        size_t portPos = json.find("\"port\"", serialPos);
        if (portPos != std::string::npos) {
            size_t start = json.find("\"", portPos + 7) + 1;
            size_t end = json.find("\"", start);
            if (start != std::string::npos && end != std::string::npos) {
                serialSettings_.setPortPath(json.substr(start, end - start));
            }
        }
        
        size_t baudPos = json.find("\"baud_rate\"", serialPos);
        if (baudPos != std::string::npos) {
            size_t start = json.find(":", baudPos) + 1;
            // Trim spaces
            while (start < json.length() && (json[start] == ' ' || json[start] == '\n')) start++;
            try { 
                serialSettings_.setBaudRate(std::stoi(json.substr(start)));
            } catch(...) {}
        }
    }
    
    // Parse JSON - Audio
    size_t audioPos = json.find("\"audio\"");
    if (audioPos != std::string::npos) {
        size_t sampleRatePos = json.find("\"sample_rate\"", audioPos);
        if (sampleRatePos != std::string::npos) {
             size_t start = json.find(":", sampleRatePos) + 1;
             while (start < json.length() && (json[start] == ' ' || json[start] == '\n')) start++;
             try { 
                 audioSettings_.setSampleRate(std::stoi(json.substr(start))); 
             } catch(...) {}
        }

        size_t channelsPos = json.find("\"channels\"", audioPos);
          if (channelsPos != std::string::npos) {
             size_t start = json.find(":", channelsPos) + 1;
             while (start < json.length() && (json[start] == ' ' || json[start] == '\n')) start++;
             try {
                 audioSettings_.setChannels(std::stoi(json.substr(start)));
             } catch(...) {}
        }

        size_t bufferSizePos = json.find("\"buffer_size\"", audioPos);
        if (bufferSizePos != std::string::npos) {
             size_t start = json.find(":", bufferSizePos) + 1;
             while (start < json.length() && (json[start] == ' ' || json[start] == '\n')) start++;
             try {
                audioSettings_.setBufferSize(std::stoi(json.substr(start)));
             } catch(...) {}
        }
    }
    
    // Logger::getInstance().log(Logger::Level::INFO, "System config loaded"); // Assuming Logger exists
}

} // namespace App
