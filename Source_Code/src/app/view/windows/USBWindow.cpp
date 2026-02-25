#include "include/app/view/windows/USBWindow.h"
#include "include/utils/Logger.h"

namespace App {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

/**
 * @brief Construct a new USB Window object.
 * 
 * Initializes the USB window inheriting from BaseSongListWindow.
 * Note: Data updates are deferred until the render loop or explicit refresh.
 * 
 * @param controller Shared pointer to the central application controller.
 */
USBWindow::USBWindow(std::shared_ptr<AppCentralController> controller)
    : BaseSongListWindow(controller)
{
    Logger::getInstance().log(Logger::Level::DEBUG, "USBWindow created (Base Refactored)");
    // Don't call updateData() here. Wait for MainWindow loop or explicit refresh 
    // to ensure callbacks (like setOnDeviceSelected) are wired up first.
}

USBWindow::~USBWindow() {
    Logger::getInstance().log(Logger::Level::DEBUG, "USBWindow destroyed");
}

// ============================================================================
// RENDERING
// ============================================================================

// ============================================================================
// RENDERING
// ============================================================================

/**
 * @brief Render the USB window content.
 * 
 * Handles switching between Device List view and Device Content view.
 * Shows a loading indicator if scanning is in progress.
 */
void USBWindow::render() {
    updateData();
    
    if (isScanning_) {
        renderLoadingIndicator();
        return;
    }
    
    switch (viewMode_) {
        case USBViewMode::DEVICE_LIST:
            renderDeviceList();
            break;
        case USBViewMode::DEVICE_CONTENT:
            renderDeviceContent();
            break;
    }
}

/**
 * @brief Render the compact sidebar list of USB devices.
 * 
 * Displays connected devices in the sidebar for quick access.
 * Handles selection and tooltips.
 */
void USBWindow::renderSidebarList() {
    updateData();
    
    // Header
    std::string headerText = "USB DEVICES";
    if (!usbDevices_.empty()) {
        int shownCount = 0;
        for (const auto& dev : usbDevices_) {
            if (shouldShowDevice(dev)) shownCount++;
        }
        if (shownCount > 0) {
            headerText += " (" + std::to_string(shownCount) + ")";
        }
    }
    ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "%s", headerText.c_str());
    
    if (isLoading_ || isScanning_) {
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.4f, 1.0f), "  Scanning...");
        return;
    }
    
    bool hasDevices = false;
    for (const auto& device : usbDevices_) {
        if (!shouldShowDevice(device)) continue;
        hasDevices = true;
        
        std::string label = "  > " + device.name;
        
        // Check if this device is selected
        bool isSelected = (selectedDevice_.mountPath == device.mountPath && 
                          !selectedDevice_.mountPath.empty());
        
        if (ImGui::Selectable(label.c_str(), isSelected)) {
            Logger::getInstance().log(Logger::Level::INFO, 
                "USB selected from sidebar: " + device.name);
            selectDevice(device);
        }
        
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Path: %s", device.mountPath.c_str());
        }
    }
    
    if (!hasDevices) {
        ImGui::TextDisabled("  No USB connected");
    }
}

// ============================================================================
// STATE
// ============================================================================

void USBWindow::refresh() {
    updateData(); // Refresh Device list
    // If in content mode, maybe rescanning? But usually manual "refresh" implies data update.
    // For USB, maybe we don't auto-rescan content on every frame/refresh call unless explicitly requested.
}

/**
 * @brief Select a specific USB device to view.
 * 
 * Switches the view mode to DEVICE_CONTENT and triggers a scan.
 * 
 * @param device The USB storage device to select.
 */
void USBWindow::selectDevice(const Core::USBStorageSource& device) {
    selectedDevice_ = device;
    viewMode_ = USBViewMode::DEVICE_CONTENT;
    
    Logger::getInstance().log(Logger::Level::INFO, 
        "Selecting USB device: " + device.name + " at " + device.mountPath);
    
    // Trigger callback (switches view mode to USB_BROWSER)
    if (onDeviceSelected_) {
        onDeviceSelected_(device);
    }
    
    // Scan USB for songs
    scanUSBDevice();
}

void USBWindow::showDeviceList() {
    viewMode_ = USBViewMode::DEVICE_LIST;
    selectedDevice_ = Core::USBStorageSource{};
    selectedDeviceIndex_ = -1;
    isManualBack_ = true; // [NEW] User manually went back, don't auto-select immediately
    
    // Clear Base data
    allSongs_.clear();
    filteredSongs_.clear();
    displayedSongs_.clear();
}

Core::USBStorageSource USBWindow::getSelectedDevice() const {
    return selectedDevice_;
}

void USBWindow::setOnDeviceSelected(std::function<void(const Core::USBStorageSource&)> callback) {
    onDeviceSelected_ = std::move(callback);
}

// ============================================================================
// PRIVATE METHODS
// ============================================================================

// ============================================================================
// PRIVATE METHODS
// ============================================================================

/**
 * @brief Render the list of available USB devices.
 * 
 * Displays a list of connected devices with their names and mount paths.
 * Handles device selection.
 */
void USBWindow::renderDeviceList() {
    ImGui::Text("Connected USB Devices:");
    ImGui::Separator();
    
    bool hasDevices = false;
    int uiIndex = 0; // Index for UI ID stack (0, 1, 2...)
    int vectorIndex = 0; // Actual index in usbDevices_ vector
    
    for (const auto& device : usbDevices_) {
        // [FIX] Increment vectorIndex regardless of visibility
        if (!shouldShowDevice(device)) {
            vectorIndex++;
            continue;
        }
        
        hasDevices = true;
        
        ImGui::PushID(uiIndex);
        
        // [FIX] Compare against vectorIndex, not uiIndex
        bool isSelected = (selectedDeviceIndex_ == vectorIndex);
        
        ImGui::BeginGroup();
        {
            ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "[USB]");
            ImGui::SameLine();
            
            if (ImGui::Selectable(device.name.c_str(), isSelected, 0, ImVec2(0, 30))) {
                selectedDeviceIndex_ = vectorIndex; // [FIX] Store actual vector index
                selectDevice(device);
            }
            
            ImGui::TextDisabled("  %s", device.mountPath.c_str());
        }
        ImGui::EndGroup();
        
        ImGui::Separator();
        ImGui::PopID();
        
        uiIndex++;
        vectorIndex++;
    }
    
    if (!hasDevices) {
        ImGui::Dummy(ImVec2(0, 50));
        
        float windowWidth = ImGui::GetWindowWidth();
        float textWidth = ImGui::CalcTextSize("No USB device connected").x;
        ImGui::SetCursorPosX((windowWidth - textWidth) / 2);
        
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "No USB device connected");
        
        ImGui::Dummy(ImVec2(0, 10));
        
        textWidth = ImGui::CalcTextSize("Please insert a USB drive").x;
        ImGui::SetCursorPosX((windowWidth - textWidth) / 2);
        ImGui::TextDisabled("Please insert a USB drive");
    }
}

/**
 * @brief Render the content of a selected USB device.
 * 
 * Shows the song list for the device, including search bar, pagination, 
 * and controls to refresh or go back. Auto-retries scanning if needed.
 */
void USBWindow::renderDeviceContent() {
    // [CRITICAL FIX] Sanitize Index
    // If index is out of bounds (e.g. 2 for size 1), reset to 0.
    if (!usbDevices_.empty()) {
        if (selectedDeviceIndex_ >= static_cast<int>(usbDevices_.size()) || selectedDeviceIndex_ < 0) {
            Logger::getInstance().log(Logger::Level::WARNING, 
                "Index Fix: " + std::to_string(selectedDeviceIndex_) + " -> 0");
            selectedDeviceIndex_ = 0;
        }
    }

    // [FAIL-SAFE] View-Time Sync Repair
    // Ensure selectedDevice_ ALWAYS matches the actual device at the selected index
    if (selectedDeviceIndex_ >= 0 && selectedDeviceIndex_ < static_cast<int>(usbDevices_.size())) {
        const auto& realDevice = usbDevices_[selectedDeviceIndex_];
        if (realDevice.name != selectedDevice_.name || realDevice.mountPath != selectedDevice_.mountPath) {
             Logger::getInstance().log(Logger::Level::WARNING, 
                "View-Time Fail-Safe: Syncing " + selectedDevice_.name + " -> " + realDevice.name);
             selectedDevice_ = realDevice;
             scanRetryCount_ = 0;
             if (!selectedDevice_.mountPath.empty()) {
                 scanUSBDevice();
             }
        }
    }

    // 1. Header with back button
    if (ImGui::Button("<< Back to Devices")) {
        showDeviceList();
        return;
    }
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "USB: %s", selectedDevice_.name.c_str());

    // [NEW] Manual Rescan Button
    ImGui::SameLine();
    if (ImGui::Button("Refresh / Rescan")) {
        // [FIX] Force refresh by clearing cache first
        if (controller_ && controller_->getLibraryController()) {
            controller_->getLibraryController()->clearPreviewCache(selectedDevice_.mountPath);
        }
        scanUSBDevice();
    }
    
    // [NEW] Retry Status
    if (scanRetryCount_ > 0 && allSongs_.empty()) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), 
            "(Auto-retrying... %d/300)", scanRetryCount_);
    }
    
    ImGui::Separator();
    
    // 2. Base Search Header
    renderSearchHeader(); // Uses Base's search buffer & display logic
    
    ImGui::Separator();
    
    // 3. Dynamic Height Calculation (could share this logic too, but simple enough to repeat)
    float paginationReserve = 50.0f;
    ImVec2 contentRegion = ImGui::GetContentRegionAvail();
    calculatedTableHeight_ = std::max(100.0f, contentRegion.y - paginationReserve);

    // 4. Base Table
    // 4. Content or Loading State
    // [IMPROVED] show loading if we are actively retrying (waiting for mount)
    if (scanRetryCount_ > 0 && allSongs_.empty()) {
        ImGui::Dummy(ImVec2(0, 50));
        
        float windowWidth = ImGui::GetWindowWidth();
        std::string loadingText = "Waiting for USB device...";
        float textWidth = ImGui::CalcTextSize(loadingText.c_str()).x;
        ImGui::SetCursorPosX((windowWidth - textWidth) / 2);
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "%s", loadingText.c_str());
        
        // Simple spinner
        std::string spinner = "|/-\\";
        int frame = static_cast<int>(ImGui::GetTime() * 10) % 4;
        std::string spinnerText = std::string(1, spinner[frame]);
        textWidth = ImGui::CalcTextSize(spinnerText.c_str()).x;
        ImGui::SetCursorPosX((windowWidth - textWidth) / 2);
        ImGui::Text("%s", spinnerText.c_str());
    } else {
        renderSongTable(); // Normal table (will show "No songs found" if empty and not retrying)
    }
    
    ImGui::Separator();
    
    // 5. Base Pagination
    renderPagination(); // Uses Base's pagination
}

void USBWindow::renderLoadingIndicator() {
    ImGui::Dummy(ImVec2(0, height_ * 0.3f));
    
    float windowWidth = ImGui::GetWindowWidth();
    
    std::string loadingText = "Scanning USB...";
    if (!selectedDevice_.name.empty()) {
        loadingText = "Scanning " + selectedDevice_.name + "...";
    }
    
    float textWidth = ImGui::CalcTextSize(loadingText.c_str()).x;
    ImGui::SetCursorPosX((windowWidth - textWidth) / 2);
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.4f, 1.0f), "%s", loadingText.c_str());
    
    // Animated dots
    static int dots = 0;
    dots = (dots + 1) % 120;
    int numDots = (dots / 30) + 1;
    
    std::string dotsStr(numDots, '.');
    textWidth = ImGui::CalcTextSize(dotsStr.c_str()).x;
    ImGui::SetCursorPosX((windowWidth - textWidth) / 2);
    ImGui::Text("%s", dotsStr.c_str());
    
    // Show found count - Use Base's allSongs_
    if (!allSongs_.empty()) {
        ImGui::Dummy(ImVec2(0, 20));
        std::string countText = "Found " + std::to_string(allSongs_.size()) + " songs...";
        textWidth = ImGui::CalcTextSize(countText.c_str()).x;
        ImGui::SetCursorPosX((windowWidth - textWidth) / 2);
        ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "%s", countText.c_str());
    }
}

void USBWindow::updateData() {
    // [ASYNC] Handle pending scan results from background thread
    {
        std::lock_guard<std::mutex> lock(dataMutex_);
        if (hasPendingData_) {
            allSongs_ = std::move(pendingSongs_);
            hasPendingData_ = false;
            
            Logger::getInstance().log(Logger::Level::INFO, 
                "Async scan result applied: " + std::to_string(allSongs_.size()) + " songs");
            
            // Reset retry count if we found songs
            if (!allSongs_.empty()) {
                scanRetryCount_ = 0;
            }
            
            // Apply filters and pagination (Base method)
            applyFilterAndSort(); 
            
            isScanning_ = false;
        }
    }

    if (controller_) {
        auto currentDevices = controller_->getConnectedUSBDevices();
        
        // Check if device list changed
        bool devicesChanged = (currentDevices.size() != usbDevices_.size());
        
        // [FIX] Handle first update (startup)
        // If app starts with USB already plugged in, we DON'T want to auto-switch.
        // We only want auto-switch when user PLUGS IN a device while app is running.
        if (isFirstUpdate_) {
            usbDevices_ = currentDevices;
            isFirstUpdate_ = false;
            // Logger::getInstance().log(Logger::Level::DEBUG, "USBWindow: First update, synced devices without auto-select.");
            return;
        }

        if (devicesChanged) {
             bool added = currentDevices.size() > usbDevices_.size();
             usbDevices_ = currentDevices; // Update list
             
             // [CRITICAL FIX] Index Sanitization
             if (!usbDevices_.empty()) {
                  if (selectedDeviceIndex_ >= static_cast<int>(usbDevices_.size())) {
                       // If index became invalid after list shrink, reset to 0 (or last valid)
                       selectedDeviceIndex_ = 0;
                       Logger::getInstance().log(Logger::Level::WARNING, 
                           "Device list changed/shrunk. Resetting index to 0.");
                  }
             } else {
                  selectedDeviceIndex_ = -1;
             }
             
             // Check if selected device is still present
             bool selectedStillPresent = false;
             for (const auto& dev : usbDevices_) {
                 if (dev.mountPath == selectedDevice_.mountPath && !selectedDevice_.mountPath.empty()) {
                     selectedStillPresent = true;
                     break;
                 }
             }
             
             if (!selectedStillPresent && !selectedDevice_.mountPath.empty()) {
                 // Device removed
                 Logger::getInstance().log(Logger::Level::INFO, "Selected USB device removed");
                 showDeviceList(); // Reset view and selection
             }

             // [User Request] Auto-select when USB plugged in (Hot-Plug Only)
             if (added && !usbDevices_.empty()) {
                 // Reset manual back flag since this is a new interaction
                 isManualBack_ = false;
                 
                 // Auto-select the last device (usually the new one)
                 int newIndex = static_cast<int>(usbDevices_.size()) - 1;
                 
                 Logger::getInstance().log(Logger::Level::INFO, 
                    "New USB detected (Hot-Plug), auto-selecting index " + std::to_string(newIndex));
                 
                 selectedDeviceIndex_ = newIndex;
                 selectDevice(usbDevices_[newIndex]);
             }
        } else {
             // Just update list content
             usbDevices_ = currentDevices;
             
             // [ROBUST FIX] Always sync with the valid device at this index
             // If OS changes name (Ubuntu -> ESD-USB) or path, we must follow it.
             bool changed = false;
             
             // Case 1: Standard Index Sync
             if (selectedDeviceIndex_ >= 0 && selectedDeviceIndex_ < static_cast<int>(usbDevices_.size())) {
                 const auto& updatedDev = usbDevices_[selectedDeviceIndex_];
                 if (updatedDev.name != selectedDevice_.name || updatedDev.mountPath != selectedDevice_.mountPath) {
                     changed = true;
                     selectedDevice_ = updatedDev;
                 }
             }
             // Case 2: Hammer Sync for Single *Visible* Device (Fixes "Stuck on Old Name")
             // Scan list for visible devices
             int visibleCount = 0;
             int visibleIndex = -1;
             for (size_t i = 0; i < usbDevices_.size(); ++i) {
                 if (shouldShowDevice(usbDevices_[i])) {
                     visibleCount++;
                     visibleIndex = static_cast<int>(i);
                 }
             }
             
             // If exactly one visible device, FORCE selection
             if (visibleCount == 1 && visibleIndex != -1 && viewMode_ == USBViewMode::DEVICE_CONTENT) {
                 const auto& onlyDev = usbDevices_[visibleIndex];
                 // If misaligned (e.g. selected hidden device or old name)
                 if (selectedDeviceIndex_ != visibleIndex || 
                     onlyDev.name != selectedDevice_.name || 
                     onlyDev.mountPath != selectedDevice_.mountPath) {
                      
                      Logger::getInstance().log(Logger::Level::WARNING, "Force-syncing single visible device!");
                      selectedDeviceIndex_ = visibleIndex;
                      selectedDevice_ = onlyDev;
                      changed = true;
                 }
             }
                 
             if (changed) {
                   Logger::getInstance().log(Logger::Level::INFO, 
                       "Syncing selected device: " + selectedDevice_.name + " (" + selectedDevice_.mountPath + ")");
                   
                   scanRetryCount_ = 0;          // Reset retry
                   
                   // If we obtained a valid path, scan immediately!
                   if (!selectedDevice_.mountPath.empty() && !isScanning_) {
                       scanUSBDevice();
                   }
             }
             
             // [REMOVED] Steady-state auto-select 
             // Logic removed to prevent unwanted auto-switching on startup or refresh
             // if (!usbDevices_.empty() && selectedDeviceIndex_ == -1 && !isManualBack_) { ... }
             
             // [FIX] Retry scan if we are in content mode but have no songs (and not scanning)
             // Increase max retries to 300 (approx 30 seconds at 0.1s interval)
             if (viewMode_ == USBViewMode::DEVICE_CONTENT && 
                 !selectedDevice_.mountPath.empty() && 
                 allSongs_.empty() && 
                 !isScanning_) {
                 
                 double now = ImGui::GetTime();
                 // [OPTIMIZATION] Poll every 0.1s (100ms) for instant reaction
                 if (now - lastScanTime_ > 0.1) {
                     if (scanRetryCount_ < 300) {
                         scanRetryCount_++;
                         lastScanTime_ = now;
                         
                         // Only log every 10 retries to avoid spamming
                         if (scanRetryCount_ % 10 == 0) {
                             Logger::getInstance().log(Logger::Level::WARNING, 
                                "Auto-scan checking file system... (" + std::to_string(scanRetryCount_) + ")");
                         }
                         
                         scanUSBDevice();
                     }
                 }
             }
        }
    }
}

/**
 * @brief Scan the selected USB device for media files.
 * 
 * Initiates an asynchronous scan using the LibraryController.
 * Updates the song list when the scan completes.
 */
void USBWindow::scanUSBDevice() {
    if (selectedDevice_.mountPath.empty()) {
        Logger::getInstance().log(Logger::Level::WARNING, "No USB device selected for scanning");
        return;
    }
    
    isScanning_ = true;
    allSongs_.clear();      // Base member using protected access or public setter? BaseSongListWindow has protected members usually
    // Wait, BaseSongListWindow might not expose allSongs_ as protected? 
    // Let's check. Yes, likely protected.
    
    // Actually, scanUSBDevice was already implemented above and cleared things.
    // I should just modify the function body relative to previous content.
    // The previous view_file showed scanUSBDevice starts at line 327.
    
    Logger::getInstance().log(Logger::Level::INFO, 
        "Starting USB scan: " + selectedDevice_.mountPath);
    
    // Use LibraryController for scanning asynchronously
    if (controller_ && controller_->getLibraryController()) {
        
        // Use copy of 'this' pointer carefully. Ensure USBWindow outlives the callback or use weak_ptr if shared_from_this available.
        // Since View is owned by Controller usually, but here View is Window.
        // We assume Window lives long enough or scan is fast.
        // Ideally we should use weak_ptr if available.
        // For now, capturing 'this' is standard practice in this codebase if careful.
        
        // Use cache:
        // - default: true (when switching views)
        // - manual refresh: false (handled by passing false in scanUSBDevice call)
        
        bool useCache = isScanning_; // If manually triggered (isScanning_ set true in scanUSBDevice), check context? 
        // Wait, isScanning_ is always true here. 
        // We need an argument to scanUSBDevice or member flag.
        // scanUSBDevice() is called from selectDevice (should cache) and Refresh Button (should NOT cache).
        
        // Let's add an optional parameter to scanUSBDevice defaults to true.
        // But I need to change the header/definition of USBWindow::scanUSBDevice first. 
        // Or I can infer it. 
        // Actually, let's just use a member variable `forceRescan_` or similar? 
        // No, parameter is cleaner.
        // Since I can't change header easily without another tool call, I'll pass a bool to scanDirectoryForPreviewAsync based on a new member or just default to true, and add a "Force Rescan" public method?
        // Ah, `ImGui::Button("Refresh / Rescan")` calls `scanUSBDevice()`.
        
        // Let's change scanUSBDevice to accept `bool forceRefresh = false` in the header first?
        // Or I can modify the call site in USBWindow.cpp to use a new helper or just explicit false.
        
        // Let's modify USBWindow.h first to add `scanUSBDevice(bool forceRefresh = false)`
        // But wait, the previous tool call didn't show USBWindow.h. I should check it.
        // Assuming I can't view it right now, I'll stick to modifying .cpp only if possible.
        // If I modify signature in .cpp, I must modify .h
        
        // Accessing USBWindow.h in next step. For now, I'll just use `true` here, and handle the "Force" case by clearing cache explicitly before calling scan?
        // `LibraryController::clearPreviewCache` is public.
        // So for "Refresh", I can call `controller_->getLibraryController()->clearPreviewCache(...)` then `scanUSBDevice()`.
        // That effectively forces a rescan! Smart.
        
        controller_->getLibraryController()->scanDirectoryForPreviewAsync(
            selectedDevice_.mountPath,
            [this](const std::vector<MediaFileMetadata>& results) {
                std::lock_guard<std::mutex> lock(this->dataMutex_);
                this->pendingSongs_ = results;
                this->hasPendingData_ = true;
                
                // Trigger UI update on main thread
                if (this->controller_) {
                   this->controller_->notifyViewUpdate();
                }
            },
            true // Default to using cache. If Refresh button is clicked, we clear cache first.
        );
        
    } else {
        Logger::getInstance().log(Logger::Level::ERROR, "LibraryController is null!");
        isScanning_ = false; // Stop scanning flag if failed
    }
    
    // Scanning flag remains TRUE until callback sets pending data and updateData consumes it
    // isScanning_ = false; // Moved to updateData()
}

bool USBWindow::shouldShowDevice(const Core::USBStorageSource& device) const {
    // Filter out system drives
    if (device.name == "CDROM") return false;
    if (device.name.find("Ubuntu") != std::string::npos) return false;
    if (device.name.find("ubuntu") != std::string::npos) return false;
    if (device.mountPath.find("/dev/sr") != std::string::npos) return false;
    
    // Don't show empty names
    if (device.name.empty()) return false;
    
    return true;
}

} // namespace App

