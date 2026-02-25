#ifndef TAGLIB_METADATA_H
#define TAGLIB_METADATA_H

#include "../../core/Types.h"
#include "../../core/IMetadataService.h"
#include <string>

/**
 * @file TaglibMetadata.h
 * @brief Metadata extraction service using the TagLib library.
 *
 * Responsibilities:
 * - [MM-01] Read metadata: Title, Artist, Album, Year, Genre, Duration
 * - [MM-02] Write/Update metadata in media files
 *
 * Reads ID3 tags (MP3), Vorbis comments (OGG/FLAC), or container metadata.
 * Falls back to inferring the title from the filename when tags are absent.
 *
 * @note Requires linking with TagLib (-ltag).
 */

namespace Service {

/**
 * @brief Metadata extraction and update service.
 *
 * Implements Core::IMetadataService for testability.
 */
class TaglibMetadata : public Core::IMetadataService {
public:
    TaglibMetadata();
    ~TaglibMetadata() override;

    // Non-copyable
    TaglibMetadata(const TaglibMetadata&) = delete;
    TaglibMetadata& operator=(const TaglibMetadata&) = delete;

    // ========================================================================
    // READ METADATA [MM-01]
    // ========================================================================

    /**
     * @brief Extract metadata from a media file.
     * @param filePath Path to the media file.
     * @return A MediaMetadata struct with tag information.
     *
     * Reads ID3 (MP3), Vorbis (OGG/FLAC), or container-level metadata.
     * Returns a struct with default values if the file cannot be read.
     */
    Core::MediaMetadata extractMetadata(const std::string& filePath) override;

    /**
     * @brief Extract cover art image data from file tags.
     * @param filePath Path to the media file.
     * @return Binary image data (empty if no cover found).
     */
    std::vector<uint8_t> extractCoverArt(const std::string& filePath) override;

    /**
     * @brief Get the audio duration in seconds.
     * @param filePath Path to the media file.
     * @return Duration in seconds, or 0 if unavailable.
     */
    int getDuration(const std::string& filePath) override;

    /**
     * @brief Get the bitrate.
     * @param filePath Path to the media file.
     * @return Bitrate in kbps, or 0 if unavailable.
     */
    int getBitrate(const std::string& filePath) override;

    /**
     * @brief Get the sample rate.
     * @param filePath Path to the media file.
     * @return Sample rate in Hz, or 0 if unavailable.
     */
    int getSampleRate(const std::string& filePath) override;

    /**
     * @brief Get the number of audio channels.
     * @param filePath Path to the media file.
     * @return Channel count (1 = mono, 2 = stereo), or 0 if unavailable.
     */
    int getChannels(const std::string& filePath) override;

    // ========================================================================
    // WRITE METADATA [MM-02]
    // ========================================================================

    /**
     * @brief Update metadata in a media file.
     * @param filePath Path to the media file.
     * @param metadata New metadata values to write.
     * @return true if the write succeeded.
     *
     * Overwrites ID3/Vorbis tags in the original file.
     * Only updates fields that have non-empty values.
     */
    bool updateMetadata(const std::string& filePath, 
                        const Core::MediaMetadata& metadata) override;

    /**
     * @brief Update a single metadata field.
     * @param filePath Path to the media file.
     * @param field    Field name ("title", "artist", "album", "year", "genre").
     * @param value    New value for the field.
     * @return true if the update succeeded.
     */
    bool updateField(const std::string& filePath,
                     const std::string& field,
                     const std::string& value) override;

    // ========================================================================
    // UTILITY
    // ========================================================================

    /**
     * @brief Check whether a file contains metadata tags.
     * @param filePath Path to the media file.
     * @return true if the file has tags.
     */
    bool hasMetadata(const std::string& filePath) override;

    /**
     * @brief Format a duration from seconds to "mm:ss" or "hh:mm:ss".
     * @param durationSeconds Duration in seconds.
     * @return Formatted duration string.
     */
    std::string formatDuration(int durationSeconds) override;

    /**
     * @brief Get the last error message.
     * @return Error description string.
     */
    std::string getLastError() const override;

private:
    std::string lastError_;

    /**
     * @brief Fallback: infer a title from the filename when metadata is absent.
     * @param filePath Path to the media file.
     * @return Title derived from the file name.
     */
    std::string extractTitleFromFilename(const std::string& filePath);
};

} // namespace Service

#endif // TAGLIB_METADATA_H
