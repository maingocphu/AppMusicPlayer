#include "include/app/view/windows/BaseSongListWindow.h"
#include "include/utils/Logger.h"
#include "include/utils/StringUtils.h"
#include "include/core/Constants.h"

#include <algorithm>
#include <cstring>
#include <cstdio> // for sprintf

namespace App {

BaseSongListWindow::BaseSongListWindow(std::shared_ptr<AppCentralController> controller)
    : controller_(std::move(controller))
    , itemsPerPage_(Config::ITEMS_PER_PAGE)
{
}

void BaseSongListWindow::setSize(float width, float height) {
    width_ = width;
    height_ = height;
}

void BaseSongListWindow::setPosition(float x, float y) {
    posX_ = x;
    posY_ = y;
}

void BaseSongListWindow::setOnSongDoubleClick(std::function<void(const MediaFileMetadata&)> callback) {
    onSongDoubleClick_ = std::move(callback);
}

void BaseSongListWindow::setOnSongSelected(std::function<void(const MediaFileMetadata&)> callback) {
    onSongSelected_ = std::move(callback);
}

// ============================================================================
// FILTERING & SORTING
// ============================================================================

/**
 * @brief Reset the search filter and sorting state.
 * 
 * Clears the search buffer and resets pagination to page 1.
 */
void BaseSongListWindow::resetFilter() {
    std::memset(searchBuffer_, 0, sizeof(searchBuffer_));
    currentPage_ = 1;
    applyFilterAndSort();
}

/**
 * @brief Render the search input field and total count.
 * 
 * Updates the filter when text changes.
 */
void BaseSongListWindow::renderSearchHeader() {
    ImGui::Text("Search:");
    ImGui::SameLine();
    
    bool searchChanged = ImGui::InputText("##search", searchBuffer_, sizeof(searchBuffer_));
    
    ImGui::SameLine();
    if (ImGui::Button("Clear")) {
        std::memset(searchBuffer_, 0, sizeof(searchBuffer_));
        searchChanged = true;
    }

    if (searchChanged) {
        applyFilterAndSort();
    }

    // [FIX] Moved Total text to left - removed extra padding
    ImGui::SameLine();
    ImGui::TextDisabled("Total: %zu songs", filteredSongs_.size());
}

/**
 * @brief Render the main song table.
 * 
 * Displays the list of songs with columns for #, Title, Artist, Album, and Duration.
 * Handles sorting clicks on column headers and selection logic.
 * Also renders context menus for adding to queue/playlist.
 */
void BaseSongListWindow::renderSongTable() {
    float paginationHeight = 40.0f;
    // Calculate safe height to ensure pagination fits
    float availableHeight = calculatedTableHeight_; 
    if (availableHeight <= 0) availableHeight = 200.0f; // Minimal fallback

    // Table Flags
    ImGuiTableFlags tableFlags = 
        ImGuiTableFlags_Borders |
        ImGuiTableFlags_RowBg |
        ImGuiTableFlags_Resizable |
        ImGuiTableFlags_Sortable | 
        ImGuiTableFlags_ScrollY;

    if (filteredSongs_.empty()) {
        ImGui::TextColored(ImVec4(1, 1, 0, 1), "No songs found.");
        return;
    }

    // FIT LIST [User Request] - Tuning for exact fit (25 items)
    // Decreased padding from 2 to 1 (User sees 23, needs 25)
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(4, 1));
    
    if (ImGui::BeginTable("SongTableBase", 5, tableFlags, ImVec2(0, availableHeight))) {
        // Freeze Header
        ImGui::TableSetupScrollFreeze(0, 1);
        
        // Setup columns
        ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort, 35.0f);
        ImGui::TableSetupColumn("Title", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort, 0.0f, 0);
        ImGui::TableSetupColumn("Artist", ImGuiTableColumnFlags_WidthStretch, 0.0f, 1);
        ImGui::TableSetupColumn("Album", ImGuiTableColumnFlags_WidthStretch, 0.0f, 2);
        ImGui::TableSetupColumn("Duration", ImGuiTableColumnFlags_WidthFixed, 50.0f, 3);
        
        // Sorting Logic
        ImGuiTableSortSpecs* sorts_specs = ImGui::TableGetSortSpecs();
        if (sorts_specs && sorts_specs->SpecsDirty) {
            if (sorts_specs->SpecsCount > 0) {
                const ImGuiTableColumnSortSpecs* sort_spec = &sorts_specs->Specs[0];
                switch (sort_spec->ColumnUserID) {
                    case 0: // Title
                        sortCriteria_ = (sort_spec->SortDirection == ImGuiSortDirection_Ascending) 
                                      ? Core::SortCriteria::TITLE_ASC : Core::SortCriteria::TITLE_DESC;
                        break;
                    case 1: // Artist
                        sortCriteria_ = (sort_spec->SortDirection == ImGuiSortDirection_Ascending) 
                                      ? Core::SortCriteria::ARTIST_ASC : Core::SortCriteria::ARTIST_DESC;
                        break;
                    case 2: // Album
                        sortCriteria_ = (sort_spec->SortDirection == ImGuiSortDirection_Ascending) 
                                      ? Core::SortCriteria::ALBUM_ASC : Core::SortCriteria::ALBUM_DESC;
                        break;
                    case 3: // Duration
                        sortCriteria_ = (sort_spec->SortDirection == ImGuiSortDirection_Ascending) 
                                      ? Core::SortCriteria::DURATION_ASC : Core::SortCriteria::DURATION_DESC;
                        break;
                }
                applyFilterAndSort();
            }
            sorts_specs->SpecsDirty = false;
        }

        ImGui::TableHeadersRow();

        // Render Rows
        for (size_t i = 0; i < displayedSongs_.size(); i++) {
            const auto& song = displayedSongs_[i];
            int globalIndex = (currentPage_ - 1) * itemsPerPage_ + static_cast<int>(i);

            ImGui::TableNextRow();
            
            // #
            ImGui::TableNextColumn();
            ImGui::Text("%d", globalIndex + 1);

            // Title
            ImGui::TableNextColumn();
            bool isSelected = (selectedIndex_ == static_cast<int>(i));
            std::string label = song.getTitle() + "##" + std::to_string(i); // Unique ID
            
            if (ImGui::Selectable(label.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
                selectedIndex_ = static_cast<int>(i);
                
                if (onSongSelected_) {
                    onSongSelected_(song);
                }

                if (ImGui::IsMouseDoubleClicked(0) && onSongDoubleClick_) {
                    onSongDoubleClick_(song);
                }
            }

            // Context Menu (Right Click)
            if (ImGui::BeginPopupContextItem()) {
                if (ImGui::MenuItem("Add to Queue")) {
                    if (controller_ && controller_->getQueueController()) {
                        controller_->getQueueController()->addToQueue(song.toFileDTO());
                    }
                }
                
                if (ImGui::BeginMenu("Add to Playlist")) {
                    if (controller_) {
                        auto playlistController = controller_->getPlaylistController();
                        if (playlistController) {
                             auto playlists = playlistController->getAllPlaylists();
                             if (playlists.empty()) {
                                 ImGui::MenuItem("No playlists", nullptr, false, false);
                             } else {
                                 for (const auto& pl : playlists) {
                                     if (ImGui::MenuItem(pl.getName().c_str())) {
                                         // 'song' in BaseSongListWindow is MediaFileMetadata
                                         playlistController->addSongToPlaylist(pl.getId(), song);
                                     }
                                 }
                             }
                        }
                    }
                    ImGui::EndMenu();
                }
                ImGui::EndPopup();
            }

            // Artist
            ImGui::TableNextColumn();
            ImGui::Text("%s", song.getArtist().c_str());

            // Album
            ImGui::TableNextColumn();
            ImGui::Text("%s", song.getAlbum().c_str());

            // Duration
            ImGui::TableNextColumn();
            // Basic formatting helper
            int seconds = song.getDuration();
            int minutes = seconds / 60;
            int secs = seconds % 60;
            char durationBuf[16];
            std::sprintf(durationBuf, "%02d:%02d", minutes, secs);
            ImGui::Text("%s", durationBuf);
        }

        ImGui::EndTable();
    }
    ImGui::PopStyleVar();
    ImGui::SetWindowFontScale(1.0f);
}

void BaseSongListWindow::renderPagination() {
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 2));
    float smallBtnSize = 24.0f;

    // Center Pagination Controls
    float totalWidth = 280.0f;
    float availX = ImGui::GetContentRegionAvail().x;
    float startX = (availX - totalWidth) / 2.0f;
    if (startX > 0) ImGui::SetCursorPosX(startX);

    // First & Prev
    ImGui::BeginDisabled(currentPage_ <= 1);
    if (ImGui::Button("<<", ImVec2(smallBtnSize, 0))) {
        currentPage_ = 1;
        updateDisplayedSongs();
    }
    ImGui::SameLine();
    if (ImGui::Button("<", ImVec2(smallBtnSize, 0))) {
        currentPage_--;
        updateDisplayedSongs();
    }
    ImGui::EndDisabled();

    ImGui::SameLine();
    ImGui::Text(" %d / %d ", currentPage_, totalPages_);
    ImGui::SameLine();

    // Next & Last
    ImGui::BeginDisabled(currentPage_ >= totalPages_);
    if (ImGui::Button(">", ImVec2(smallBtnSize, 0))) {
        currentPage_++;
        updateDisplayedSongs();
    }
    ImGui::SameLine();
    if (ImGui::Button(">>", ImVec2(smallBtnSize, 0))) {
        currentPage_ = totalPages_;
        updateDisplayedSongs();
    }
    ImGui::EndDisabled();

    // Items Per Page
    ImGui::SameLine();
    ImGui::SetNextItemWidth(50);
    int ipp = itemsPerPage_;
    if (ImGui::InputInt("##ipp", &ipp, 0, 0)) {
        if (ipp >= 5 && ipp <= 200) {
            itemsPerPage_ = ipp;
            currentPage_ = 1;
            applyFilterAndSort();
        }
    }

    ImGui::PopStyleVar();
}

/**
 * @brief Apply search filter and sort criteria to the song list.
 * 
 * Filters the master list `allSongs_` based on `searchBuffer_`, then
 * sorts the result based on `sortCriteria_`.
 * Finally, recalculates pagination and updates `displayedSongs_`.
 */
void BaseSongListWindow::applyFilterAndSort() {
    filteredSongs_.clear();
    std::string keyword(searchBuffer_);
    
    // 1. Filter
    if (keyword.empty()) {
        filteredSongs_ = allSongs_;
    } else {
        for (const auto& song : allSongs_) {
             if (Utils::containsIgnoreCase(song.getTitle(), keyword) ||
                Utils::containsIgnoreCase(song.getArtist(), keyword) ||
                Utils::containsIgnoreCase(song.getAlbum(), keyword)) {
                filteredSongs_.push_back(song);
            }
        }
    }

    // 2. Sort (Local Implementation)
    std::sort(filteredSongs_.begin(), filteredSongs_.end(),
        [this](const MediaFileMetadata& a, const MediaFileMetadata& b) {
            switch (sortCriteria_) {
                case Core::SortCriteria::TITLE_ASC: return Utils::toLower(a.getTitle()) < Utils::toLower(b.getTitle());
                case Core::SortCriteria::TITLE_DESC: return Utils::toLower(a.getTitle()) > Utils::toLower(b.getTitle());
                case Core::SortCriteria::ARTIST_ASC: return Utils::toLower(a.getArtist()) < Utils::toLower(b.getArtist());
                case Core::SortCriteria::ARTIST_DESC: return Utils::toLower(a.getArtist()) > Utils::toLower(b.getArtist());
                case Core::SortCriteria::ALBUM_ASC: return Utils::toLower(a.getAlbum()) < Utils::toLower(b.getAlbum());
                case Core::SortCriteria::ALBUM_DESC: return Utils::toLower(a.getAlbum()) > Utils::toLower(b.getAlbum());
                case Core::SortCriteria::DURATION_ASC: return a.getDuration() < b.getDuration();
                case Core::SortCriteria::DURATION_DESC: return a.getDuration() > b.getDuration();
                default: return Utils::toLower(a.getTitle()) < Utils::toLower(b.getTitle());
            }
        }
    );

    // 3. Pagination Calc
    if (filteredSongs_.empty()) {
        totalPages_ = 1;
        currentPage_ = 1;
    } else {
        totalPages_ = static_cast<int>((filteredSongs_.size() + itemsPerPage_ - 1) / itemsPerPage_);
        if (totalPages_ < 1) totalPages_ = 1;
        if (currentPage_ > totalPages_) currentPage_ = totalPages_;
    }

    updateDisplayedSongs();
}

/**
 * @brief Update the slice of songs currently displayed.
 * 
 * Populates `displayedSongs_` based on the current page and items per page.
 */
void BaseSongListWindow::updateDisplayedSongs() {
    displayedSongs_.clear();
    selectedIndex_ = -1;

    if (filteredSongs_.empty()) return;

    size_t startIdx = static_cast<size_t>((currentPage_ - 1) * itemsPerPage_);
    size_t endIdx = std::min(startIdx + itemsPerPage_, filteredSongs_.size());

    for (size_t i = startIdx; i < endIdx; i++) {
        displayedSongs_.push_back(filteredSongs_[i]);
    }
}

MediaFileMetadata BaseSongListWindow::getSelectedSong() const {
    if (selectedIndex_ >= 0 && selectedIndex_ < static_cast<int>(displayedSongs_.size())) {
        return displayedSongs_[selectedIndex_];
    }
    return MediaFileMetadata{};
}

} // namespace App
