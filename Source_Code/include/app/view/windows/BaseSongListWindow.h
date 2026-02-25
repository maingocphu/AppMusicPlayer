#ifndef BASE_SONG_LIST_WINDOW_H
#define BASE_SONG_LIST_WINDOW_H

#include "../../../core/Types.h"
#include "../../model/MediaFileMetadata.h"
#include "../../controller/AppCentralController.h"
#include "third_party/imgui/imgui.h"

#include <memory>
#include <vector>
#include <string>
#include <functional>

namespace App {

/**
 * @brief Base class for windows that display a song list (Library, USB, etc.).
 *
 * Provides shared state and UI rendering for:
 * - Song data management (list, pagination, search, sort)
 * - Common UI elements: search header, sortable table, pagination controls
 */
class BaseSongListWindow {
public:
    explicit BaseSongListWindow(std::shared_ptr<AppCentralController> controller);
    virtual ~BaseSongListWindow() = default;

    // Rendering methods (called by child classes)
    /**
     * @brief Render the search bar and filter controls.
     */
    void renderSearchHeader();

    /**
     * @brief Render the song table with sorting and selection.
     */
    void renderSongTable();

    /**
     * @brief Render pagination controls (Prev/Next page).
     */
    void renderPagination();

    // State management
    /**
     * @brief Set the window dimensions.
     * @param width Width in pixels.
     * @param height Height in pixels.
     */
    void setSize(float width, float height);

    /**
     * @brief Set the window position.
     * @param x X coordinate.
     * @param y Y coordinate.
     */
    void setPosition(float x, float y);
    
    // Actions
    virtual void refresh() = 0; ///< Pure virtual — child must implement data fetch.

    /**
     * @brief Reset all search filters and sorting.
     */
    void resetFilter();
    
    // Callback setters
    /**
     * @brief Set callback for song double-click.
     * @param callback Function invoked with the selected song.
     */
    void setOnSongDoubleClick(std::function<void(const MediaFileMetadata&)> callback);

    /**
     * @brief Set callback for single song selection.
     * @param callback Function invoked with the selected song.
     */
    void setOnSongSelected(std::function<void(const MediaFileMetadata&)> callback);

    // Data access
    const std::vector<MediaFileMetadata>& getAllSongs() const { return allSongs_; }

protected:
    // Core logic methods
    void applyFilterAndSort();
    void updateDisplayedSongs();
    
    // Helper to get the selected song safely
    MediaFileMetadata getSelectedSong() const;

protected:
    std::shared_ptr<AppCentralController> controller_;

    // Data sources (child classes populate allSongs_)
    std::vector<MediaFileMetadata> allSongs_;       ///< Full source data.
    std::vector<MediaFileMetadata> filteredSongs_;  ///< Data after search/filter.
    std::vector<MediaFileMetadata> displayedSongs_; ///< Data on the current page.

    // UI rendering state
    int selectedIndex_ = -1;
    char searchBuffer_[256] = {0};
    
    // Pagination
    int currentPage_ = 1;
    int itemsPerPage_ = 25;
    int totalPages_ = 1;

    // Sorting
    Core::SortCriteria sortCriteria_ = Core::SortCriteria::TITLE_ASC;

    // Dimensions
    float width_ = 600.0f;
    float height_ = 400.0f;
    float posX_ = 0.0f;
    float posY_ = 0.0f;
    float calculatedTableHeight_ = 300.0f;

    // Callbacks
    std::function<void(const MediaFileMetadata&)> onSongDoubleClick_;
    std::function<void(const MediaFileMetadata&)> onSongSelected_;
};

} // namespace App

#endif // BASE_SONG_LIST_WINDOW_H
