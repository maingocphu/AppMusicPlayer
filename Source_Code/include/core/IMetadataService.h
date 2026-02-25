#ifndef I_METADATA_SERVICE_H
#define I_METADATA_SERVICE_H

#include "Types.h"
#include <vector>
#include <cstdint>

/**
 * @file IMetadataService.h
 * @brief Interface for the Metadata Service.
 *
 * Provides an abstraction for reading and writing media file metadata:
 * - Enables mocking in unit tests
 * - Allows swapping implementations (TagLib, FFmpeg, etc.)
 * - Follows the Dependency Inversion Principle (SOLID)
 */

namespace Core {

/**
 * @brief Interface for metadata extraction and modification.
 */
class IMetadataService {
public:
    virtual ~IMetadataService() = default;

    // ========================================================================
    // READ METADATA
    // ========================================================================

    /**
     * @brief Extract metadata from a media file's tags.
     * @param filePath Absolute path to the media file.
     * @return A MediaMetadata struct populated with tag information.
     */
    virtual MediaMetadata extractMetadata(const std::string& filePath) = 0;

    /**
     * @brief Extract cover art image data from file tags.
     * @param filePath Path to the media file.
     * @return Binary image data (empty vector if no cover art is found).
     */
    virtual std::vector<uint8_t> extractCoverArt(const std::string& filePath) = 0;

    /**
     * @brief Get the duration of a media file.
     * @param filePath Absolute path to the media file.
     * @return Duration in seconds.
     */
    virtual int getDuration(const std::string& filePath) = 0;

    /**
     * @brief Get the bitrate of a media file.
     * @param filePath Absolute path to the media file.
     * @return Bitrate in kbps.
     */
    virtual int getBitrate(const std::string& filePath) = 0;

    /**
     * @brief Get the sample rate of an audio file.
     * @param filePath Absolute path to the media file.
     * @return Sample rate in Hz.
     */
    virtual int getSampleRate(const std::string& filePath) = 0;

    /**
     * @brief Get the number of audio channels.
     * @param filePath Absolute path to the media file.
     * @return Channel count (e.g., 1 for mono, 2 for stereo).
     */
    virtual int getChannels(const std::string& filePath) = 0;

    // ========================================================================
    // WRITE METADATA
    // ========================================================================

    /**
     * @brief Write updated metadata back to the media file.
     * @param filePath Absolute path to the media file.
     * @param metadata The metadata to write.
     * @return true if the metadata was saved successfully.
     */
    virtual bool updateMetadata(const std::string& filePath, 
                                const MediaMetadata& metadata) = 0;

    /**
     * @brief Update a single metadata field in the media file.
     * @param filePath Absolute path to the media file.
     * @param field The field name to update (e.g., "title", "artist").
     * @param value The new value for the field.
     * @return true if the field was updated successfully.
     */
    virtual bool updateField(const std::string& filePath,
                             const std::string& field,
                             const std::string& value) = 0;

    // ========================================================================
    // UTILITY
    // ========================================================================

    /**
     * @brief Check whether a media file contains metadata tags.
     * @param filePath Absolute path to the media file.
     * @return true if the file has metadata.
     */
    virtual bool hasMetadata(const std::string& filePath) = 0;

    /**
     * @brief Format a duration in seconds into a "mm:ss" string.
     * @param durationSeconds Duration in seconds.
     * @return Formatted duration string.
     */
    virtual std::string formatDuration(int durationSeconds) = 0;

    /**
     * @brief Get the last error message.
     * @return A description of the last error, or an empty string if none.
     */
    virtual std::string getLastError() const = 0;
};

} // namespace Core

#endif // I_METADATA_SERVICE_H
