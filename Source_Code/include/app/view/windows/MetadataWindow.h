#ifndef METADATA_WINDOW_H
#define METADATA_WINDOW_H

#include "../../../core/Types.h"
#include "../../controller/AppCentralController.h"

#include <memory>
#include <string>

/**
 * @file MetadataWindow.h
 * @brief Window for displaying metadata and cover art (MVC View Layer).
 *
 * Responsibilities:
 * - [MM-01] Display ID3 tags: Title, Artist, Album, Year, Genre
 * - [MM-02] Display cover art (if available)
 * - Show file properties: Duration, Bitrate, Sample Rate
 */

namespace App {

/**
 * @brief Window for displaying song metadata.
 */
class MetadataWindow {
public:
    /**
     * @brief Constructor.
     * @param controller The central application controller.
     */
    explicit MetadataWindow(std::shared_ptr<AppCentralController> controller);
    ~MetadataWindow();

    // Non-copyable
    MetadataWindow(const MetadataWindow&) = delete;
    MetadataWindow& operator=(const MetadataWindow&) = delete;

    // ========================================================================
    // RENDERING
    // ========================================================================

    /**
     * @brief Render the panel (called every frame).
     */
    void render();

    /**
     * @brief Render content only (for embedding in a tab).
     */
    void renderContent();

    /**
     * @brief Set the panel dimensions.
     * @param width Width in pixels.
     * @param height Height in pixels.
     */
    void setSize(float width, float height);

    /**
     * @brief Set the panel position.
     * @param x X coordinate.
     * @param y Y coordinate.
     */
    void setPosition(float x, float y);

    // ========================================================================
    // STATE
    // ========================================================================

    /**
     * @brief Display metadata for a specific song.
     * @param song The song whose metadata to display.
     */
    void showSong(const Core::FileDTO& song);

    /**
     * @brief Display the currently playing song (auto-updates each frame).
     */
    void showNowPlaying();

    /**
     * @brief Clear the displayed metadata.
     */
    void clear();

private:
    std::shared_ptr<AppCentralController> controller_;

    // Display state
    Core::FileDTO currentSong_;
    bool hasData_ = false;
    bool showNowPlaying_ = true;  ///< Whether "Now Playing" mode is active.

    // Panel dimensions
    float width_ = 250.0f;
    float height_ = 400.0f;
    float posX_ = 0.0f;
    float posY_ = 0.0f;

    // Cover art texture
    unsigned int coverTextureId_ = 0;
    bool hasCover_ = false;

    // ========================================================================
    // PRIVATE METHODS
    // ========================================================================

    /**
     * @brief Render the cover art section.
     */
    void renderCoverArt();

    /**
     * @brief Render the metadata fields section.
     */
    void renderMetadata();

    /**
     * @brief Render the audio properties section.
     */
    void renderAudioProperties();

    /**
     * @brief Render the file information section.
     */
    void renderFileInfo();

    /**
     * @brief Load the cover art texture from file tags.
     */
    void loadCoverArt();

    /**
     * @brief Update the displayed data from the "Now Playing" state.
     */
    void updateFromNowPlaying();
};

} // namespace App

#endif // METADATA_WINDOW_H
