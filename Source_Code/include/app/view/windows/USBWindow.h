#ifndef USB_WINDOW_H
#define USB_WINDOW_H

#include "BaseSongListWindow.h"
#include "../../../core/USBSourceType.h"
#include <vector>

namespace App {

/**
 * @brief View modes for the USB window.
 */
enum class USBViewMode {
    DEVICE_LIST,    ///< List of connected USB devices.
    DEVICE_CONTENT  ///< Browsing songs on the selected USB device.
};

/**
 * @brief Window for managing USB devices.
 *
 * Inherits BaseSongListWindow to display the song list from a USB device.
 */
class USBWindow : public BaseSongListWindow {
public:
    explicit USBWindow(std::shared_ptr<AppCentralController> controller);
    ~USBWindow();

    // ========================================================================
    // OVERRIDES
    // ========================================================================
    void render();
    void refresh() override;

    // ========================================================================
    // SPECIFIC ACTIONS
    // ========================================================================
    /**
     * @brief Render the sidebar device list.
     */
    void renderSidebarList();
    
    // Device selection
    /**
     * @brief Select a USB device to browse.
     * @param device The USB storage source.
     */
    void selectDevice(const Core::USBStorageSource& device);

    /**
     * @brief Switch view back to the device list.
     */
    void showDeviceList();

    /**
     * @brief Get the currently selected USB device.
     * @return The active USBStorageSource.
     */
    Core::USBStorageSource getSelectedDevice() const;

    // Loading state
    bool isLoading() const { return isLoading_; }
    void setLoading(bool loading) { isLoading_ = loading; }

    // Update USB list (public for MainWindow background calls)
    void updateData(); 

    // Callback when a device is selected (switches main view)
    void setOnDeviceSelected(std::function<void(const Core::USBStorageSource&)> callback);

private:
    // View state
    USBViewMode viewMode_ = USBViewMode::DEVICE_LIST;
    
    // USB data
    std::vector<Core::USBStorageSource> usbDevices_;
    Core::USBStorageSource selectedDevice_;

    // UI state
    int selectedDeviceIndex_ = -1;
    bool isLoading_ = false;
    bool isScanning_ = false;
    
    // Async handling
    mutable std::mutex dataMutex_;
    std::vector<MediaFileMetadata> pendingSongs_;
    bool hasPendingData_ = false;
    bool isManualBack_ = false;
    bool isFirstUpdate_ = true;
    
    // Retry scan logic
    int scanRetryCount_ = 0;
    double lastScanTime_ = 0.0;

    // Callbacks
    std::function<void(const Core::USBStorageSource&)> onDeviceSelected_;

    // ========================================================================
    // PRIVATE METHODS
    // ========================================================================
    void renderDeviceList();
    void renderDeviceContent();
    void renderLoadingIndicator();
    
    void scanUSBDevice();

    bool shouldShowDevice(const Core::USBStorageSource& device) const;
};

} // namespace App

#endif // USB_WINDOW_H
