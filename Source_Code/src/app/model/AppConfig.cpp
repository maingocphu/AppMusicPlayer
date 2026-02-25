#include "include/app/model/AppConfig.h"
#include <fstream>
#include <filesystem>
#include <sstream>

namespace App {

namespace fs = std::filesystem;

// Constants
const std::string DEFAULT_CONFIG_DIR = "data";
const std::string DEFAULT_CONFIG_FILE = "app_config.json";

AppConfig& AppConfig::getInstance() {
    static AppConfig instance;
    return instance;
}

AppConfig::AppConfig() 
    : lastVolume_(50)
    , lastOpenedPath_("")
    , theme_(0) // 0: Dark, 1: Light
{
    // Create the config directory if it doesn't exist
    if (!fs::exists(DEFAULT_CONFIG_DIR)) {
        fs::create_directories(DEFAULT_CONFIG_DIR);
    }
    configFilePath_ = DEFAULT_CONFIG_DIR + "/" + DEFAULT_CONFIG_FILE;
    
    // Auto-load settings on construction
    load();
}

// ===========================================
// Getter / Setter
// ===========================================

void AppConfig::setLastVolume(int volume) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (volume < 0) volume = 0;
    if (volume > 100) volume = 100;
    lastVolume_ = volume;
}

int AppConfig::getLastVolume() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return lastVolume_;
}

void AppConfig::setLastOpenedPath(const std::string& path) {
    std::lock_guard<std::mutex> lock(mutex_);
    lastOpenedPath_ = path;
}

std::string AppConfig::getLastOpenedPath() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return lastOpenedPath_;
}

void AppConfig::setTheme(int theme) {
    std::lock_guard<std::mutex> lock(mutex_);
    theme_ = theme;
}

int AppConfig::getTheme() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return theme_;
}

// ===========================================
// Persistence (Simple JSON implementation)
// ===========================================

// Helper to escape a string for simple JSON output
std::string escapeJson(const std::string& input) {
    std::ostringstream ss;
    for (char c : input) {
        if (c == '"') ss << "\\\"";
        else if (c == '\\') ss << "\\\\";
        else ss << c;
    }
    return ss.str();
}

// Helper to unescape a simple JSON string
std::string unescapeJson(const std::string& input) {
    std::string res;
    for (size_t i = 0; i < input.length(); ++i) {
        if (input[i] == '\\' && i + 1 < input.length()) {
            if (input[i+1] == '"') { res += '"'; i++; }
            else if (input[i+1] == '\\') { res += '\\'; i++; }
            else res += input[i]; 
        } else {
            res += input[i];
        }
    }
    return res;
}

void AppConfig::save() {
    std::lock_guard<std::mutex> lock(mutex_);

    std::ofstream file(configFilePath_);
    if (file.is_open()) {
        file << "{\n";
        file << "  \"last_volume\": " << lastVolume_ << ",\n";
        file << "  \"last_opened_path\": \"" << escapeJson(lastOpenedPath_) << "\",\n";
        file << "  \"theme\": " << theme_ << "\n";
        file << "}\n";
        file.close();
    }
}

void AppConfig::load() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!fs::exists(configFilePath_)) {
        return;
    }

    std::ifstream file(configFilePath_);
    if (!file.is_open()) {
        return;
    }

    // Read the entire file into a string
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string json = buffer.str();

    // Simple parsing logic (no external JSON library)
    
    // Parse last_volume
    size_t volPos = json.find("\"last_volume\"");
    if (volPos != std::string::npos) {
        size_t colon = json.find(":", volPos);
        if (colon != std::string::npos) {
            try {
                lastVolume_ = std::stoi(json.substr(colon + 1));
            } catch (...) {}
        }
    }

    // Parse last_opened_path
    size_t pathPos = json.find("\"last_opened_path\"");
    if (pathPos != std::string::npos) {
        size_t colon = json.find(":", pathPos);
        if (colon != std::string::npos) {
            size_t openQuote = json.find("\"", colon);
            if (openQuote != std::string::npos) {
                size_t closeQuote = json.find("\"", openQuote + 1);
                // Handle escaped quotes logic if needed, simplify for now
                while (closeQuote != std::string::npos && json[closeQuote-1] == '\\') {
                    closeQuote = json.find("\"", closeQuote + 1);
                }

                if (closeQuote != std::string::npos) {
                   lastOpenedPath_ = unescapeJson(json.substr(openQuote + 1, closeQuote - openQuote - 1));
                }
            }
        }
    }

    // Parse theme
    size_t themePos = json.find("\"theme\"");
    if (themePos != std::string::npos) {
        size_t colon = json.find(":", themePos);
        if (colon != std::string::npos) {
            try {
                theme_ = std::stoi(json.substr(colon + 1));
            } catch (...) {}
        }
    }
}

} // namespace App
