#ifndef USB_MONITOR_H
#define USB_MONITOR_H

#include "../../core/Types.h"
#include "../../core/Constants.h"
#include "../../core/USBSourceType.h"
#include <string>
#include <vector>
#include <map>
#include <set>
#include <functional>
#include <thread>
#include <mutex>
#include <atomic>

/**
 * @file USBMonitor.h
 * @brief Service for USB device monitoring and detection
 * 
 * Single Responsibility: Only handles USB device detection and monitoring
 * Separated from file scanning for better SRP compliance.
 */

namespace Service {

/**
 * @brief Callback when USB is connected
 */
using USBConnectedCallback = std::function<void(const Core::USBStorageSource& usb)>;

/**
 * @brief Callback when USB is disconnected
 */
using USBDisconnectedCallback = std::function<void(const std::string& usbId)>;

/**
 * @brief Service for USB monitoring
 */
class USBMonitor {
public:
    USBMonitor();
    ~USBMonitor();

    // Non-copyable
    USBMonitor(const USBMonitor&) = delete;
    USBMonitor& operator=(const USBMonitor&) = delete;

    // ========================================================================
    // USB MONITORING
    // ========================================================================

    /**
     * @brief Start USB monitoring
     * @param mountBasePath Base path to monitor (default: /media)
     * @param pollIntervalMs Poll interval in ms (default: 3000)
     * @return true if started successfully
     */
    bool startMonitoring(const std::string& mountBasePath = "/media", 
                         int pollIntervalMs = 3000);

    /**
     * @brief Stop USB monitoring
     */
    void stopMonitoring();

    /**
     * @brief Check if monitoring is active
     */
    bool isMonitoring() const;

    /**
     * @brief Get connected USB devices
     */
    std::vector<Core::USBStorageSource> getConnectedDevices() const;

    /**
     * @brief Get USB device by ID (mount path)
     */
    Core::USBStorageSource getDeviceById(const std::string& usbId) const;

    /**
     * @brief Check if any USB is connected
     */
    bool hasConnectedDevices() const;

    /**
     * @brief Update playback state for USB
     */
    void updatePlaybackState(const std::string& usbId, 
                             const std::string& songPath, 
                             int position);

    /**
     * @brief Set callback for USB connect
     */
    void setOnConnected(USBConnectedCallback callback);

    /**
     * @brief Set callback for USB disconnect
     */
    void setOnDisconnected(USBDisconnectedCallback callback);

    /**
     * @brief Force scan now
     */
    void scanNow();

    /**
     * @brief Mark USB as known (not new)
     */
    void markAsKnown(const std::string& usbId);

private:
    std::string mountBasePath_;
    int pollIntervalMs_;
    
    std::map<std::string, Core::USBStorageSource> connectedDevices_;
    std::set<std::string> knownUSBIds_;
    
    std::thread monitorThread_;
    std::atomic<bool> monitorRunning_;
    mutable std::mutex mutex_;

    USBConnectedCallback onConnected_;
    USBDisconnectedCallback onDisconnected_;

    void monitorWorker();
    std::set<std::string> scanMountPoints() const;
    std::string extractDisplayName(const std::string& mountPath) const;
    void saveKnownDevices();
    void loadKnownDevices();
};

} // namespace Service

#endif // USB_MONITOR_H
