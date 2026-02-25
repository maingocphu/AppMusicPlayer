#include "include/service/io/USBMonitor.h"
#include "include/utils/Logger.h"

#include <fstream>
#include <filesystem>
#include <chrono>

namespace fs = std::filesystem;

namespace Service {

USBMonitor::USBMonitor()
    : mountBasePath_("/media")
    , pollIntervalMs_(3000)
    , monitorRunning_(false)
{
    loadKnownDevices();
    Logger::getInstance().log(Logger::Level::INFO, "USBMonitor initialized");
}

USBMonitor::~USBMonitor() {
    stopMonitoring();
    Logger::getInstance().log(Logger::Level::INFO, "USBMonitor destroyed");
}

// ============================================================================
// USB MONITORING
// ============================================================================

/**
 * @brief Start the USB monitoring thread.
 * @param mountBasePath Base path for USB mounts (e.g., "/media").
 * @param pollIntervalMs Polling interval in milliseconds.
 * @return true if monitoring started successfully.
 */
bool USBMonitor::startMonitoring(const std::string& mountBasePath, int pollIntervalMs) {
    if (monitorRunning_.load()) {
        Logger::getInstance().log(Logger::Level::WARNING, "USB monitoring already running");
        return false;
    }

    mountBasePath_ = mountBasePath;
    pollIntervalMs_ = pollIntervalMs;

    if (!fs::exists(mountBasePath_)) {
        Logger::getInstance().log(Logger::Level::WARNING, 
            "USB mount base path does not exist: " + mountBasePath_);
    }

    monitorRunning_.store(true);
    monitorThread_ = std::thread(&USBMonitor::monitorWorker, this);

    Logger::getInstance().log(Logger::Level::INFO, 
        "USB monitoring started: " + mountBasePath_ + " (poll: " + 
        std::to_string(pollIntervalMs_) + "ms)");
    
    return true;
}

void USBMonitor::stopMonitoring() {
    if (!monitorRunning_.load()) return;

    monitorRunning_.store(false);
    if (monitorThread_.joinable()) {
        monitorThread_.join();
    }

    Logger::getInstance().log(Logger::Level::INFO, "USB monitoring stopped");
}

bool USBMonitor::isMonitoring() const {
    return monitorRunning_.load();
}

std::vector<Core::USBStorageSource> USBMonitor::getConnectedDevices() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Core::USBStorageSource> result;
    for (const auto& [id, device] : connectedDevices_) {
        result.push_back(device);
    }
    return result;
}

Core::USBStorageSource USBMonitor::getDeviceById(const std::string& usbId) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = connectedDevices_.find(usbId);
    if (it != connectedDevices_.end()) {
        return it->second;
    }
    return Core::USBStorageSource{};
}

bool USBMonitor::hasConnectedDevices() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return !connectedDevices_.empty();
}

void USBMonitor::updatePlaybackState(const std::string& usbId, 
                                      const std::string& songPath, 
                                      int position) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = connectedDevices_.find(usbId);
    if (it != connectedDevices_.end()) {
        it->second.lastSongPath = songPath;
        it->second.lastPositionSeconds = position;
        Logger::getInstance().log(Logger::Level::DEBUG, 
            "Updated USB playback state: " + usbId + " -> " + songPath);
    }
}

void USBMonitor::setOnConnected(USBConnectedCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onConnected_ = std::move(callback);
}

void USBMonitor::setOnDisconnected(USBDisconnectedCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onDisconnected_ = std::move(callback);
}

void USBMonitor::scanNow() {
    auto currentMounts = scanMountPoints();
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Detect new USB
    for (const std::string& mountPath : currentMounts) {
        if (connectedDevices_.find(mountPath) == connectedDevices_.end()) {
            Core::USBStorageSource newUSB;
            newUSB.id = mountPath;
            newUSB.mountPath = mountPath;
            newUSB.name = extractDisplayName(mountPath);
            newUSB.isNew = (knownUSBIds_.find(mountPath) == knownUSBIds_.end());
            
            connectedDevices_[mountPath] = newUSB;
            
            Logger::getInstance().log(Logger::Level::INFO, 
                "USB connected: " + newUSB.name + " (" + mountPath + ")" +
                (newUSB.isNew ? " [NEW]" : " [KNOWN]"));
            
            if (onConnected_) {
                onConnected_(newUSB);
            }
        }
    }
    
    // Detect disconnected USB
    std::vector<std::string> toRemove;
    for (const auto& [id, device] : connectedDevices_) {
        if (currentMounts.find(id) == currentMounts.end()) {
            toRemove.push_back(id);
        }
    }
    
    for (const std::string& id : toRemove) {
        Logger::getInstance().log(Logger::Level::INFO, 
            "USB disconnected: " + connectedDevices_[id].name);
        
        connectedDevices_.erase(id);
        
        if (onDisconnected_) {
            onDisconnected_(id);
        }
    }
}

void USBMonitor::markAsKnown(const std::string& usbId) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    knownUSBIds_.insert(usbId);
    
    auto it = connectedDevices_.find(usbId);
    if (it != connectedDevices_.end()) {
        it->second.isNew = false;
    }
    
    saveKnownDevices();
}

void USBMonitor::monitorWorker() {
    Logger::getInstance().log(Logger::Level::DEBUG, "USB monitor thread started");
    
    while (monitorRunning_.load()) {
        scanNow();
        
        for (int i = 0; i < pollIntervalMs_ / 100 && monitorRunning_.load(); ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
    
    Logger::getInstance().log(Logger::Level::DEBUG, "USB monitor thread exiting");
}

std::set<std::string> USBMonitor::scanMountPoints() const {
    std::set<std::string> result;
    
    try {
        if (!fs::exists(mountBasePath_)) {
            Logger::getInstance().log(Logger::Level::DEBUG, 
                "USB base path does not exist: " + mountBasePath_);
            return result;
        }
        
        // Scan 2 levels deep: /media/username/device
        for (const auto& userEntry : fs::directory_iterator(mountBasePath_)) {
            if (!userEntry.is_directory()) continue;
            
            std::string userDirname = userEntry.path().filename().string();
            if (!userDirname.empty() && userDirname[0] == '.') continue;
            
            // First level could be user folder or direct mount
            std::string userPath = userEntry.path().string();
            
            // Check if this level has content (direct mount like /media/USB_DRIVE)
            bool firstLevelHasMedia = false;
            try {
                for (const auto& f : fs::directory_iterator(userPath)) {
                    // Look for media files or subdirectories (not user folders)
                    if (f.is_regular_file()) {
                        firstLevelHasMedia = true;
                        break;
                    }
                }
            } catch (...) {}
            
            if (firstLevelHasMedia) {
                result.insert(userPath);
                // Logger::getInstance().log(Logger::Level::DEBUG, 
                //    "Found USB (level 1): " + userPath);
            }
            
            // Scan second level: /media/username/device
            try {
                for (const auto& deviceEntry : fs::directory_iterator(userPath)) {
                    if (!deviceEntry.is_directory()) continue;
                    
                    std::string devicePath = deviceEntry.path().string();
                    std::string deviceName = deviceEntry.path().filename().string();
                    
                    if (!deviceName.empty() && deviceName[0] == '.') continue;
                    
                    // Check if device folder has content
                    bool hasContent = false;
                    try {
                        auto it = fs::directory_iterator(devicePath);
                        hasContent = (it != fs::directory_iterator{});
                    } catch (...) {
                        continue;
                    }
                    
                    if (hasContent) {
                        result.insert(devicePath);
                        // Logger::getInstance().log(Logger::Level::DEBUG, 
                        //    "Found USB (level 2): " + devicePath);
                    }
                }
            } catch (const std::exception& e) {
                // Permission denied to user folder is normal
                Logger::getInstance().log(Logger::Level::DEBUG, 
                    "Cannot scan: " + userPath + " - " + e.what());
            }
        }
    } catch (const std::exception& e) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "Error scanning mount points: " + std::string(e.what()));
    }
    
    if (!result.empty()) {
        // Logger::getInstance().log(Logger::Level::INFO, 
        //    "USB scan found " + std::to_string(result.size()) + " device(s)");
    }
    
    return result;
}

std::string USBMonitor::extractDisplayName(const std::string& mountPath) const {
    fs::path p(mountPath);
    std::string name = p.filename().string();
    if (name.empty()) {
        name = "USB Device";
    }
    return name;
}

void USBMonitor::saveKnownDevices() {
    try {
        std::string filePath = Config::DATA_DIRECTORY + "known_usb.txt";
        std::ofstream file(filePath);
        if (file.is_open()) {
            for (const std::string& id : knownUSBIds_) {
                file << id << "\n";
            }
            Logger::getInstance().log(Logger::Level::DEBUG, 
                "Saved known USB devices: " + std::to_string(knownUSBIds_.size()));
        }
    } catch (const std::exception& e) {
        Logger::getInstance().log(Logger::Level::WARNING, 
            "Failed to save known USB devices: " + std::string(e.what()));
    }
}

void USBMonitor::loadKnownDevices() {
    try {
        std::string filePath = Config::DATA_DIRECTORY + "known_usb.txt";
        std::ifstream file(filePath);
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                if (!line.empty()) {
                    knownUSBIds_.insert(line);
                }
            }
            Logger::getInstance().log(Logger::Level::DEBUG, 
                "Loaded known USB devices: " + std::to_string(knownUSBIds_.size()));
        }
    } catch (const std::exception& e) {
        Logger::getInstance().log(Logger::Level::WARNING, 
            "Failed to load known USB devices: " + std::string(e.what()));
    }
}

} // namespace Service
