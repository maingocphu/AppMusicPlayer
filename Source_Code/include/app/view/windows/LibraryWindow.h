#ifndef LIBRARY_WINDOW_H
#define LIBRARY_WINDOW_H

#include "BaseSongListWindow.h"
#include <memory>
#include <string>

namespace App {

/**
 * @brief Window for displaying the music library.
 *
 * Inherits from BaseSongListWindow to reuse list-rendering logic.
 * Adds library-specific filters (folder path, media type).
 */
class LibraryWindow : public BaseSongListWindow {
public:
    explicit LibraryWindow(std::shared_ptr<AppCentralController> controller);
    ~LibraryWindow();

    // ========================================================================
    // OVERRIDES
    // ========================================================================
    void render();
    void refresh() override;

    // ========================================================================
    // SPECIFIC ACTIONS
    // ========================================================================
    void filterByFolder(const std::string& folderPath);
    void setMediaTypeFilter(Core::MediaType type);

    // View state for empty / device-removed handling
    enum class ListViewState {
        DATA,
        EMPTY,
        DEVICE_REMOVED
    };

    void setViewState(ListViewState state) {
        viewState_ = state;
    }

private:
    // Library-specific filters
    std::string folderPathFilter_ = "";
    Core::MediaType mediaTypeFilter_ = Core::MediaType::UNKNOWN;

    // View state
    ListViewState viewState_ = ListViewState::DATA;

    // Internal helper
    void renderSpecificHeader();
};

} // namespace App

#endif // LIBRARY_WINDOW_H
