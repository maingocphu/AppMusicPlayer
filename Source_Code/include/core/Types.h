#ifndef TYPES_H
#define TYPES_H

#include <string>
#include <vector>
#include <cstdint>

/**
 * @file Types.h
 * @brief Common type definitions and data structures used across the project.
 *
 * This file contains the core enums, structs, and DTOs shared by multiple modules:
 * - PlayerState, MediaType: Playback state and media classification
 * - RepeatMode, ShuffleMode: Playback configuration [FR-PB-06]
 * - HardwareCommand: Command codes from the S32K144 board [FR-HW-02]
 * - FileDTO, Playlist: Primary data transfer objects
 */
namespace Core {

// ============================================================================
// ENUMS — State and Configuration
// ============================================================================

/**
 * @brief Playback state of the media player [FR-PB-02].
 */
enum class PlayerState {
    STOPPED,    ///< Fully stopped; no media loaded.
    PLAYING,    ///< Actively playing audio/video.
    PAUSED      ///< Playback paused; position retained.
};

/**
 * @brief Classification of a media file [FBS-04].
 */
enum class MediaType {
    AUDIO,      ///< Audio file (.mp3, .wav, .flac, .ogg).
    VIDEO,      ///< Video file (.mp4, .mkv, .avi).
    UNKNOWN     ///< Unrecognized or unsupported format.
};

/**
 * @brief Hardware command codes received from the S32K144 board [FR-HW-02].
 *
 * These commands are received via UART and mapped to corresponding
 * actions in the PlaybackController / QueueController.
 */
enum class HardwareCommand : uint8_t {
    NONE        = 0x00,  ///< No command.
    PLAY        = 0x01,  ///< Start playback.
    PAUSE       = 0x02,  ///< Pause playback.
    STOP        = 0x03,  ///< Stop playback.
    NEXT        = 0x04,  ///< Skip to the next track.
    PREVIOUS    = 0x05,  ///< Go back to the previous track.
    VOLUME_UP   = 0x06,  ///< Increase volume.
    VOLUME_DOWN = 0x07,  ///< Decrease volume.
    MUTE        = 0x08,  ///< Toggle mute.
    SEEK_FWD    = 0x09,  ///< Seek forward.
    SEEK_BWD    = 0x0A,  ///< Seek backward.
    PLAY_PAUSE  = 0x0B   ///< Toggle between play and pause.
};

/**
 * @brief Repeat mode for playback queue [FR-PB-06].
 */
enum class RepeatMode {
    OFF,            ///< No repeat; stop after the last track.
    REPEAT_ONE,     ///< Repeat the current track indefinitely.
    REPEAT_ALL      ///< Repeat the entire queue from the beginning.
};

/**
 * @brief Shuffle mode for playback queue [FR-PB-06].
 */
enum class ShuffleMode {
    OFF,    ///< Play tracks in sequential order.
    ON      ///< Play tracks in randomized order.
};

/**
 * @brief Current navigation view mode of the application.
 */
enum class ViewMode {
    FOLDER,       ///< Folder-based browsing (left panel selection).
    LIBRARY,      ///< Full media library view.
    HISTORY,      ///< Playback history view.
    PLAYLIST,     ///< Playlist detail view.
    VIDEO,        ///< Video browser view.
    VIDEO_PLAYER, ///< Active video player view.
    USB_BROWSER,  ///< USB device content browser.
    SETTINGS      ///< Application settings panel.
};

/**
 * @brief Sort criteria for media file lists [FBS-05].
 */
enum class SortCriteria {
    TITLE_ASC,      ///< Sort by title, A to Z.
    TITLE_DESC,     ///< Sort by title, Z to A.
    ARTIST_ASC,     ///< Sort by artist, A to Z.
    ARTIST_DESC,    ///< Sort by artist, Z to A.
    ALBUM_ASC,      ///< Sort by album, A to Z.
    ALBUM_DESC,     ///< Sort by album, Z to A.
    DURATION_ASC,   ///< Sort by duration, shortest first.
    DURATION_DESC,  ///< Sort by duration, longest first.
    DATE_ADDED      ///< Sort by date added, newest first.
};

// ============================================================================
// STRUCTS — Data Structures
// ============================================================================

/**
 * @brief Metadata extracted from a media file's tags [MM-01].
 *
 * Populated by the IMetadataService implementation (e.g., TagLib or FFmpeg).
 */
struct MediaMetadata {
    std::string title = "";          ///< Track title (ID3 Title tag).
    std::string artist = "";         ///< Artist name (ID3 Artist tag).
    std::string album = "";          ///< Album name (ID3 Album tag).
    std::string genre = "";          ///< Genre (ID3 Genre tag).
    std::string year = "";           ///< Release year.
    int durationSeconds = 0;         ///< Duration in seconds.
    std::string durationFormatted = "00:00"; ///< Pre-formatted duration string (mm:ss).

    // Additional fields for video metadata [FR-MD-01]
    std::string resolution = "";     ///< Resolution string (e.g., "1920x1080").
    std::string codec = "";          ///< Codec name (e.g., "H.264", "AAC").
    int bitrate = 0;                 ///< Bitrate in kbps.
};

/**
 * @brief Data Transfer Object representing a single media file.
 *
 * This is the raw data structure received from the Service Layer
 * (FileSystem, Persistence). Controllers convert it into Model entities
 * (e.g., App::MediaFileMetadata) for application-level use.
 */
struct FileDTO {
    int id = -1;                     ///< Unique identifier (used by database/playlist).
    std::string filePath = "";       ///< Absolute path to the media file.
    std::string fileName = "";       ///< File name without the directory path.
    MediaType type = MediaType::UNKNOWN;  ///< File type (Audio / Video).
    MediaMetadata metadata;          ///< Extracted metadata from file tags.

    /**
     * @brief Get the display name for UI rendering.
     * @return The metadata title if available; otherwise the file name.
     */
    std::string getDisplayName() const {
        if (!metadata.title.empty()) {
            return metadata.title;
        }
        return fileName;
    }
};

/**
 * @brief Represents a user-created playlist [PM-01].
 *
 * Playlists can be created manually or generated as Smart Playlists
 * filtered by artist or album.
 */
struct Playlist {
    int id = -1;                     ///< Unique playlist identifier.
    std::string name = "";           ///< User-defined playlist name.
    std::string createdAt = "";      ///< Creation date (ISO 8601 format).
    std::string updatedAt = "";      ///< Last modification date.
    std::vector<FileDTO> songs;      ///< Ordered list of songs in the playlist.

    /**
     * @brief Get the number of songs in this playlist.
     * @return Song count.
     */
    size_t getSongCount() const {
        return songs.size();
    }

    /**
     * @brief Calculate the total duration of all songs in the playlist.
     * @return Total duration in seconds.
     */
    int getTotalDuration() const {
        int total = 0;
        for (const auto& song : songs) {
            total += song.metadata.durationSeconds;
        }
        return total;
    }
};

/**
 * @brief Result of a directory scan operation [FBS-01].
 */
struct ScanResult {
    int totalFiles = 0;              ///< Total number of files found.
    int audioFiles = 0;              ///< Number of audio files.
    int videoFiles = 0;              ///< Number of video files.
    int skippedFiles = 0;            ///< Number of unsupported files skipped.
    std::vector<FileDTO> songs;      ///< List of successfully scanned media files.
};

/**
 * @brief Binary packet structure for hardware communication [HI-01].
 */
struct HardwarePacket {
    uint8_t startByte = 0xAA;        ///< Packet start marker byte.
    uint8_t command = 0x00;          ///< Command code (see HardwareCommand).
    uint8_t dataLength = 0;          ///< Length of the payload data.
    std::vector<uint8_t> data;       ///< Payload data bytes.
    uint8_t checksum = 0;            ///< XOR checksum of all preceding bytes.
    uint8_t endByte = 0x55;          ///< Packet end marker byte.
};

} // namespace Core

#endif // TYPES_H