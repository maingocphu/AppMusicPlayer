#include "include/app/view/windows/LibraryWindow.h"
#include "include/utils/Logger.h"
#include "include/utils/StringUtils.h"
#include "include/core/Constants.h"
#include "include/app/controller/playback/HistoryManager.h"

#include <imgui.h>

namespace App {

LibraryWindow::LibraryWindow(std::shared_ptr<AppCentralController> controller)
    : BaseSongListWindow(controller)
{
    Logger::getInstance().log(Logger::Level::INFO, "LibraryWindow created (Base Refactored)");
    refresh();
}

LibraryWindow::~LibraryWindow() {
    Logger::getInstance().log(Logger::Level::INFO, "LibraryWindow destroyed");
}

void LibraryWindow::render() {
    if (ImGui::BeginChild("LibraryWindow", ImVec2(width_, height_), true, ImGuiWindowFlags_NoScrollbar)) {
        renderSearchHeader();
        renderSpecificHeader(); // Additional filters if any
        ImGui::Separator();
        
        // Dynamic Height Calculation
        // [User Request] Fit table exactly to frame, minimize gap
        float paginationHeight = ImGui::GetFrameHeightWithSpacing(); // Removed +5.0f buffer
        ImVec2 contentRegion = ImGui::GetContentRegionAvail();
        calculatedTableHeight_ = std::max(100.0f, contentRegion.y - paginationHeight);

        // Handle States
        if (viewState_ == ListViewState::DEVICE_REMOVED) {
             ImGui::TextColored(ImVec4(1, 0, 0, 1), "Device Removed");
        } 
        else if (viewState_ == ListViewState::EMPTY) {
             ImGui::TextColored(ImVec4(1, 1, 0, 1), "No Media Files Found");
        } 
        else {
             renderSongTable();
        }

        // Removed Separator to eliminate double-border/gap effect
        renderPagination();
    }
    ImGui::EndChild();
}

void LibraryWindow::renderSpecificHeader() {
    // Show folder filter info if active
    if (!folderPathFilter_.empty()) {
        ImGui::SameLine();
        ImGui::TextDisabled(" [Folder: %s]", folderPathFilter_.c_str());
    }
    if (mediaTypeFilter_ != Core::MediaType::UNKNOWN) {
        ImGui::SameLine();
        ImGui::TextDisabled(" [Type: %s]", mediaTypeFilter_ == Core::MediaType::AUDIO ? "Audio" : "Video");
    }
}

/**
 * @brief Reload library data based on current view mode and filters.
 * 
 * Fetches songs from the controller (all songs, filtered by folder, 
 * or filtered by type) and updates the base class's song list.
 * Applies any active filters (folder, media type) and triggers a UI update.
 */
void LibraryWindow::refresh() {
    if (!controller_) return;

    // 1. Get All Songs from Controller (DB)
    // Note: In a real app we might want to ask Controller to filter by Folder directly
    // but for now we follow the existing pattern: Get All -> Filter in View/Base
    
    // Check ViewMode to decide source (Library vs History vs specific Folder)
    Core::ViewMode currentMode = controller_->getViewMode();
    
    allSongs_.clear(); // Clear Base's allSongs

    if (currentMode == Core::ViewMode::HISTORY) {
         // History should handle itself mostly, but if LibraryWindow is used for History:
         // allSongs_ = historyManager->getHistory();
    } else {
         auto libraryController = controller_->getLibraryController();
         if (libraryController) {
             // [MVC Refactor] Ask Controller for filtered data
             if (!folderPathFilter_.empty()) {
                  allSongs_ = libraryController->getSongsByFolder(folderPathFilter_);
             } else if (mediaTypeFilter_ != Core::MediaType::UNKNOWN) {
                  // If we have a type filter, we can optimize by asking controller
                  // Note: This replaces the post-filtering below for better performance if supported
                  allSongs_ = libraryController->getSongsByType(mediaTypeFilter_);
             } else {
                  allSongs_ = libraryController->getAllSongs();
             }
         }
    }

    // 2. Extra filtering specific to Library (Media Type)
    // If we already filtered by Type above, this block might be redundant OR
    // we might have both Folder AND Type filter active?
    // Current UI seems to support one main "View Mode".
    // But if we support combined filters, we'd need a more complex Controller method like `getSongs(filterCriteria)`.
    // For now, let's keep the post-filter for mixed cases or just rely on the above if mutually exclusive.
    // The previous code had `if (mediaTypeFilter_ != ...)` AFTER getting songs.
    // If we used `getSongsByType` above, we don't need to filter again unless `folderPathFilter_` was ALSO set.
    // Let's handle the case where BOTH might be set (though unlikely in current UI flow):
    bool needTypeFilter = (mediaTypeFilter_ != Core::MediaType::UNKNOWN);
    
    // If we already used getSongsByType, we don't need to filter again.
    // We only used getSongsByType if folderPathFilter_ was empty.
    // So if folderPathFilter_ was NOT empty, we got songs by folder, and might still need to filter by type.
    if (!folderPathFilter_.empty() && needTypeFilter) {
         // Convert Core::MediaType to CustomMediaType for comparison
         CustomMediaType requiredType = (mediaTypeFilter_ == Core::MediaType::AUDIO) 
                                      ? CustomMediaType::Audio : CustomMediaType::Video;

         // Filter `allSongs_` in place
         auto it = std::remove_if(allSongs_.begin(), allSongs_.end(), 
             [requiredType](const MediaFileMetadata& s) { return s.getMediaType() != requiredType; });
         allSongs_.erase(it, allSongs_.end());
    }
    
    // 3. Let Base do the rest (Search + Sort + Pagination)
    applyFilterAndSort(); // This populates displayedSongs_

    // Update View State
    if (filteredSongs_.empty()) {
        viewState_ = ListViewState::EMPTY;
    } else {
        viewState_ = ListViewState::DATA;
    }
}

void LibraryWindow::filterByFolder(const std::string& folderPath) {
    folderPathFilter_ = folderPath;
    currentPage_ = 1; // Base class member
    refresh();
}

void LibraryWindow::setMediaTypeFilter(Core::MediaType type) {
    if (mediaTypeFilter_ == type) return;
    mediaTypeFilter_ = type;
    currentPage_ = 1;
    refresh();
}

} // namespace App
